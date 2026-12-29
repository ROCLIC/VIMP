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


ROOT = Path(__file__).resolve().parents[1]
BASELINE = "e91b158c0b8d02afa7b14f9bc4c880f4646dc701"


def rebuild_reference(folder, preset):
    """Build the pinned source with the candidate's installed dependencies in a separate tree."""
    archive = folder / "baseline.tar"
    subprocess.run(["git", "archive", "--format=tar", "--output", archive, BASELINE],
                   cwd=ROOT, check=True)
    subprocess.run(["tar", "-xf", archive], cwd=folder, check=True)
    version = (folder / "VERSION.txt").read_text().strip()
    if version != "0.1.10":
        raise ValueError("Unexpected historical baseline")
    subprocess.run(["cmake", "--preset", preset, "-DCMAKE_BUILD_TYPE=Release",
                    "-DVCPKG_MANIFEST_INSTALL=OFF",
                    f"-DVCPKG_INSTALLED_DIR={(ROOT / 'vcpkg_installed').as_posix()}"],
                   cwd=folder, check=True)
    subprocess.run(["cmake", "--build", "--preset", preset, "--parallel", "4",
                    "--target", "vimp-server", "vimp-client"], cwd=folder, check=True)
    build = folder / "build" / preset
    (build / "BUILD-INFO.json").write_text(json.dumps(dict(version=version, code_commit=BASELINE)),
                                           encoding="utf8")
    return build


def binary(folder, name, version):
    exe = folder / ("vimp-" + name + (".exe" if sys.platform == "win32" else ""))
    declared = subprocess.check_output([exe, "--version"], text=True, timeout=8).strip()
    if not re.fullmatch(r"(?:0|[1-9]\d*)(?:\.(?:0|[1-9]\d*)){2}", version):
        raise ValueError("Expected a semantic core version")
    if declared != f"VIMP {version} Alpha":
        raise ValueError(f"Version mismatch for {name}: {declared}, expected {version}")
    return exe


def fragment_counts(output, action):
    rows = re.findall(r"\[WORLD\] " + action + r" fragments=(\d+) compressed=(\d+) saved_bytes=(\d+)", output)
    if not rows:
        return None
    if len(rows) != 1:
        raise ValueError("Ambiguous fragment counters")
    total, compressed, saved = map(int, rows[0])
    if compressed > total or saved < compressed or (not compressed and saved):
        raise ValueError("Inconsistent fragment counters")
    return dict(total=total, compressed=compressed, saved_bytes=saved)


def pair(server, client):
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
            probe.bind(("127.0.0.1", 0))
            port = probe.getsockname()[1]
        config = root / "server.json"
        config.write_text(json.dumps(dict(host="127.0.0.1", port=port, maxPlayers=1, logLevel="debug")))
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
                            queued=fragment_counts(log.read_text(encoding="utf8"), "Queued"),
                            received=fragment_counts(result.stdout, "Received"),
                            extension_mask=int(offers[0][0]) if offers else None,
                            compression=offers[0][1] == "true" if offers else None)
            finally:
                if process.poll() is None:
                    process.terminate()


# ROCLIC
def matrix(current, reference, require_extensions=False):
    if require_extensions and not reference:
        raise ValueError("Cross-build extension checks need a reference")
    version = (ROOT / "VERSION.txt").read_text().strip()
    builds = {"candidate": (current, version)}
    if reference:
        info = json.loads((reference / "BUILD-INFO.json").read_text(encoding="utf-8-sig"))
        builds["release"] = (reference / "bin", info["version"])
    scope = "candidate-only"
    if reference:
        scope = "cross-version" if info["version"] != version else "cross-build"
    report = {"scope": scope, "binaries": {}, "sessions": []}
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
        # Only the new endpoint is required to expose counters in a mixed pair.
        legacy = reference and info["version"] == "0.1.10" and observers == 1
        for label, key in ((host, "queued"), (guest, "received")):
            if label != "candidate":
                continue
            counters = evidence[key]
            if not counters or not counters["total"]:
                raise ValueError(f"Missing {key} fragment evidence for {host}/{guest}")
            if legacy and counters["compressed"]:
                raise ValueError("Unexpected compression with 0.1.10")
            if (observers == 2 or require_extensions) and not counters["compressed"]:
                raise ValueError(f"No compressed fragments {key} for {host}/{guest}")
        report["sessions"].append(dict(server=host, client=guest, **evidence))
    return report


if __name__ == "__main__":
    args = argparse.ArgumentParser()
    args.add_argument("bin", type=Path)
    source = args.add_mutually_exclusive_group()
    source.add_argument("--reference", type=Path)
    source.add_argument("--rebuild-reference", choices=["windows-msvc", "windows-mingw", "linux"])
    args.add_argument("--out", type=Path)
    args.add_argument("--require-extensions", action="store_true")
    options = args.parse_args()
    if options.require_extensions and not options.reference and not options.rebuild_reference:
        args.error("--require-extensions requires a reference")
    if options.rebuild_reference:
        with tempfile.TemporaryDirectory(prefix="vimp-ref-") as tmp:
            baseline = rebuild_reference(Path(tmp).resolve(), options.rebuild_reference)
            data = matrix(options.bin.resolve(), baseline, options.require_extensions)
            if data["scope"] != "cross-version":
                raise ValueError("Expected a different release version")
            data["reference_source"] = "rebuilt"
    else:
        data = matrix(options.bin.resolve(), options.reference.resolve() if options.reference else None,
                      options.require_extensions)
        if options.reference:
            data["reference_source"] = "external"
    print(json.dumps(data["sessions"]))
    if options.out:
        with options.out.open("x", encoding="utf8", newline="\n") as stream:
            json.dump(data, stream, indent=2)
            stream.write("\n")
# ROCLIC
