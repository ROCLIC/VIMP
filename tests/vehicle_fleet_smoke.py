# ROCLIC
"""Verify two independently driven demo vehicles survive a dedicated server restart."""
import argparse
from contextlib import ExitStack, closing, contextmanager
import json
import os
from pathlib import Path
import re
import socket
import sqlite3
import subprocess
import sys
import tempfile
import time


VEHICLE_CONTROL = re.compile(r"\[PLAYER\] Controlling entity (\d+) \(vehicle\)")
VEHICLE_POSITION = re.compile(
    r"\[WORLD\] Entity (\d+) position (-?\d+\.\d+), (-?\d+\.\d+), (-?\d+\.\d+) \(vehicle\)"
)
DRIVER_SESSION = re.compile(r"\[CLIENT\] Handshake complete; session (\d+)")
PLAYER_EVENT = re.compile(
    r"\[PLAYER\] Client (\d+) (connected|disconnected: Client requested disconnect)$", re.MULTILINE
)


def read_output(path):
    return path.read_text(encoding="utf-8", errors="replace")


@contextmanager
def logged_process(command, path, env):
    with path.open("wb") as log:
        process = subprocess.Popen(command, cwd=path.parent, stdin=subprocess.DEVNULL,
                                   stdout=log, stderr=subprocess.STDOUT, env=env)
    try:
        yield process
    finally:
        if process.poll() is None:
            process.kill()
            process.wait(timeout=3)


def wait_for_log(process, path, pattern):
    deadline = time.monotonic() + 5
    while time.monotonic() < deadline:
        if match := pattern.search(read_output(path)):
            return match
        if process.poll() is not None:
            raise RuntimeError(f"{path.name} exited before {pattern.pattern!r} ({process.returncode})")
        time.sleep(0.025)
    raise RuntimeError(f"Timed out waiting for {pattern.pattern!r} in {path.name}")


def finish_client(process, path):
    status = process.wait(timeout=7)
    output = read_output(path)
    if status != 0 or "Disconnected cleanly" not in output:
        raise RuntimeError(f"{path.name} did not disconnect cleanly (exit code {status})")
    return output


def observe_fleet(client_command, path, env):
    command = [*client_command, "--name", "FleetObserver", "--run-for-ms", "900"]
    with logged_process(command, path, env) as observer:
        output = finish_client(observer, path)
    positions = {entity: (float(x), float(y), float(z))
                 for entity, x, y, z in VEHICLE_POSITION.findall(output)}
    if len(positions) != 2:
        raise RuntimeError(f"{path.name} observed {len(positions)} vehicles, expected two")
    return positions


def drive_fleet(client_command, folder, env):
    ids = []
    sessions = []
    with ExitStack() as drivers:
        clients = []
        for name, duration in (("FleetFirst", "3300"), ("FleetSecond", "2200")):
            path = folder / f"{name}.log"
            command = [*client_command, "--name", name, "--drive", "east", "--run-for-ms", duration]
            driver = drivers.enter_context(logged_process(command, path, env))
            clients.append((driver, path))
            ids.append(wait_for_log(driver, path, VEHICLE_CONTROL).group(1))
        for driver, path in clients:
            output = finish_client(driver, path)
            if not (session := DRIVER_SESSION.search(output)):
                raise RuntimeError(f"{path.name} did not report its session")
            sessions.append(session.group(1))
    if len(set(ids)) != 2 or len(set(sessions)) != 2:
        raise RuntimeError(f"Expected separate vehicles and sessions, saw IDs {ids} and sessions {sessions}")
    return ids, set(sessions)


# ROCLIC
def run_scenario(folder, base_config, server_exe, client_exe, database, env):
    folder.mkdir()
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", 0))
        port = probe.getsockname()[1]
    config = dict(base_config, host="127.0.0.1", port=port, maxPlayers=2, logLevel="info",
                  interestRadius=0)
    for option in ("startResources", "resourceSettings", "resourceProfileIntervalMs"):
        config.pop(option, None)
    config_path = folder / "server.json"
    config_path.write_text(json.dumps(config), encoding="utf-8")
    lease = folder / "supervisor.lease"
    server_log = folder / "server.log"
    lease.touch()
    server_command = [server_exe, "--config", config_path, "--demo-vehicles", "2",
                      "--vehicle-db", database, "--supervisor-lease", lease, "--run-for-ms", "18000"]
    client_command = [client_exe, "--host", "127.0.0.1", "--port", str(port)]
    with logged_process(server_command, server_log, env) as server:
        try:
            wait_for_log(server, server_log, re.compile(r"\[SERVER\] Waiting for connections"))
            before = observe_fleet(client_command, folder / "before.log", env)
            ids, sessions = drive_fleet(client_command, folder, env)
            after = observe_fleet(client_command, folder / "after.log", env)
        finally:
            lease.unlink(missing_ok=True)
            status = server.wait(timeout=4)

    server_output = read_output(server_log)
    if status != 0 or "Stopped cleanly" not in server_output:
        raise RuntimeError(f"Dedicated server did not stop cleanly (exit code {status})")
    events = [event for session, event in PLAYER_EVENT.findall(server_output) if session in sessions]
    disconnect = "disconnected: Client requested disconnect"
    if events != ["connected", "connected", disconnect, disconnect]:
        raise RuntimeError(f"Expected overlapping drivers with clean disconnects, saw {events}")

    for entity in ids:
        if entity not in before or entity not in after:
            raise RuntimeError(f"Observer did not see controlled vehicle {entity}")
        start, end = before[entity], after[entity]
        if end[0] <= start[0] or end[1:] != start[1:]:
            raise RuntimeError(f"Vehicle {entity} did not advance east from {start} to {end}")
    return [before[entity] for entity in ids], [after[entity] for entity in ids]


