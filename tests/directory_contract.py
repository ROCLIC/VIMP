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
