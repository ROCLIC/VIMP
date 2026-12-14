# ROCLIC
"""Exercise the actual server and two clients in independent OS processes."""
import argparse
from contextlib import ExitStack
import json
import pathlib
import re
import socket
import sqlite3
import subprocess
import tempfile
import time

from load_smoke import stop

# ROCLIC

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", type=pathlib.Path, required=True)
    parser.add_argument("--config", type=pathlib.Path, required=True)
    parser.add_argument("--script", type=pathlib.Path)
    parser.add_argument("--resources", type=pathlib.Path)
    parser.add_argument("--interactive", action="store_true")
    args = parser.parse_args()
    expected_version = pathlib.Path(__file__).resolve().parents[1].joinpath("VERSION.txt").read_text(encoding="ascii").strip()
    extension = ".exe" if __import__("os").name == "nt" else ""
    server_exe = str(args.bin_dir.resolve() / ("vimp-server" + extension))
    client_exe = str(args.bin_dir.resolve() / ("vimp-client" + extension))
    processes = []
    outputs = {}
    try:
        with tempfile.TemporaryDirectory(prefix="vimp-smoke-") as temporary, ExitStack() as cleanup:
            folder = pathlib.Path(temporary)
            config = json.loads(args.config.read_text(encoding="utf-8"))
            with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
                probe.bind(("127.0.0.1", 0))
                port = probe.getsockname()[1]
            config.update(port=port, logLevel="info")
            config_path = folder / "server.json"
            config_path.write_text(json.dumps(config), encoding="utf-8")
            checkpoint = folder / "world.sqlite"
            with sqlite3.connect(checkpoint) as db:
                db.execute("CREATE TABLE vimp_world_v1("
                           "key INTEGER PRIMARY KEY,kind INTEGER NOT NULL,state INTEGER NOT NULL,"
                           "x REAL NOT NULL,y REAL NOT NULL,z REAL NOT NULL) STRICT")
                db.execute("INSERT INTO vimp_world_v1 VALUES(70,9,10,2,1,0)")
            db.close()
            restore = [server_exe, "--config", str(config_path), "--world", "empty",
                       "--run-for-ms", "150", "--restore-world", str(checkpoint)]
            for _ in range(2):
                run = subprocess.run(restore, capture_output=True, text=True, timeout=5)
                assert run.returncode == 0 and "Restored 1 persistent entities" in run.stdout, run
            invalid = subprocess.run([*restore[:-1], str(config_path)], capture_output=True,
                                     text=True, timeout=5)
            assert invalid.returncode != 0 and "requires a separate file" in invalid.stderr, invalid
            server_log = folder / "server.log"
            with server_log.open("w", encoding="utf-8") as log:
                server_duration = "8000" if args.interactive else "7000"
                command = [server_exe, "--config", str(config_path), "--run-for-ms", server_duration]
                if args.script:
                    command += ["--script", str(args.script.resolve())]
                if args.resources:
                    command += ["--resources", str(args.resources.resolve())]
                server = subprocess.Popen(command,
                                          stdout=log, stderr=subprocess.STDOUT)
                processes.append(server)
                cleanup.callback(stop, server)
                deadline = time.monotonic() + 3
                while "Waiting for connections" not in server_log.read_text(encoding="utf-8"):
                    if server.poll() is not None or time.monotonic() >= deadline:
                        raise AssertionError("Server did not become ready: " + server_log.read_text(encoding="utf-8"))
                    time.sleep(0.02)
                for name in ("One", "Two"):
                    duration = "6500" if args.interactive else "5500"
                    command = [client_exe, "--host", "127.0.0.1", "--port", str(port),
                               "--name", name, "--run-for-ms", duration, "--network-stats-ms", "1000"]
                    manual_driver = args.interactive and name == "Two"
                    if name == "Two":
                        command += ["--interactive", "drive"] if manual_driver else ["--drive", "east"]
                    client = subprocess.Popen(command,
                                              stdin=subprocess.PIPE if manual_driver else None,
                                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding="utf-8")
                    processes.append(client)
                    cleanup.callback(stop, client)
                if args.interactive:
                    with processes[2].stdin as driver:
                        for key, seconds in (("d", 1.55), ("w", 1.45), ("x", 2.50), ("q", 0)):
                            driver.write(key)
                            driver.flush()
                            if seconds:
                                time.sleep(seconds)
                    processes[2].stdin = None
                for index, client in enumerate(processes[1:], start=1):
                    output, _ = client.communicate(timeout=8)
                    outputs[f"client{index}"] = output
                    assert client.returncode == 0, output
                    assert "Handshake complete; session" in output, output
                    assert "RTT " in output, output
                    assert "Disconnected cleanly" in output, output
                    stats = re.findall(r"\[NET-STATS\] session=(\d+) pongs=(\d+) snapshot=(\d+)", output)
                    assert len(stats) >= 3, output
                    session = re.search(r"Handshake complete; session (\d+)", output).group(1)
                    assert {reported for reported, _, _ in stats} == {session}, output
                    assert int(stats[-1][1]) > int(stats[0][1]), output
                    assert int(stats[-1][2]) > int(stats[0][2]), output
                    snapshots = re.findall(r"\[WORLD\] Snapshot (\d+) \((\d+) entities\)", output)
                    positions = set(re.findall(r"\[WORLD\] Entity 1 position (.*)", output))
                    assert len({sequence for sequence, _ in snapshots}) >= 3 and len(positions) >= 2, output
                    counts = [int(count) for _, count in snapshots]
                    baseline = (3 if args.script or args.resources else 2) + int(args.interactive)
                    assert baseline + 1 in counts and baseline in counts[counts.index(baseline + 1) + 1:], output
                    if args.script or args.resources:
                        height = "2" if args.resources else "1"
                        script_positions = set(re.findall(rf"\[WORLD\] Entity 3 position (.*{height}\.000 \(object\))", output))
                        assert len(script_positions) >= 2, output
                assert server.wait(timeout=8) == 0
            outputs["server"] = server_log.read_text(encoding="utf-8")
            sessions = [re.search(r"Handshake complete; session (\d+)", outputs[f"client{i}"]).group(1) for i in (1, 2)]
            assert len(set(sessions)) == 2, sessions
            entity = re.search(r"\[PLAYER\] Controlling entity (\d+) \(vehicle\)", outputs["client2"]).group(1)
            for index in (1, 2):
                output = outputs[f"client{index}"]
                positions = re.findall(rf"\[WORLD\] Entity {entity} position ([-\d.]+), ([-\d.]+), [^\n]*\(vehicle\)", output)
                assert len(positions) >= 2 and float(positions[-1][0]) > float(positions[0][0]), output
                if args.interactive:
                    assert float(positions[-1][1]) > float(positions[0][1]), output
                    assert positions[-1] == positions[-2], output
            lines = outputs["server"].splitlines()
            connected = [i for i, line in enumerate(lines) if re.search(r"Client \d+ connected", line)]
            disconnected = [i for i, line in enumerate(lines) if "Client requested disconnect" in line]
            assert len(connected) == 2 and len(disconnected) == 2, outputs["server"]
            assert max(connected) < min(disconnected), "Clients did not overlap"
            assert "Stopped cleanly" in outputs["server"]
            assert "Engine stopped" in outputs["server"]
            if args.script:
                assert "[SCRIPT] Loaded" in outputs["server"]
            if args.resources:
                assert "[RESOURCE] Loaded orbit" in outputs["server"]
            for executable in (server_exe, client_exe):
                result = subprocess.run([executable, "--version"], capture_output=True, text=True, timeout=3)
                assert result.returncode == 0 and f"VIMP {expected_version} Alpha" in result.stdout
            result = subprocess.run([client_exe, "--port", "65536"], capture_output=True, text=True, timeout=3)
            assert result.returncode != 0
            report = {"passed": True, "interactive": args.interactive, "port": port, "sessions": sessions, "logs": outputs}
            (args.bin_dir.parent / "cli-smoke.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
            print(f"PASS: independent server + two simultaneous clients; sessions={sessions}; movement and entity lifecycle; ping/pong; disconnect; shutdown")
    except Exception:
        for name, output in outputs.items():
            print(f"{name}:\n{output}")
        raise


if __name__ == "__main__":
    main()
# ROCLIC