def interrupt_fleet_write(database):
    # ROCLIC
    # Only the test process opens this temporary file. Exit before either update commits.
    program = """
import os
import sqlite3
import sys

db = sqlite3.connect(sys.argv[1])
db.execute("PRAGMA journal_mode=DELETE")
db.execute("PRAGMA cache_size=1")
db.execute("BEGIN IMMEDIATE")
db.execute("UPDATE vehicle_positions SET x=-651 WHERE slot=1")
db.execute("UPDATE vehicle_state SET paint=10 WHERE slot=2")
os._exit(73)
"""
    result = subprocess.run([sys.executable, "-c", program, str(database)], timeout=5, check=False)
    if result.returncode != 73 or not Path(str(database) + "-journal").exists():
        raise RuntimeError("Interrupted fleet writer did not leave a rollback journal")



def main():
    parser = argparse.ArgumentParser(description="Check demo vehicle persistence through a restart.")
    parser.add_argument("--bin-dir", type=Path, required=True)
    parser.add_argument("--config", type=Path, required=True)
    parser.add_argument("--restart-bin-dir", type=Path, help="Restart with a different distribution")
    args = parser.parse_args()
    suffix = ".exe" if os.name == "nt" else ""
    bin_dir = args.bin_dir.resolve()
    server = bin_dir / f"vimp-server{suffix}"
    client = bin_dir / f"vimp-client{suffix}"
    restart_server = server
    if args.restart_bin_dir:
        restart_server = args.restart_bin_dir.resolve(strict=True) / server.name
        if restart_server.read_bytes() == server.read_bytes():
            parser.error("Restart compatibility requires distinct server binaries")
    env = os.environ.copy()
    env.pop("VIMP_JOIN_TICKET", None)

    with tempfile.TemporaryDirectory(prefix="vimp-vehicle-fleet-") as directory:
        folder = Path(directory)
        database = folder / "vehicle fleet.sqlite"
        try:
            config = json.loads(args.config.read_text(encoding="utf-8"))
            if not isinstance(config, dict):
                raise ValueError("The server configuration must be a JSON object")
            _, saved = run_scenario(folder / "first", config, server, client, database, env)
            if not database.is_file() or not database.stat().st_size:
                raise RuntimeError("The first run did not create a vehicle database")
            with closing(sqlite3.connect(database)) as db:
                headings = db.execute("SELECT slot,yaw FROM vehicle_state ORDER BY slot").fetchall()
                if headings != [(1, 9000), (2, 9000)]:
                    raise RuntimeError(f"Unexpected saved headings {headings}")
                db.execute("UPDATE vehicle_state SET paint=1193046,parts=5 WHERE slot=2")
                db.commit()
            interrupt_fleet_write(database)
            restored, advanced = run_scenario(folder / "restart", config, restart_server, client, database, env)
            with closing(sqlite3.connect(database)) as db:
                if db.execute("PRAGMA integrity_check").fetchall() != [("ok",)]:
                    raise RuntimeError("Fleet database failed integrity check")
                details = db.execute("SELECT slot,paint,parts FROM vehicle_state ORDER BY slot").fetchall()
                if details != [(1, 0, 0), (2, 1193046, 5)]:
                    raise RuntimeError(f"Vehicle details changed on restart {details}")
            if restored != saved:
                raise RuntimeError(f"Expected the saved vehicle positions {saved}, restored {restored}")
        except (OSError, RuntimeError, ValueError, subprocess.TimeoutExpired) as error:
            print(f"Vehicle fleet smoke test failed: {error}", file=sys.stderr)
            for path in sorted(folder.glob("*/*.log")):
                tail = "\n".join(read_output(path).splitlines()[-20:])
                print(f"{path.parent.name}/{path.name} (tail)\n{tail}", file=sys.stderr)
            return 1
    print(f"Two vehicles restored their positions {restored} and drove east to {advanced}.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
# ROCLIC
