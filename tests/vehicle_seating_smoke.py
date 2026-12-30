# ROCLIC
"""Exercise interactive vehicle seating with two real VIMP clients."""
import argparse
from contextlib import contextmanager
import json
import os
from pathlib import Path
import re
import socket
import subprocess
import sys
import tempfile
import time

from vehicle_fleet_smoke import finish_client, logged_process, read_output, wait_for_log


ON_FOOT_CONTROL = re.compile(r"\[PLAYER\] Controlling entity (\d+) \(player\)")
DRIVER_SEAT = re.compile(r"\[VEHICLE\] Driver entity (\d+) seat 0\b")
PASSENGER_SEAT = re.compile(r"\[VEHICLE\] Passenger entity (\d+) seat 1\b")
EXITED = re.compile(r"\[VEHICLE\] On foot\b")
WORLD_POSITION = re.compile(r"\[WORLD\] Entity (\d+) position (-?\d+\.\d+), ")


@contextmanager
def interactive_client(command, path, env):
    with path.open("wb") as log:
        process = subprocess.Popen(command, cwd=path.parent, env=env, stdin=subprocess.PIPE,
                                   stdout=log, stderr=subprocess.STDOUT)
    try:
        yield process
    finally:
        try:
            process.stdin.close()
        finally:
            if process.poll() is None:
                process.kill()
                process.wait(timeout=3)


def send_key(process, key):
    process.stdin.write(key)
    process.stdin.flush()


def wait_for_output(process, path, condition, description, *, offset=0):
    deadline = time.monotonic() + 5
    while time.monotonic() < deadline:
        if result := condition(read_output(path)[offset:]):
            return result
        if process.poll() is not None:
            raise RuntimeError(f"{path.name} exited before {description} (code {process.returncode})")
        time.sleep(0.025)
    raise RuntimeError(f"Timed out waiting for {description} in {path.name}")


def request_seat(process, path, key, event):
    offset = len(read_output(path))
    send_key(process, key)
    return wait_for_output(process, path, event.search, event.pattern, offset=offset)


def latest_positions(output, *entities):
    # A complete sample contains every requested entity in the same snapshot.
    snapshots = output.split("[WORLD] Snapshot ")[1:]
    for snapshot in reversed(snapshots):
        positions = dict(WORLD_POSITION.findall(snapshot))
        if all(entity in positions for entity in entities):
            return tuple(float(positions[entity]) for entity in entities)
    return None


# ROCLIC
def test_seating(client_command, folder, env):
    driver_log, passenger_log = folder / "driver.log", folder / "passenger.log"
    with (
        interactive_client([*client_command, "--name", "SeatingDriver"], driver_log, env) as driver,
        interactive_client(
            [*client_command, "--name", "SeatingPassenger"], passenger_log, env
        ) as passenger,
    ):
        driver_avatar = wait_for_log(driver, driver_log, ON_FOOT_CONTROL)[1]
        passenger_avatar = wait_for_log(passenger, passenger_log, ON_FOOT_CONTROL)[1]
        vehicle = request_seat(driver, driver_log, b"E", DRIVER_SEAT)[1]
        if request_seat(passenger, passenger_log, b"p", PASSENGER_SEAT)[1] != vehicle:
            raise RuntimeError("Passenger and driver entered different vehicles")

        start = wait_for_output(
            passenger, passenger_log, lambda output: latest_positions(output, vehicle, passenger_avatar),
            "a snapshot of the occupied vehicle and passenger avatar", offset=len(read_output(passenger_log)),
        )
        movement_offset = len(read_output(passenger_log))
        send_key(driver, b"d")

        def moved(output):
            current = latest_positions(output, vehicle, passenger_avatar)
            return current and all(after - before >= 0.5 for before, after in zip(start, current))

        wait_for_output(passenger, passenger_log, moved, "replicated movement of vehicle and passenger",
                        offset=movement_offset)
        request_seat(driver, driver_log, b"f", EXITED)

        def stationary(output):
            positions = [x for entity, x in WORLD_POSITION.findall(output) if entity == driver_avatar]
            return len(positions) >= 2 and positions[-1] == positions[-2]

        wait_for_output(driver, driver_log, stationary, "two stationary walking snapshots after exit",
                        offset=len(read_output(driver_log)))
        if request_seat(driver, driver_log, b"e", DRIVER_SEAT)[1] != vehicle:
            raise RuntimeError("Driver re-entered a different vehicle")
        request_seat(passenger, passenger_log, b"F", EXITED)

        for process, path in ((driver, driver_log), (passenger, passenger_log)):
            send_key(process, b"q")
            finish_client(process, path)


def run_dedicated(config, server, client, folder, env):
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", 0))
        port = probe.getsockname()[1]

    for option in ("startResources", "resourceSettings", "resourceProfileIntervalMs"):
        config.pop(option, None)
    config.update(host="127.0.0.1", port=port, maxPlayers=2, logLevel="info", interestRadius=0)
    config_path = folder / "server.json"
    config_path.write_text(json.dumps(config), encoding="utf-8")
    lease = folder / "supervisor.lease"
    lease.touch()
    server_log = folder / "server.log"
    server_command = [server, "--config", config_path, "--world", "demo",
                      "--supervisor-lease", lease, "--run-for-ms", "20000"]
    client_command = [client, "--host", "127.0.0.1", "--port", str(port), "--interactive", "walk",
                      "--run-for-ms", "15000"]
    with logged_process(server_command, server_log, env) as dedicated:
        try:
            wait_for_log(dedicated, server_log, re.compile(r"\[SERVER\] Waiting for connections"))
            test_seating(client_command, folder, env)
        finally:
            lease.unlink(missing_ok=True)
            status = dedicated.wait(timeout=4)
    if status != 0 or "Stopped cleanly" not in read_output(server_log):
        raise RuntimeError(f"Dedicated server did not stop cleanly (exit code {status})")


def main():
    parser = argparse.ArgumentParser(description="Check interactive vehicle seating on loopback.")
    parser.add_argument("--bin-dir", required=True, type=Path)
    parser.add_argument("--config", required=True, type=Path)
    parser.add_argument("--client-bin-dir", type=Path, help="Drive with clients from another distribution")
    args = parser.parse_args()
    suffix = ".exe" if os.name == "nt" else ""
    bin_dir = args.bin_dir.resolve()
    client = bin_dir / f"vimp-client{suffix}"
    if args.client_bin_dir:
        other = args.client_bin_dir.resolve(strict=True) / client.name
        if client.read_bytes() == other.read_bytes():
            parser.error("Seating compatibility requires distinct client binaries")
        client = other
    env = os.environ.copy()
    env.pop("VIMP_JOIN_TICKET", None)
    with tempfile.TemporaryDirectory(prefix="vimp-vehicle-seating-") as directory:
        folder = Path(directory)
        try:
            config = json.loads(args.config.read_text(encoding="utf-8"))
            if not isinstance(config, dict):
                raise ValueError("The server configuration must be a JSON object")
            run_dedicated(config, bin_dir / f"vimp-server{suffix}", client, folder, env)
        except (OSError, RuntimeError, ValueError, subprocess.TimeoutExpired) as error:
            print(f"Vehicle seating smoke test failed: {error}", file=sys.stderr)
            for path in sorted(folder.glob("*.log")):
                tail = "\n".join(read_output(path).splitlines()[-30:])
                print(f"{path.name} (tail)\n{tail}", file=sys.stderr)
            return 1
    print("The driver entered, moved with a passenger, exited and re-entered. Both clients disconnected cleanly.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
# ROCLIC
