# ROCLIC
"""Public directory contract over HTTP, using a temporary registry."""
import argparse
from contextlib import closing
from http.client import HTTPConnection
import json
from pathlib import Path
import sys
import tempfile
from threading import Thread
from unittest.mock import patch


class Client:
    def __init__(self, service):
        self.service = service

    def call(self, path, expected=200, body=None, token=None):
        headers = {"Content-Type": "application/json"}
        if token is not None:
            headers["Authorization"] = "Bearer " + token
        with closing(HTTPConnection(*self.service.server_address, timeout=5)) as http:
            http.request("GET" if body is None else "POST", path,
                         None if body is None else json.dumps(body), headers)
            response = http.getresponse()
            data = response.read()
            assert response.status == expected, (path, response.status, data[:120])
            if expected == 429:
                assert response.getheader("Retry-After") == "60"
            assert response.getheader("Cache-Control") == "no-store"
            return json.loads(data) if data else None

    def public(self, suffix=""):
        return self.call("/v1/servers" + suffix)["servers"]

    def beat(self, token, expected=204, **extra):
        self.call("/v1/heartbeat", expected, dict({"players": 2, "capacity": 8, "online": True},
                                                **extra), token)


def presence(store, api):
    from directory_store import DirectoryConflict, PRESENCE_TTL
    token = store.enroll("north", "Puerto Norte", "127.0.0.1", 30120)
    try:
        store.enroll("same", "Duplicate", "127.0.0.1", 30120)
    except DirectoryConflict:
        pass
    else:
        raise AssertionError("Duplicate endpoint accepted")
    assert api.public() == []
    api.beat(None, 401)
    api.beat("X" * 43, 401)
    assert api.public() == []
    with patch("directory_store.time.time", return_value=1800000000) as clock:
        api.beat(token)
        expected = [{"id": "north", "name": "Puerto Norte", "host": "127.0.0.1",
                     "port": 30120, "players": 2, "capacity": 8, "online": True}]
        assert api.public() == expected
        clock.return_value += PRESENCE_TTL - 1
        assert api.public() == expected
        api.beat(token)
        clock.return_value += PRESENCE_TTL - 1
        assert api.public() == expected
        clock.return_value += 1
        assert api.public() == [] and not store.overview()["servers"][0]["online"]
    api.beat(token)
    api.beat(token, online=False)
    assert not api.public()
    for record in ({"players": True}, {"capacity": 0}, {"players": -1}, {"players": 9},
                   {"capacity": 1025}, {"online": 1}, {"players": 2.0}, {"names": ["secret"]}):
        api.beat(token, 400, **record)
    assert not api.public()
    api.beat(token, players=1024, capacity=1024)
    assert api.public()[0]["players"] == 1024
    api.beat(token)
    return token


