# ROCLIC
"""Verify the declared release and exercise both directions of a VIMP pairing."""
import argparse
import hashlib
import itertools
import json
from pathlib import Path
import re
import socket
import subprocess
import sys
import tempfile
import time


def binary(folder, name, version):
    exe = folder / ("vimp-" + name + (".exe" if sys.platform == "win32" else ""))
    declared = subprocess.check_output([exe, "--version"], text=True, timeout=8).strip()
    if not re.fullmatch(r"(?:0|[1-9]\d*)(?:\.(?:0|[1-9]\d*)){2}", version):
        raise ValueError("Expected a semantic core version")
    if declared != f"VIMP {version} Alpha":
        raise ValueError(f"Version mismatch for {name}: {declared}, expected {version}")
    return exe


def pair(server, client):
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
            probe.bind(("127.0.0.1", 0))
            port = probe.getsockname()[1]
        config = root / "server.json"
        config.write_text(json.dumps(dict(host="127.0.0.1", port=port, maxPlayers=1)))
        log = root / "log.txt"
        with log.open("wb") as out, subprocess.Popen(
                [server, "--config", config, "--run-for-ms", "3000"],
                stdout=out, stderr=out, cwd=root) as process:
            try:
                deadline = time.monotonic() + 5
                while "Waiting for connections" not in log.read_text(encoding="utf8"):
                    if process.poll() is not None or time.monotonic() >= deadline:
                        raise RuntimeError(log.read_text(encoding="utf8"))
                    time.sleep(.02)
                result = subprocess.run([client, "--port", str(port), "--name", "Compatibility",
                                         "--move", "east", "--run-for-ms", "1400"],
                                        timeout=8, capture_output=True, text=True, cwd=root)
                snapshots = re.findall(r"\[WORLD\] Snapshot (\d+)", result.stdout)
                if (result.returncode or len(set(snapshots)) < 2
                        or "Disconnected cleanly" not in result.stdout or process.wait(timeout=6)):
                    raise RuntimeError(result.stdout + result.stderr + log.read_text(encoding="utf8"))
                offers = re.findall(r"\[NET\] Negotiated extensions=(\d+) compression=(true|false)",
                                    result.stdout + log.read_text(encoding="utf8"))
                if len(set(offers)) > 1:
                    raise ValueError("Endpoints disagree on extensions")
                return dict(snapshots=len(snapshots), observations=len(offers),
                            extension_mask=int(offers[0][0]) if offers else None,
                            compression=offers[0][1] == "true" if offers else None)
            finally:
                if process.poll() is None:
                    process.terminate()


# ROCLIC
def matrix(current, reference, require_extensions=False):
    root = Path(__file__).resolve().parents[1]
    version = (root / "VERSION.txt").read_text().strip()
    builds = {"candidate": (current, version)}
    if reference:
        info = json.loads((reference / "BUILD-INFO.json").read_text(encoding="utf-8-sig"))
        builds["release"] = (reference / "bin", info["version"])
    report = {"binaries": {}, "sessions": []}
    files = {}
    for label, (folder, declared) in builds.items():
        report["binaries"][label] = {"version": declared}
        for name in ["server", "client"]:
            exe = binary(folder, name, declared)
            files[label, name] = exe
            report["binaries"][label][name] = hashlib.sha256(exe.read_bytes()).hexdigest()
    if reference:
        report["binaries"]["release"]["code_commit"] = info["code_commit"]
        for role in ["server", "client"]:
            if report["binaries"]["release"][role] == report["binaries"]["candidate"][role]:
                raise ValueError("Expected different build artifacts")
    try:
        binary(current, "client", "999999.0.0")
    except ValueError as error:
        if "Version mismatch" not in str(error):
            raise
    else:
        raise RuntimeError("Accepted undeclared client version")
    for host, guest in itertools.product(builds, repeat=2):
        evidence = pair(files[host, "server"], files[guest, "client"])
        observers = (host == "candidate") + (guest == "candidate")
        if observers and (require_extensions or observers == 2):
            if (evidence["observations"] < observers or not evidence["compression"]
                    or not evidence["extension_mask"]):
                raise ValueError("Missing negotiated extensions or compression")
        report["sessions"].append(dict(server=host, client=guest, **evidence))
    return report


if __name__ == "__main__":
    args = argparse.ArgumentParser()
    args.add_argument("bin", type=Path)
    args.add_argument("--reference", type=Path)
    args.add_argument("--out", type=Path)
    args.add_argument("--require-extensions", action="store_true")
    options = args.parse_args()
    data = matrix(options.bin.resolve(), options.reference.resolve() if options.reference else None,
                  options.require_extensions)
    print(json.dumps(data["sessions"]))
    if options.out:
        with options.out.open("x", encoding="utf8", newline="\n") as stream:
            json.dump(data, stream, indent=2)
            stream.write("\n")
# ROCLIC
