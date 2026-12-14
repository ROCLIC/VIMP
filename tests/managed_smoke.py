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
                    login, response = request("login", {"name": "operator", "password": password})
                    headers["Cookie"] = response["Set-Cookie"].split(";", 1)[0]
                    request("managed/action", {"action": "start"}, status=403)
                    headers["X-VIMP-CSRF"] = login["csrf"]
                    action("start")
                    initial = until(lambda: (value := state())["state"] == "running" and value)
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
                    client = subprocess.Popen(
                        [exe, "--port", str(port), "--name", "Fixture", "--move", "east", "--run-for-ms", "1800"],
                        env=dict(os.environ, VIMP_JOIN_TICKET=invite["token"]),
                        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding="utf-8",
                    )
                    until(lambda: state()["players"] == 1)
                    output, _ = client.communicate(timeout=5)
                    assert client.returncode == 0 and "(1 entities)" in output, output
                    action("restart")
                    current = until(lambda: (value := state())["state"] == "running" and value["run"] == 2 and value)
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
