# ROCLIC
import argparse
from contextlib import closing
import json
import os
import pathlib
import socket
import sqlite3
import subprocess
import sys
import tempfile
from urllib.error import HTTPError
from urllib.request import Request, urlopen

from directory_smoke import until
from load_smoke import stop


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--services", type=pathlib.Path, required=True)
    args = parser.parse_args()
    sys.path.insert(0, str(args.services.resolve()))
    from directory_store import DirectoryStore
    from operator_auth import OperatorAuth

    with tempfile.TemporaryDirectory(prefix="vimp-panel-") as temporary:
        root = pathlib.Path(temporary)
        database_path = root / "directory.sqlite"
        legacy = sqlite3.connect(database_path)
        legacy.execute("""CREATE TABLE servers (
            id TEXT PRIMARY KEY, name TEXT NOT NULL, host TEXT NOT NULL, port INTEGER NOT NULL,
            token_digest BLOB NOT NULL UNIQUE, players INTEGER NOT NULL DEFAULT 0,
            capacity INTEGER NOT NULL DEFAULT 0, expires INTEGER NOT NULL DEFAULT 0, UNIQUE(host, port)
        )""")
        legacy_token = "Z" * 43
        legacy.execute("INSERT INTO servers (id, name, host, port, token_digest) VALUES (?, ?, ?, ?, ?)",
                       ("legacy", "Existing", "127.0.0.1", 30121, DirectoryStore.digest(legacy_token)))
        legacy.commit()
        legacy.close()
        store = DirectoryStore(database_path)
        assert store.heartbeat(legacy_token, 0, 16, False)
        assert store.overview()["servers"][0]["id"] == "legacy"
        auth = OperatorAuth(store)
        password = "Test fixture only: VIMP alpha"
        auth.set_password("operator", password)
        with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as probe:
            probe.bind(("127.0.0.1", 0))
            port = probe.getsockname()[1]
        origin = f"http://127.0.0.1:{port}"
        command = [sys.executable, args.services / "directory_server.py", "--database", store.database,
                   "serve", "--port", str(port), "--admin-origin", origin]
        log = root / "service.log"
        with log.open("w", encoding="utf-8") as output:
            directory = subprocess.Popen(command, stdout=output, stderr=subprocess.STDOUT,
                                         env=dict(os.environ, PYTHONUTF8="1"))

        def get(path, headers=None, status=200, method="GET", data=None):
            request_headers = headers or {}
            request = Request(
                origin + path, method=method, headers=request_headers,
                data=json.dumps(data).encode("utf-8") if data is not None else None,
            )
            try:
                with urlopen(request, timeout=5) as response:
                    assert response.status == status
                    return response.read(), response.headers
            except HTTPError as error:
                with error:
                    assert error.code == status, (path, error.code, error.read())
                    return error.read(), error.headers

        # ROCLIC
        try:
            until(lambda: f"listening on 127.0.0.1:{port}" in log.read_text(encoding="utf-8"))
            markup, headers = get("/panel")
            assert b"Administraci" in markup and "frame-ancestors 'none'" in headers["Content-Security-Policy"]
            assert b"/v1/admin/" in get("/panel/app.js")[0]
            assert get("/panel/styles.css")[1]["Content-Type"].startswith("text/css")
            get("/v1/admin/security", status=401)
            get("/v1/admin/servers", status=401)
            request = {"Origin": origin, "Content-Type": "application/json"}
            get("/v1/admin/login", request, method="POST", status=401,
                data={"name": "operator", "password": password + "wrong"})
            raw, headers = get("/v1/admin/login", request, method="POST",
                               data={"name": "operator", "password": password})
            assert "HttpOnly" in headers["Set-Cookie"] and "SameSite=Strict" in headers["Set-Cookie"]
            cookie = headers["Set-Cookie"].split(";", 1)[0]
            csrf = json.loads(raw)["csrf"]
            request["Cookie"] = cookie
            raw, headers = get("/v1/admin/login", request, method="POST",
                               data={"name": "operator", "password": password})
            renewed = headers["Set-Cookie"].split(";", 1)[0]
            assert renewed != cookie and json.loads(raw)["csrf"] != csrf
            get("/v1/admin/session", request, status=401)
            request["Cookie"] = renewed
            get("/v1/admin/logout", dict(request, **{"X-VIMP-CSRF": csrf}), method="POST",
                data={}, status=403)
            csrf = json.loads(raw)["csrf"]
            record = {"id": "rp", "name": "VIMP roleplay", "host": "127.0.0.1", "port": 30120}
            get("/v1/admin/enroll", request, method="POST", data=record, status=403)
            for invalid in ({"id": "wrong", "extra": True}, dict(record, port=True),
                            dict(record, name="a" * 1100)):
                get("/v1/admin/enroll", dict(request, **{"X-VIMP-CSRF": csrf}), method="POST",
                    data=invalid, status=400)
            request["X-VIMP-CSRF"] = csrf
            foreign = dict(request, Origin="http://example.invalid")
            get("/v1/admin/enroll", foreign, method="POST", data=record, status=403)
            raw, _ = get("/v1/admin/enroll", request, method="POST", data=record, status=201)
            token = json.loads(raw)["token"]
            assert len(token) == 43 and store.heartbeat(token, 3, 16, True)
            raw, _ = get("/v1/admin/servers", request)
            assert next(row for row in json.loads(raw)["servers"] if row["id"] == "rp")["players"] == 3
            assert token.encode("ascii") not in raw
            raw, _ = get("/v1/servers")
            assert json.loads(raw)["servers"][0]["id"] == "rp"
            assert set(json.loads(raw)["servers"][0]) == {"id", "name", "host", "port", "players", "capacity", "online"}
            catalog = dict(language="es", region="CO", category="rp", tags=["puerto", "urbano"])
            invalid = dict(record, name="Wrong", listed=False, revision=0, catalog=dict(catalog, tags=["a", "a"]))
            get("/v1/admin/edit", request, method="POST", data=invalid, status=400)
            assert json.loads(get("/v1/servers")[0])["servers"][0]["name"] == record["name"]
            edited = dict(record, name="Updated", listed=False, revision=0, catalog=catalog)
            get("/v1/admin/edit", request, method="POST", data=edited, status=204)
            assert store.heartbeat(token, 3, 16, True)
            assert not json.loads(get("/v1/servers")[0])["servers"]
            get("/v1/admin/edit", request, method="POST", data=edited, status=409)
            raw, _ = get("/v1/admin/rotate", request, method="POST", data={"id": "rp", "revision": 1})
            assert json.loads(raw)["revision"] == 2
            replacement = json.loads(raw)["token"]
            assert not store.heartbeat(token, 3, 16, True)
            assert store.heartbeat(replacement, 2, 16, True)
            raw, _ = get("/v1/admin/overview", request)
            overview = json.loads(raw)
            entry = next(row for row in overview["servers"] if row["id"] == "rp")
            assert all(entry[key] == value for key, value in catalog.items())
            assert entry["name"] == "Updated" and entry["revision"] == 2 and entry["last_seen"]
            assert not entry["listed"] and entry["online"]
            assert [event["action"] for event in overview["activity"][:3]] == ["rotate", "edit", "enroll"]
            audit = overview["audit"]
            assert {(a["action"], a["result"]) for a in audit} >= {
                ("edit", 204), ("edit", 409), ("enroll", 201), ("enroll", 403), ("enroll", 400)}
            assert all(a["recorded_at"] > 0 and a["operator"] == "operator" for a in audit)
            assert [a["id"] for a in audit] == sorted({a["id"] for a in audit}, reverse=True)
            for secret in (password, token, replacement, csrf, cookie):
                assert secret.encode() not in raw
            assert replacement.encode("ascii") not in raw
            audit_path = "/v1/admin/audit/search"
            pending = {"operation": "audit/search", "result": 0}
            assert not json.loads(get(audit_path, request, method="POST", data=pending)[0])["events"]
            completed = json.loads(get(audit_path, request, method="POST",
                                       data=dict(pending, result=200))[0])["events"]
            assert len(completed) == 1
            unfinished = store.begin_audit("operator", "review-pending", "harbor")
            waiting = json.loads(get(audit_path, request, method="POST", data={"result": 0})[0])
            assert unfinished in [event["id"] for event in waiting["events"]]
            assert not any(event["action"] == "audit/search" for event in waiting["events"])
            store.finish_audit(unfinished, 200)
            for bad in ({"before": -1}, {"result": True}, {"before": 2 ** 64},
                        {"operator": ["operator"]}, {"scope": "x" * 81}, {"extra": "bad"}):
                get(audit_path, request, method="POST", data=bad, status=400)
            for _ in range(53):
                seq = store.begin_audit("operator", "review", "harbor")
                store.finish_audit(seq, 403)
            filters = {"operation": "review", "scope": "harbor", "operator": "operator", "result": 403}
            first = json.loads(get(audit_path, request, method="POST", data=filters)[0])
            assert len(first["events"]) == 50 and first["before"] == first["events"][-1]["id"]
            second = json.loads(get(audit_path, request, method="POST",
                                    data=dict(filters, before=first["before"]))[0])
            assert len(second["events"]) == 3 and second["before"] is None
            assert len({row["id"] for row in first["events"] + second["events"]}) == 53
            assert all(row["action"] == "review" for row in first["events"] + second["events"])
            assert not json.loads(get(audit_path, request, method="POST",
                                      data=dict(filters, scope="other"))[0])["events"]
            get("/v1/admin/remove", request, method="POST", data={"id": "rp", "revision": 2}, status=204)
            assert not store.heartbeat(replacement, 3, 16, True)
            get("/v1/admin/logout", request, method="POST", data={}, status=204)
            get("/v1/admin/session", request, status=401)
            raw, headers = get("/v1/admin/login", request, method="POST",
                               data={"name": "operator", "password": password})
            request["Cookie"] = headers["Set-Cookie"].split(";", 1)[0]
            with closing(store.connect()) as database, database:
                database.execute("UPDATE operator_sessions SET expires=0")
            get("/v1/admin/session", request, status=401)
            raw, headers = get("/v1/admin/login", request, method="POST",
                               data={"name": "operator", "password": password})
            request["Cookie"] = headers["Set-Cookie"].split(";", 1)[0]
            history, _ = get("/v1/admin/security", request)
            events = json.loads(history)["events"]
            assert {e["event"] for e in events} >= {"login_failed", "login_ok", "logout", "csrf_denied"}
            assert all(e["last_at"] > 0 and e["occurrences"] > 0 for e in events)
            assert all(e["actor"] == ("anonymous" if e["event"] == "login_failed" else "operator")
                       for e in events)
            for secret in (password, token, replacement, csrf, cookie.split("=", 1)[1]):
                assert secret.encode() not in history
            auth.set_password("operator", password + " changed")
            get("/v1/admin/session", request, status=401)
        finally:
            stop(directory)
    print("Panel authenticated operators, migrated existing entries, edited visibility, rotated tokens and recorded activity")


if __name__ == "__main__":
    main()
# ROCLIC
