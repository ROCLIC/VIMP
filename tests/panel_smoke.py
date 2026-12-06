# ROCLIC
import argparse
import json
import os
import pathlib
import socket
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
        store = DirectoryStore(root / "directory.sqlite")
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
            record = {"id": "rp", "name": "VIMP roleplay", "host": "127.0.0.1", "port": 30120}
            get("/v1/admin/enroll", request, method="POST", data=record, status=403)
            request["X-VIMP-CSRF"] = csrf
            foreign = dict(request, Origin="http://example.invalid")
            get("/v1/admin/enroll", foreign, method="POST", data=record, status=403)
            raw, _ = get("/v1/admin/enroll", request, method="POST", data=record, status=201)
            token = json.loads(raw)["token"]
            assert len(token) == 43 and store.heartbeat(token, 3, 16, True)
            raw, _ = get("/v1/admin/servers", request)
            assert json.loads(raw)["servers"][0]["players"] == 3
            assert token.encode("ascii") not in raw
            raw, _ = get("/v1/servers")
            assert json.loads(raw)["servers"][0]["id"] == "rp"
            get("/v1/admin/remove", request, method="POST", data={"id": "rp"}, status=204)
            assert not store.heartbeat(token, 3, 16, True)
            get("/v1/admin/logout", request, method="POST", data={}, status=204)
            get("/v1/admin/session", request, status=401)
            raw, headers = get("/v1/admin/login", request, method="POST",
                               data={"name": "operator", "password": password})
            request["Cookie"] = headers["Set-Cookie"].split(";", 1)[0]
            auth.set_password("operator", password + " changed")
            get("/v1/admin/session", request, status=401)
        finally:
            stop(directory)
    print("Panel authenticated an operator, enforced CSRF validation, enrolled and revoked a server, and revoked sessions")


if __name__ == "__main__":
    main()
# ROCLIC
