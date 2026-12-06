# ROCLIC
import argparse
from contextlib import ExitStack
import json
import os
import pathlib
import re
import socket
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
    args = parser.parse_args()
    extension = ".exe" if os.name == "nt" else ""
    server_exe = args.bin_dir / ("vimp-server" + extension)
    client_exe = args.bin_dir / ("vimp-client" + extension)
    with tempfile.TemporaryDirectory(prefix="vimp-load-") as temporary, ExitStack() as cleanup:
        root = pathlib.Path(temporary)
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
            probe.bind(("127.0.0.1", 0))
            port = probe.getsockname()[1]
        config = json.loads(args.config.read_text(encoding="utf-8"))
        config.update(port=port, maxPlayers=16, logLevel="info")
        config_path = root / "server.json"
        config_path.write_text(json.dumps(config), encoding="utf-8")

        def spawn(command, path):
            with path.open("w", encoding="utf-8") as log:
                process = subprocess.Popen(command, stdout=log, stderr=subprocess.STDOUT)
            cleanup.callback(stop, process)
            return process

        server_log = root / "server.log"
        server = spawn([server_exe, "--config", config_path, "--run-for-ms", "6500"], server_log)
        deadline = time.monotonic() + 5
        while "Waiting for connections" not in server_log.read_text(encoding="utf-8"):
            if server.poll() is not None or time.monotonic() >= deadline:
                raise AssertionError(server_log.read_text(encoding="utf-8"))
            time.sleep(0.025)

        # ROCLIC
        clients = []
        for index in range(16):
            path = root / f"client-{index}.log"
            command = [client_exe, "--port", str(port), "--name", f"Load{index}",
                       "--run-for-ms", "3500"]
            if index < 8:
                command += ["--move", "east"]
            clients.append((spawn(command, path), path))

        sessions = set()
        players = set()
        rtts = []
        for index, (client, path) in enumerate(clients):
            code = client.wait(timeout=8)
            output = path.read_text(encoding="utf-8")
            assert code == 0 and "Disconnected cleanly" in output, output
            session = re.search(r"Handshake complete; session (\d+)", output)
            rtt = re.search(r"RTT ([\d.]+) ms", output)
            assert session and rtt, output
            sessions.add(int(session[1]))
            rtts.append(float(rtt[1]))
            if index < 8:
                entity = re.search(r"\[PLAYER\] Controlling entity (\d+) \(player\)", output)
                assert entity, output
                players.add(int(entity[1]))
                coordinates = [
                    float(x) for x in re.findall(rf"\[WORLD\] Entity {entity[1]} position ([-\d.]+),", output)
                ]
                assert len(coordinates) >= 2 and coordinates[-1] > coordinates[0], output
        assert len(sessions) == 16 and len(players) == 8, (sessions, players)
        assert server.wait(timeout=8) == 0
        lines = server_log.read_text(encoding="utf-8").splitlines()
        connected = [i for i, line in enumerate(lines) if re.search(r"Client \d+ connected", line)]
        disconnected = [i for i, line in enumerate(lines) if "Client requested disconnect" in line]
        assert len(connected) == len(disconnected) == 16 and max(connected) < min(disconnected), lines
        print(f"16 concurrent sessions, 8 moving players, clean disconnects. RTT range {min(rtts)}..{max(rtts)} ms")


if __name__ == "__main__":
    main()
# ROCLIC
