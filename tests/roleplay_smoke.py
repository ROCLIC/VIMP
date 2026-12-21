# ROCLIC
"""Check the reference resources using only the dedicated server CLI."""
import argparse
import json
import os
from pathlib import Path
import socket
import subprocess
import tempfile
import time

from load_smoke import stop

REFERENCE = Path(__file__).resolve().parents[1] / "examples/roleplay"


def launch(server, root, command, marker, resources=REFERENCE / "resources", entry="rp"):
    config = json.loads((REFERENCE / "server.json").read_text(encoding="utf-8"))
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", 0))
        config["port"] = probe.getsockname()[1]
    config["startResources"] = [entry] if entry else []
    path = root / "config.json"
    path.write_text(json.dumps(config), encoding="utf-8")
    lease, log = root / "control", root / "server.log"
    lease.touch()
    args = [server, "--config", path, "--world", "empty", "--supervisor-lease", lease]
    if resources:
        args += ["--resources", resources, "--resource-db", root / "profiles.sqlite"]
    if command:
        args += ["--command", entry + ":run", "--command-arg", command]
    with log.open("wb") as output:
        process = subprocess.Popen(args, stdout=output, stderr=subprocess.STDOUT, cwd=root)
    # ROCLIC
    try:
        deadline = time.monotonic() + 6
        while True:
            text = log.read_text(encoding="utf-8", errors="replace")
            assert process.poll() is None and time.monotonic() < deadline, (command, text)
            if any(line.endswith(marker) for line in text.splitlines()):
                break
            time.sleep(0.02)
        lease.unlink()
        assert process.wait(timeout=4) == 0, text
        return log.read_text(encoding="utf-8", errors="replace")
    finally:
        stop(process)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", type=Path, required=True)
    args = parser.parse_args()
    server = args.bin_dir.resolve() / ("vimp-server.exe" if os.name == "nt" else "vimp-server")
    with tempfile.TemporaryDirectory(prefix="vimp-roleplay-") as folder:
        root = Path(folder)
        cases = [
            ("identity 1 register Luz", "stored Luz"),
            ("identity 1 register Other", "denied"),
            ("identity 1 get", "read Luz"),
        ]
        for command, expected in cases:
            launch(server, root, command, "[RESOURCE:rp] rp " + expected)
        print(f"VIMP roleplay passed {len(cases)} commands across dedicated restarts")


if __name__ == "__main__":
    main()
# ROCLIC
