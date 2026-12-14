# ROCLIC
import argparse
import json
import re
import socket
import subprocess
import sys
import tempfile
import time
from pathlib import Path


def read_output(path):
    return path.read_text(encoding="utf-8", errors="replace") if path.exists() else ""


def stop_process(process, grace_seconds=0):
    try:
        return process.wait(timeout=grace_seconds)
    except subprocess.TimeoutExpired:
        process.kill()
        return process.wait(timeout=3)


def run_benchmark(args, folder, server_log, bots_stdout, bots_stderr):
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", 0))
        port = probe.getsockname()[1]

    config = json.loads(args.config.read_text(encoding="utf-8"))
    if not isinstance(config, dict):
        raise ValueError("The server configuration must be a JSON object")
    config.pop("startResources", None)
    config.pop("resourceSettings", None)
    config.pop("resourceProfileIntervalMs", None)
    config.update(host="127.0.0.1", port=port, maxPlayers=args.bots, logLevel="info")
    config_path = folder / "server.json"
    config_path.write_text(json.dumps(config), encoding="utf-8")

    lease = folder / "supervisor.lease"
    # Allow time for the bots to connect, hold, and drain the entire batch.
    bots_timeout = args.hold_ms / 1000 + 35
    server_command = [
        args.server, "--config", config_path, "--world", "empty",
        "--supervisor-lease", lease, "--run-for-ms", str(int((bots_timeout + 15) * 1000)),
    ]
    bots_command = [
        args.bots_tool, "--dedicated-port", str(port), "--bots", str(args.bots),
        "--hold-ms", str(args.hold_ms), "--disconnect", args.disconnect, "--format", "json",
    ]
    lease.touch()
    with server_log.open("wb") as log:
        server = subprocess.Popen(server_command, cwd=folder, stdin=subprocess.DEVNULL,
                                  stdout=log, stderr=subprocess.STDOUT)

    # ROCLIC
    try:
        startup_deadline = time.monotonic() + 8
        while True:
            output = read_output(server_log)
            if server.poll() is not None:
                raise RuntimeError(f"Dedicated server exited during startup ({server.returncode})")
            if f"Listening on 127.0.0.1:{port}" in output and "Waiting for connections" in output:
                break
            if time.monotonic() >= startup_deadline:
                raise RuntimeError(f"Dedicated server did not become ready on UDP 127.0.0.1:{port}")
            time.sleep(0.025)

        lease.touch()
        with bots_stdout.open("wb") as stdout, bots_stderr.open("wb") as stderr:
            bots = subprocess.Popen(bots_command, cwd=folder, stdin=subprocess.DEVNULL,
                                     stdout=stdout, stderr=stderr)
        try:
            deadline = time.monotonic() + bots_timeout
            next_refresh = time.monotonic() + 1
            while bots.poll() is None:
                if server.poll() is not None:
                    raise RuntimeError(f"Dedicated server exited during the run ({server.returncode})")
                now = time.monotonic()
                if now >= deadline:
                    raise RuntimeError(f"Bot benchmark exceeded {bots_timeout:g} seconds")
                if now >= next_refresh:
                    lease.touch()
                    next_refresh = now + 1
                time.sleep(0.025)
            if bots.returncode != 0:
                raise RuntimeError(f"Bot benchmark exited with code {bots.returncode}")
        finally:
            stop_process(bots)
    finally:
        try:
            lease.unlink(missing_ok=True)
        finally:
            server_exit = stop_process(server, grace_seconds=4)

    if server_exit != 0:
        raise RuntimeError(f"Dedicated server exited with code {server_exit} after lease removal")
    result = json.loads(read_output(bots_stdout))
    if not isinstance(result, dict) or result.get("benchmark") != "loopback_dedicated":
        raise RuntimeError("Bot benchmark did not report loopback_dedicated")
    disconnects = result.get("graceful_disconnects")
    if type(disconnects) is not int or disconnects != args.bots:
        raise RuntimeError(f"Bots reported {disconnects!r} graceful disconnects, expected {args.bots}")

    accepted = len(re.findall(r"\[PLAYER\] Client \d+ disconnected: Client requested disconnect$",
                              read_output(server_log), re.MULTILINE))
    if accepted != args.bots:
        raise RuntimeError(f"Dedicated server accepted {accepted} disconnects, expected {args.bots}")
    result["server_accepted_disconnects"] = accepted
    return result


def main():
    parser = argparse.ArgumentParser(description="Run a VIMP load test against a private loopback server.")
    parser.add_argument("--server", required=True, type=Path, help="Path to vimp-server")
    parser.add_argument("--bots-tool", required=True, type=Path, help="Path to vimp-load-bots")
    parser.add_argument("--config", required=True, type=Path, help="Path to the base server JSON")
    parser.add_argument("--bots", type=int, default=16, help="4..1000 headless sessions (default: 16)")
    parser.add_argument("--hold-ms", type=int, default=3000, help="2000..30000 ms (default: 3000)")
    parser.add_argument("--disconnect", choices=("burst", "paced"), default="burst")
    args = parser.parse_args()
    if not 4 <= args.bots <= 1000:
        parser.error("--bots must be in 4..1000")
    if not 2000 <= args.hold_ms <= 30000:
        parser.error("--hold-ms must be in 2000..30000")
    args.server = args.server.resolve()
    args.bots_tool = args.bots_tool.resolve()

    with tempfile.TemporaryDirectory(prefix="vimp-load-dedicated-") as directory:
        folder = Path(directory)
        server_log = folder / "server.log"
        bots_stdout = folder / "bots.json"
        bots_stderr = folder / "bots.log"
        try:
            result = run_benchmark(args, folder, server_log, bots_stdout, bots_stderr)
            output_json = json.dumps(result, allow_nan=False)
        except (OSError, RuntimeError, ValueError, subprocess.TimeoutExpired) as error:
            print(f"Dedicated load test failed: {error}", file=sys.stderr)
            for name, path in (("Bot stdout", bots_stdout), ("Bot stderr", bots_stderr),
                               ("Dedicated server log", server_log)):
                output = "\n".join(read_output(path).splitlines()[-30:])
                if output:
                    print(f"{name} (tail)\n{output}", file=sys.stderr)
            return 1
        print(output_json)
    return 0


if __name__ == "__main__":
    sys.exit(main())
# ROCLIC
