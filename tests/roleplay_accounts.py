# ROCLIC
"""Authenticated player requests against the real directory, dedicated and client."""
import argparse
from contextlib import ExitStack
import json
import os
from pathlib import Path
import secrets
import socket
import subprocess
import sys
import tempfile
import threading
import time
from urllib.error import HTTPError
from urllib.request import Request, urlopen

from directory_smoke import until
from load_smoke import stop
from roleplay_smoke import REFERENCE, launch

sys.path.insert(0, str(REFERENCE.parents[1] / "services"))
from directory_server import AccountInvitations, DirectoryHTTPServer
from directory_store import DirectoryStore
from game_invite import issue, read_key
from player_auth import PlayerAuth


def check(bins, root, stack):
    suffix = ".exe" if os.name == "nt" else ""
    server = bins / ("vimp-server" + suffix)
    client = bins / ("vimp-client" + suffix)
    store = DirectoryStore(root / "directory.sqlite")
    auth = PlayerAuth(store)
    password = secrets.token_urlsafe(24)
    for name in ("alice", "bob", "guest"):
        auth.set_password(name, password)
    status = root / "status.json"
    key = root / "join.key"
    subprocess.run([sys.executable, REFERENCE.parents[1] / "services/game_invite.py", "keygen", key],
                   check=True, timeout=5)
    bindings = root / "accounts.json"
    for invalid in ('{"alice":1,"alice":2}', '{"alice":1,"bob":1}', '{"unknown":1}', '{"bob":true}'):
        bindings.write_text(invalid)
        try:
            AccountInvitations(store, key, status, bindings)
        except ValueError:
            continue
        raise AssertionError("Accepted invalid account bindings")
    bindings.write_text('{"alice":20,"bob":21}')
    game = AccountInvitations(store, key, status, bindings)
    http = stack.enter_context(DirectoryHTTPServer(("127.0.0.1", 0), store, game=game))
    thread = threading.Thread(target=http.serve_forever, daemon=True)
    thread.start()
    stack.callback(thread.join, 3)
    stack.callback(http.shutdown)

    def post(action, token=None, expected=200, **body):
        headers = {"Content-Type": "application/json"}
        if token:
            headers["Authorization"] = "Bearer " + token
        url = f"http://127.0.0.1:{http.server_port}/v1/player/{action}"
        try:
            response = urlopen(Request(url, json.dumps(body).encode(), headers), timeout=5)
        except HTTPError as exc:
            response = exc
        with response:
            assert response.code == expected, (action, response.code, expected)
            assert response.headers["Cache-Control"] == "no-store"
            return json.load(response)

    tokens = {name: post("login", name=name, password=password)["token"]
              for name in ("alice", "bob", "guest")}
    post("invite", expected=401)
    post("invite", tokens["guest"], expected=403)
    post("invite", tokens["bob"], expected=400, account=20)
    post("invite", tokens["alice"], expected=503)
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", 0))
        port = sock.getsockname()[1]
    config = json.loads((REFERENCE / "server.json").read_text(encoding="utf8"))
    config.update(port=port)
    path = root / "dedicated.json"
    path.write_text(json.dumps(config))
    lease, log = root / "lease", root / "dedicated.log"
    lease.touch()
    with log.open("wb") as output:
        proc = subprocess.Popen([server, "--config", path, "--world", "empty", "--resources",
                                 REFERENCE / "resources", "--resource-db", root / "profiles.sqlite",
                                 "--status-file", status, "--join-key", key, "--supervisor-lease", lease],
                                stdout=output, stderr=subprocess.STDOUT)
    stack.callback(stop, proc)
    until(lambda: status.exists() or proc.poll() is not None)
    assert proc.poll() is None, log.read_text()

    # ROCLIC
    def ticket(name):
        result = post("invite", tokens[name])
        assert result["name"] == name and len(result["ticket"]) == 112
        return result["ticket"]

    def command(name, text, marker, *, grant=None, topic="character", resources=None):
        credential = grant or ticket(name)
        execution = subprocess.run(
            [client, "--port", str(port), "--name", name, "--run-for-ms", "1100",
             "--resources", resources or REFERENCE / "client", "--command", "rp:" + topic,
             "--command-arg", text], env=dict(os.environ, VIMP_JOIN_TICKET=credential),
            capture_output=True, text=True, timeout=7)
        output = execution.stdout + execution.stderr
        assert credential not in output and tokens[name] not in output
        if marker is None:
            assert execution.returncode and "invitation is required" in output, output
        else:
            assert execution.returncode == 0 and "Disconnected cleanly" in output, output
            assert any(line.endswith("[RESOURCE:rp] rp " + marker) for line in output.splitlines()), (
                name, text, output, log.read_text()[-1600:])

    invite = ticket("alice")
    command("bob", "get", None, grant=invite)
    command("alice", "create 1 Luna", "stored 0 Luna - -", grant=invite)
    command("alice", "get", None, grant=invite)
    command("bob", "get", "read 0 - - -")
    command("bob", "20 select 1", "invalid")
    command("bob", "select 1", "denied")
    command("alice", "select 1", "stored 1 Luna - -")
    command("alice", "profile 1", "read 58 Luna 1 0 0 0")
    guest = issue(read_key(key), status, "alice", 30)
    command("alice", "get", "unbound", grant=guest)
    post("logout", tokens["alice"])
    post("invite", tokens["alice"], expected=401)
    lease.unlink()
    assert proc.wait(timeout=5) == 0
    assert "Disabled " not in log.read_text()
    launch(server, root, "characters 20 get", "[RESOURCE:rp] rp read 1 Luna - -")
    print("Authenticated character ownership and isolation passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", required=True, type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="vimp-accounts-") as tmp, ExitStack() as cleanup:
        check(args.bin_dir.resolve(), Path(tmp), cleanup)
# ROCLIC