# ROCLIC
def run(store, api):
    token = presence(store, api)
    assert token
    for setter, values in ((store.set_metadata, ("north", "EU", ["rp", "rp"])),
                           (store.set_metadata, ("north", "unbounded", [])),
                           (store.set_metadata, ("north", "EU", ["#"])),
                           (store.set_metadata, ("north", "EU", [str(i) for i in range(9)])),
                           (store.set_language, ("north", "xx")), (store.set_category, ("north", "x"))):
        try:
            setter(*values)
        except ValueError:
            continue
        raise AssertionError("Invalid metadata accepted")
    store.set_category("north", "rp")
    assert api.public()[0]["category"] == "rp"
    store.set_metadata("north", "ES", ["costas", "urbano"])
    assert api.public()[0]["tags"] == ["costas", "urbano"]
    for language in ("en", "pt", "fr", "de", "es"):
        store.set_language("north", language)
        assert api.public()[0]["language"] == language
    assert api.public()[0]["region"] == "ES"
    from directory_store import DirectoryStore
    assert DirectoryStore(store.database).list_servers() == api.public()
    search(store, api)
    hidden = store.enroll("secret", "Privado", "127.0.0.1", 30205, private=True)
    access = store.issue_access("secret")
    api.call("/v1/private", 401, {}, access)
    api.beat(hidden)
    assert not api.public("?q=Privado") and len(api.public()) == 4
    api.call("/v1/private", 401, {}, hidden)
    api.call("/v1/private", 401, {}, token)
    api.beat(access, 401)
    entry = api.call("/v1/private", 200, {}, access)["server"]
    assert entry["id"] == "secret" and set(entry) == set(api.public()[0]) - {"language", "region", "tags", "category"}
    replacement = store.issue_access("secret")
    api.call("/v1/private", 401, {}, access)
    api.beat(hidden, online=False)
    api.call("/v1/private", 401, {}, replacement)
    api.beat(hidden)
    rotated = store.change("secret", 0, operator="cli", action="rotate")
    api.call("/v1/private", 401, {}, replacement)
    from directory_limits import RequestLimits
    with patch("directory_limits.monotonic", return_value=10) as now:
        api.service.limits = RequestLimits()
        api.service.limits.quotas = {"read": 1, "write": 1, "heartbeat": 1}
        for _ in range(2):
            api.public()
            api.call("/v1/servers", 429)
            api.call("/v1/private", 401, {}, token)
            api.call("/v1/private", 429, {}, token)
            api.beat(token)
            api.beat(token, 429)
            now.return_value += 60
    api.service.limits = RequestLimits()
    api.beat(hidden, 401)
    api.beat(rotated, players=7)
    assert not store.heartbeat(token, 0, 12, True, managed_id="north")
    for extra in ({"id": "secret"}, {"listed": True}, {"host": "127.0.0.2"},
                  {"region": "US"}, {"port": 30121}, {"name": "fake"}):
        api.beat(token, 400, **extra)
    api.beat(token, players=4)
    by_id = {row["id"]: row for row in store.overview()["servers"]}
    assert by_id["secret"]["players"] == 7 and not by_id["secret"]["listed"]
    assert by_id["north"]["players"] == 4 and by_id["north"]["name"] == "Puerto Norte"
    with patch("directory_store.time.time", return_value=1900000000) as clock:
        agent = DirectoryStore(store.database)
        assert agent.heartbeat(token, 5, 8, True)
        assert api.public()[0]["players"] == 5
        hits = store.hits
        assert api.public()[0]["players"] == 5 and store.hits == hits + 1
        agent.set_language("north", "fr")
        assert api.public()[0]["language"] == "fr"
        clock.return_value += 39
        assert api.public()[0]["online"]
        clock.return_value += 1
        assert not api.public()
        assert agent.heartbeat(token, 2, 8, True)
        assert api.public()
        agent.change("north", 0, operator="cli", action="edit", name="Norte",
                     host="127.0.0.1", port=30120, listed=False)
        assert not api.public()


    health = api.call("/v1/health")
    assert health["status"] == "ok"
    stats = health["metrics"]
    assert stats["responses"] > stats["errors"] > 0 and stats["limited"] == 6
    assert stats["cache_hits"] > 0 and stats["cache_misses"] > 0
    import sqlite3
    with patch.object(store, "connect", side_effect=sqlite3.OperationalError("private")):
        assert api.call("/v1/health", 503) == {"status": "unavailable"}
        api.call("/v1/servers", 503)
    assert api.call("/v1/health")["metrics"]["errors"] == stats["errors"] + 2


def search(store, api):
    for index, name in enumerate(("Costa Azul", "Montaña", "Costa Sur")):
        server = f"extra{index}"
        token = store.enroll(server, name, "127.0.0.1", 30201 + index)
        store.set_metadata(server, "ES", ["costas"] if index != 1 else [])
        store.set_language(server, "es")
        store.set_category(server, "rp")
        api.beat(token, players=index * 4)
    def ids(query):
        return [row["id"] for row in api.public("?" + query)]
    assert ids("q=COSTA+azul") == ["extra0"]
    assert ids("q=monta%C3%B1a") == ["extra1"]
    assert ids("q=127.0.0.1%3A30120") == ["north"]
    assert ids("q=unknown") == []
    first = api.call("/v1/servers?limit=2")
    assert first["total"] == 4 and first["offset"] == 0 and first["limit"] == 2
    assert first["servers"] + api.public("?limit=2&offset=2") == api.public()
    assert ids("limit=2&offset=4") == []
    assert ids("limit=1&offset=3") == ["north"]
    mixed = "region=ES&category=rp&language=es&tag=costas"
    assert ids(mixed + "&occupancy=both") == ["north"]
    assert ids(mixed + "&occupancy=open") == ["extra0", "north"]
    assert ids(mixed + "&occupancy=populated") == ["extra2", "north"]
    assert ids(mixed + "&occupancy=both&q=Sur") == []
    for invalid in ("limit=0", "offset=-1", "offset=501", "limit=501", "limit=1&limit=2",
                    "online=0", "q=%00", "q=%FF", "q=%", "region=xx", "tag=", "language=xx"):
        api.call("/v1/servers?" + invalid, 400)



if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--services", type=Path, required=True)
    sys.path.insert(0, str(parser.parse_args().services.resolve()))
    from directory_server import DirectoryHTTPServer
    from directory_store import DirectoryStore
    with tempfile.TemporaryDirectory() as temp:
        registry = DirectoryStore(Path(temp) / "directory.sqlite")
        with DirectoryHTTPServer(("127.0.0.1", 0), registry) as service:
            worker = Thread(target=service.serve_forever)
            worker.start()
            try:
                run(registry, Client(service))
            finally:
                service.shutdown()
                worker.join()
# ROCLIC
