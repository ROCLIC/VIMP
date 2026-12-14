# ROCLIC
import argparse
from contextlib import ExitStack
import json
import os
import pathlib
import re
import socket
import statistics
import subprocess
import tempfile
import time


def stop(process):
    if process.poll() is None:
        process.kill()
        process.wait(timeout=3)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", type=pathlib.Path, required=True)
    parser.add_argument("--config", type=pathlib.Path, required=True)
    parser.add_argument("--clients", type=int, default=16)
    parser.add_argument("--moving", type=int)
    parser.add_argument("--stagger-ms", type=int, default=0)
    args = parser.parse_args()
    moving = min(8, args.clients) if args.moving is None else args.moving
    if not 2 <= args.clients <= 64 or not 0 <= moving <= min(61, args.clients):
        parser.error("Use 2..64 clients and up to 61 moving players")
    if not 0 <= args.stagger_ms <= 100:
        parser.error("Use 0..100 ms between client starts")
    ramp_ms = args.stagger_ms * (args.clients - 1)
    client_ms = 3500 + ramp_ms
    server_ms = client_ms + ramp_ms + 3000
    extension = ".exe" if os.name == "nt" else ""
    server_exe = args.bin_dir / ("vimp-server" + extension)
    client_exe = args.bin_dir / ("vimp-client" + extension)
    with tempfile.TemporaryDirectory(prefix="vimp-load-") as temporary, ExitStack() as cleanup:
        root = pathlib.Path(temporary)
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
            probe.bind(("127.0.0.1", 0))
            port = probe.getsockname()[1]
        config = json.loads(args.config.read_text(encoding="utf-8"))
        config.pop("startResources", None)
        config.pop("resourceSettings", None)
        config.pop("resourceProfileIntervalMs", None)
        config.update(host="127.0.0.1", port=port, maxPlayers=args.clients, logLevel="info")
        config_path = root / "server.json"
        config_path.write_text(json.dumps(config), encoding="utf-8")

        def spawn(command, path):
            with path.open("w", encoding="utf-8") as log:
                process = subprocess.Popen(command, stdout=log, stderr=subprocess.STDOUT)
            cleanup.callback(stop, process)
            return process

        server_log = root / "server.log"
        server = spawn([server_exe, "--config", config_path, "--run-for-ms", str(server_ms),
                        "--world-capacity", str(max(11, moving + 3))], server_log)
        deadline = time.monotonic() + 5
        while "Waiting for connections" not in server_log.read_text(encoding="utf-8"):
            if server.poll() is not None or time.monotonic() >= deadline:
                raise AssertionError(server_log.read_text(encoding="utf-8"))
            time.sleep(0.025)

        # ROCLIC
        clients = []
        for index in range(args.clients):
            path = root / f"client-{index}.log"
            command = [client_exe, "--host", "127.0.0.1", "--port", str(port), "--name", f"Load{index}",
                       "--run-for-ms", str(client_ms)]
            if index < moving:
                command += ["--move", "east"]
            clients.append((spawn(command, path), path))
            if args.stagger_ms and index + 1 < args.clients:
                time.sleep(args.stagger_ms / 1000)

        sessions = set()
        players = set()
        rtts = []
        for index, (client, path) in enumerate(clients):
            code = client.wait(timeout=client_ms / 1000 + 5)
            output = path.read_text(encoding="utf-8")
            assert code == 0 and "Disconnected cleanly" in output, output
            session = re.search(r"Handshake complete; session (\d+)", output)
            samples = re.findall(r"RTT ([\d.]+) ms", output)
            assert session and samples, output
            sessions.add(int(session[1]))
            rtts.extend(map(float, samples))
            if index < moving:
                entity = re.search(r"\[PLAYER\] Controlling entity (\d+) \(player\)", output)
                assert entity, output
                players.add(int(entity[1]))
                coordinates = [
                    float(x) for x in re.findall(rf"\[WORLD\] Entity {entity[1]} position ([-\d.]+),", output)
                ]
                assert len(coordinates) >= 2 and coordinates[-1] > coordinates[0], output
        assert len(sessions) == args.clients and len(players) == moving, (sessions, players)
        assert server.wait(timeout=8) == 0
        lines = server_log.read_text(encoding="utf-8").splitlines()
        connected = [i for i, line in enumerate(lines) if re.search(r"Client \d+ connected", line)]
        disconnected = [i for i, line in enumerate(lines) if "Client requested disconnect" in line]
        assert len(connected) == len(disconnected) == args.clients, lines
        assert max(connected) < min(disconnected), lines
        p95 = statistics.quantiles(rtts, n=20, method="inclusive")[18]
        print(f"{args.clients} concurrent sessions, {moving} moving players, clean disconnects. "
              f"RTT over {len(rtts)} samples: median {statistics.median(rtts):.2f} ms, "
              f"p95 {p95:.2f} ms, maximum {max(rtts):.2f} ms")


if __name__ == "__main__":
    main()
# ROCLIC
