# ROCLIC
import argparse
import json
import os
import pathlib
import socket
import subprocess
import sys
import tempfile
import threading
import time
from unittest.mock import patch
from urllib.error import HTTPError
from urllib.request import Request, urlopen

from directory_smoke import until
from load_smoke import stop
from vehicle_fleet_smoke import VEHICLE_POSITION


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--services", type=pathlib.Path, required=True)
    parser.add_argument("--bin-dir", type=pathlib.Path, required=True)
    parser.add_argument("--config", type=pathlib.Path, required=True)
    args = parser.parse_args()
    sys.path.insert(0, str(args.services.resolve()))
    from directory_server import DirectoryHTTPServer
    from directory_store import DirectoryStore
    from managed_server import ManagedServer
    from panel_roles import WRITES
    from operator_auth import OperatorAuth
    from panel_api import PanelRoutes

    password = "Dedicated test fixture"
    with tempfile.TemporaryDirectory(prefix="vimp-operations-") as temporary:
        root = pathlib.Path(temporary)
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
            probe.bind(("127.0.0.1", 0))
            port = probe.getsockname()[1]
        config = root / "server.json"
        content = json.dumps(dict(json.loads(args.config.read_text(encoding="utf-8")),
                                  port=port, interestRadius=50))
        config.write_text(content, encoding="utf-8")
        key = root / "fixture.join-key"
        subprocess.run([sys.executable, args.services / "game_invite.py", "keygen", key], check=True, timeout=4)
        store = DirectoryStore(root / "directory.sqlite")
        OperatorAuth(store).set_password("operator", password)
        OperatorAuth(store).set_password("helper", password, role="viewer")
        presence_token = store.enroll("local", "Managed", "127.0.0.1", port)
        with ManagedServer(args.bin_dir, config, join_key=key, world="empty", store=store,
                           entry="local", world_capacity=1024) as managed:
            with DirectoryHTTPServer(("127.0.0.1", 0), store) as service:
                origin = f"http://127.0.0.1:{service.server_port}"
                service.panel = PanelRoutes(origin, store, managed)
                thread = threading.Thread(target=service.serve_forever, daemon=True)
                thread.start()
                headers = {"Content-Type": "application/json", "Origin": origin}

                def request(path, data=None, status=200):
                    query = Request(origin + "/v1/admin/" + path, headers=headers,
                                    data=json.dumps(data).encode("utf-8") if data is not None else None)
                    try:
                        with urlopen(query, timeout=5) as reply:
                            assert reply.status == status
                            return json.load(reply), reply.headers
                    except HTTPError as error:
                        with error:
                            assert error.code == status, (path, error.code, error.read())
                            return None, error.headers

                def state():
                    return request("managed")[0]["managed"]

                def action(verb):
                    return request("managed/action", {"action": verb}, status=202)

                # ROCLIC
                client = None
                try:
                    request("managed", status=401)
                    with patch.object(service.panel.auth.throttle, "allow", return_value=False):
                        request("login", {"name": "operator", "password": password}, status=429)
                    login, response = request("login", {"name": "operator", "password": password})
                    headers["Cookie"] = response["Set-Cookie"].split(";", 1)[0]
                    request("managed/action", {"action": "start"}, status=403)
                    request("managed/moderate", {"action": "ban", "name": "Visitor", "seconds": 60},
                            status=403)
                    headers["X-VIMP-CSRF"] = login["csrf"]
                    action("start")
                    initial = until(lambda: (value := state())["state"] == "running" and value)
                    with patch.object(store, "begin_audit", side_effect=OSError("audit unavailable")):
                        with patch.object(managed, "action", wraps=managed.action) as dispatch:
                            request("managed/action", {"action": "restart"}, status=503)
                            dispatch.assert_not_called()
                    assert state()["generation"] == initial["generation"]
                    with patch.object(managed, "control", side_effect=PermissionError("Reader busy")):
                        request("managed/command", {"generation": initial["generation"], "name": "harbor:echo",
                                                    "argument": "hello"}, status=503)
                    assert initial["world"] == "empty" and initial["world_capacity"] == 1024
                    assert initial["demo_vehicles"] is None and not initial["vehicle_persistence"]
                    assert initial["players"] == 0 and initial["pid"]
                    assert store.list_servers()[0]["id"] == "local"
                    forged_presence = Request(origin + "/v1/heartbeat",
                                              headers={"Content-Type": "application/json",
                                                       "Authorization": "Bearer " + presence_token},
                                              data=b'{"players":10,"capacity":16,"online":true}')
                    try:
                        with urlopen(forged_presence, timeout=5):
                            raise AssertionError("A manual heartbeat updated a managed entry")
                    except HTTPError as error:
                        assert error.code == 401
                    request("managed/action", {"action": "start"}, status=409)
                    invite, _ = request("managed/invite", {"name": "Fixture", "seconds": 60}, status=201)
                    exe = args.bin_dir / ("vimp-client.exe" if os.name == "nt" else "vimp-client")
                    former = managed.invite("Former", 60)
                    def access(action, status=200, **fields):
                        request("managed/moderate", dict(fields, action=action), status=status)
                    access("allow", 400, name=" ")
                    access("restrict", 400, scope="other")
                    access("restrict")
                    request("managed/invite", {"name": "Fixture", "seconds": 60}, status=409)
                    access("allow", name=" Fixture ")
                    access("allow", 409, name="fixture")
                    access("restrict", 409)
                    assert DirectoryStore(store.database).allowlist("local") == {
                        "enabled": True, "players": ["fixture"]}
                    assert not store.blocked("local", "FIXTURE")
                    assert not store.blocked("other", "Former")
                    request("managed/invite", {"name": "Former", "seconds": 60}, status=409)
                    time.sleep(0.6)
                    rejected = subprocess.run(
                        [exe, "--port", str(port), "--name", "Former", "--run-for-ms", "700"],
                        env=dict(os.environ, VIMP_JOIN_TICKET=former), capture_output=True,
                        text=True, encoding="utf-8", timeout=5)
                    assert rejected.returncode != 0 and "invitation is required" in (
                        rejected.stdout + rejected.stderr), rejected.stdout
                    access("unrestrict")
                    denied = managed.invite("Visitor", 60)
                    initial_time = int(time.time())
                    ban = {"action": "ban", "name": " visitor ", "seconds": 60}
                    request("managed/moderate", dict(ban, seconds=0), status=400)
                    response, _ = request("managed/moderate", ban)
                    assert response["expires"] > time.time()
                    request("managed/moderate", ban, status=409)
                    assert DirectoryStore(store.database).blocked("local", "VISITOR")
                    assert not store.blocked("other", "Visitor")
                    request("managed/invite", {"name": "Visitor", "seconds": 60}, status=409)
                    store.ban("local", "Short", 2, operator="operator")
                    assert store.blocked("local", "Short")
                    time.sleep(0.6)
                    refused = subprocess.run(
                        [exe, "--port", str(port), "--name", "Visitor", "--run-for-ms", "700"],
                        env=dict(os.environ, VIMP_JOIN_TICKET=denied), capture_output=True,
                        text=True, encoding="utf-8", timeout=5)
                    assert refused.returncode != 0 and "invitation is required" in (
                        refused.stdout + refused.stderr), refused.stdout
                    until(lambda: not store.blocked("local", "Short"))
                    assert managed.invite("Short", 30)
                    access("allow", name="Live")
                    access("restrict")
                    time.sleep(0.6)
                    client = subprocess.Popen(
                        [exe, "--port", str(port), "--name", "Fixture", "--move", "east", "--run-for-ms", "1800"],
                        env=dict(os.environ, VIMP_JOIN_TICKET=invite["token"]),
                        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding="utf-8",
                    )
                    until(lambda: state()["players"] == 1)
                    output, _ = client.communicate(timeout=5)
                    assert client.returncode == 0 and "(1 entities)" in output, output
                    live = managed.invite("Live", 30)
                    client = subprocess.Popen(
                        [exe, "--port", str(port), "--name", "Live", "--run-for-ms", "10000"],
                        env=dict(os.environ, VIMP_JOIN_TICKET=live), stdout=subprocess.PIPE,
                        stderr=subprocess.STDOUT, text=True, encoding="utf-8")
                    until(lambda: any("verified for Live" in line for line in state()["logs"]))
                    store.ban("local", "Live", 60, operator="operator")
                    output, _ = client.communicate(timeout=5)
                    assert client.returncode != 0 and "Access suspended" in output, output
                    assert store.blocked("local", "Live")
                    ticket = managed.invite("Fixture", 30)
                    client = subprocess.Popen(
                        [exe, "--port", str(port), "--name", "Fixture", "--run-for-ms", "10000"],
                        env=dict(os.environ, VIMP_JOIN_TICKET=ticket), stdout=subprocess.PIPE,
                        stderr=subprocess.STDOUT, text=True, encoding="utf-8")
                    until(lambda: state()["players"] == 1)
                    access("disallow", name="fixture")
                    output, _ = client.communicate(timeout=5)
                    assert client.returncode != 0 and "Access suspended" in output, output
                    access("disallow", 409, name="fixture")
                    clock = [100.]
                    managed.schedule_clock = lambda: clock[0]
                    def schedule(delay):
                        return request("managed/schedule", {"generation": initial["generation"], "seconds": delay})
                    admin = headers.copy()
                    headers = {"Content-Type": "application/json", "Origin": origin}
                    helper, cookie = request("login", {"name": "helper", "password": password})
                    headers.update({"Cookie": cookie["Set-Cookie"].split(";", 1)[0], "X-VIMP-CSRF": helper["csrf"]})
                    for route in WRITES:
                        request(route, {}, status=403)
                    for route in ("permissions", "security", "managed/config"):
                        request(route, status=403)
                    denied = {a["action"] for a in store.recent_audit()
                              if a["operator"] == "helper" and a["result"] == 403}
                    assert denied == set(WRITES) | {"permissions/read", "security/read", "managed/config/read"}
                    assert not state()["logs"] and "bans" not in state() and "allowlist" not in state()
                    access("unrestrict", 403)
                    service.panel.access.assign("operator", {"name": "helper", "role": "operator"})
                    def reads(actor):
                        return [a for a in store.recent_audit() if a["operator"] == actor and
                                a["action"].endswith("/read") and a["result"] == 200]
                    assert not reads("helper")
                    for _ in range(3):
                        assert "bans" not in state()
                    entries = reads("helper")
                    assert {(a["action"], a["scope"]) for a in entries} == {("managed/logs/read", "local")}
                    assert sum(int(a["detail"][1:]) for a in entries) == 3 and len(entries) <= 2
                    service.panel.access.assign("operator", {"name": "helper", "role": "moderator"})
                    assert state()["bans"] and not state()["logs"]
                    assert any(a["action"] == "managed/bans/read" and a["scope"] == "local"
                               for a in reads("helper"))
                    assert "audit" not in request("overview")[0]
                    assert not any(a["action"] == "overview/audit/read" for a in reads("helper"))
                    service.panel.access.assign("operator", {"name": "helper", "role": "operator"})
                    schedule(5)
                    service.panel.access.assign("operator", {"name": "helper", "role": "viewer"})
                    clock[0] = 105.
                    until(lambda: not state()["restart_at"])
                    assert state()["pid"] == initial["pid"]
                    assert any(a["action"] == "managed/dispatch" and a["result"] == 403 and
                               a["operator"] == "helper" for a in store.recent_audit())
                    headers = admin
                    schedule(12)
                    schedule(30)
                    clock[0] = 115.
                    time.sleep(.45)
                    assert state()["pid"] == initial["pid"]
                    schedule(0)
                    clock[0] = 140.
                    time.sleep(.45)
                    assert state()["pid"] == initial["pid"] and not state()["restart_at"]
                    schedule(10)
                    clock[0] = 150.
                    current = until(lambda: (value := state())["state"] == "running" and value["run"] == 2 and value)
                    request("managed/invite", {"name": "Visitor", "seconds": 60}, status=409)
                    actions = [entry["action"] for entry in store.overview()["activity"]]
                    assert any(a["action"] == "managed/dispatch" and a["result"] == 202 and
                               a["operator"] == "operator" for a in store.recent_audit())
                    assert actions.count("scheduled_restart") == 1 and "reschedule" in actions and "cancel" in actions
                    assert {b["player"] for b in current["bans"]} == {"visitor", "live"}
                    assert current["allowlist"] == {"enabled": True, "players": ["live"]}
                    request("managed/invite", {"name": "Fixture", "seconds": 60}, status=409)
                    access("unrestrict")
                    lift = {"action": "unban", "name": "Visitor"}
                    request("managed/moderate", dict(lift, scope="other"), status=400)
                    request("managed/moderate", lift)
                    request("managed/moderate", lift, status=409)
                    history, _ = request("overview")
                    assert any(a["action"] == "overview/audit/read" and a["scope"] == "@directory"
                               for a in reads("operator"))
                    assert all(secret not in json.dumps(history["audit"]) for secret in
                               (login["csrf"], admin["Cookie"], invite["token"]))
                    actions = [item for item in history["activity"] if item["target"] == "local/visitor"]
                    assert [item["action"] for item in actions] == ["unban", "ban"]
                    assert all(item["operator"] == "operator" and
                               initial_time <= item["recorded_at"] <= int(time.time()) for item in actions)
                    assert actions[0]["recorded_at"] >= actions[1]["recorded_at"]
                    assert DirectoryStore(store.database).overview()["activity"] == history["activity"]
                    assert not any(b["player"] == "visitor" for b in state()["bans"])
                    ticket = managed.invite("Visitor", 30)
                    time.sleep(.6)
                    admitted = subprocess.run(
                        [exe, "--port", str(port), "--name", "Visitor", "--move", "east", "--run-for-ms", "1200"],
                        env=dict(os.environ, VIMP_JOIN_TICKET=ticket), capture_output=True,
                        text=True, encoding="utf-8", timeout=5)
                    assert admitted.returncode == 0 and "(1 entities)" in admitted.stdout, admitted.stdout
                    assert current["pid"] != initial["pid"]
                    assert any("Lease ended" in line for line in current["logs"])
                    config.write_text('{"port": 0}', encoding="utf-8")
                    action("restart")
                    failed = until(lambda: (value := state())["state"] == "failed" and value)
                    assert failed["exit_code"] != 0 and failed["pid"] is None
                    assert any("[FATAL]" in line for line in failed["logs"])
                    config.write_text(content, encoding="utf-8")
                    action("start")
                    until(lambda: state()["state"] == "running")
                    action("stop")
                    stopped = until(lambda: (value := state())["state"] == "stopped" and value)
                    assert stopped["exit_code"] == 0 and stopped["pid"] is None
                    assert store.list_servers() == []
                    assert invite["token"] not in str(stopped)
                    history, _ = request("overview")
                    assert history["activity"][0]["action"] == "stop_requested"

                    vehicle_db = root / "managed-fleet.sqlite"
                    with ManagedServer(args.bin_dir, config, demo_vehicles=2, vehicle_db=vehicle_db) as fleet:
                        service.panel.managed = fleet
                        action("start")
                        running = until(lambda: (value := state())["state"] == "running" and value)
                        assert running["demo_vehicles"] == 2 and running["vehicle_persistence"], running
                        assert vehicle_db.name not in json.dumps(running), running
                        observer = subprocess.run(
                            [exe, "--port", str(port), "--name", "FleetObserver", "--run-for-ms", "900"],
                            capture_output=True, text=True, encoding="utf-8", timeout=5,
                            env={name: value for name, value in os.environ.items()
                                 if name.upper() != "VIMP_JOIN_TICKET"},
                        )
                        assert observer.returncode == 0, observer.stdout + observer.stderr
                        vehicle_ids = {entity for entity, *_ in VEHICLE_POSITION.findall(observer.stdout)}
                        assert len(vehicle_ids) == 2, observer.stdout
                        action("restart")
                        resumed = until(lambda: (value := state())["state"] == "running"
                                        and value["run"] == 2 and value)
                        assert resumed["demo_vehicles"] == 2 and resumed["vehicle_persistence"], resumed
                        assert vehicle_db.is_file() and vehicle_db.stat().st_size > 0
                        action("stop")
                        until(lambda: state()["state"] == "stopped")
                finally:
                    if client is not None:
                        stop(client)
                    service.shutdown()
                    thread.join(timeout=5)
    print("Managed server verified private play, recovery, fleet persistence and graceful restart")


if __name__ == "__main__":
    main()
# ROCLIC
