# ROCLIC
"""Run the harbor profile through the dedicated server and a real observer."""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import socket
import subprocess
import tempfile
import time


def active_samples(server_output):
    return re.findall(
        r"\[LUA-PROFILE\] name=(\S+) active=true ticks=(\d+) tick_wall_ns=(\d+) "
        r"max_tick_wall_ns=(\d+) lua_heap_bytes=(\d+) lua_peak_heap_bytes=(\d+)", server_output,
    )


def slow_reader(server, folder, port):
    # Limit the pipe so four bursts fill it even on Linux.
    root = folder / "resources"
    names = [f"probe-{i}" for i in range(8)]
    for name in names:
        path = root / name
        path.mkdir(parents=True)
        (path / "resource.json").write_text(json.dumps(dict(name=name, script="main.lua")))
        (path / "main.lua").write_text("function on_tick() end")
    config = folder / "slow.json"
    config.write_text(json.dumps(dict(port=port, resourceProfileIntervalMs=1000, logLevel="info")))
    flags = {}
    if os.name != "nt":
        import sys
        if sys.platform == "linux":
            flags["pipesize"] = 4096
    with subprocess.Popen([server, "--config", config, "--world", "empty", "--resources", root,
                           "--run-for-ms", "6200", "--tick-profile", "1"], stdout=subprocess.PIPE,
                          bufsize=0, **flags) as process:
        try:
            for line in process.stdout:
                if b"[LUA-PROFILE]" in line:
                    break
            else:
                raise AssertionError("No profile burst")
            time.sleep(4.275)
            output = (line + process.communicate(timeout=8)[0]).decode()
        finally:
            if process.poll() is None:
                process.kill()
    assert process.returncode == 0
    profile = json.loads(next(row.split(" ", 1)[1] for row in output.splitlines()
                              if row.startswith("VIMP_TICK_PROFILE ")))
    peak = profile["lifetime"]["max_work_ns"]
    samples = active_samples(output)
    print("peak_ns", peak, "ticks", profile["total_ticks"], "records", len(samples))
    assert peak < 500_000_000, profile["lifetime"]
    assert {item[0] for item in samples} == set(names)
    assert profile["total_ticks"] >= 165, profile["lifetime"]
    for name in names:
        ticks = [int(item[1]) for item in samples if item[0] == name]
        assert len(ticks) >= 5 and ticks == sorted(set(ticks)), (name, ticks)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", type=Path, required=True)
    parser.add_argument("--scenario", type=Path, required=True)
    parser.add_argument("--inject-failure", action="store_true")
    parser.add_argument("--slow-reader", action="store_true")
    args = parser.parse_args()
    extension = ".exe" if os.name == "nt" else ""
    server = args.bin_dir / ("vimp-server" + extension)
    client = args.bin_dir / ("vimp-client" + extension)
    with tempfile.TemporaryDirectory(prefix="vimp-profile-") as temporary:
        folder = Path(temporary)
        config = json.loads((args.scenario / "server.json").read_text(encoding="utf-8"))
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
            probe.bind(("127.0.0.1", 0))
            port = probe.getsockname()[1]
        if args.slow_reader:
            return slow_reader(server, folder, port)
        config.update(port=port, logLevel="info", resourceProfileIntervalMs=1000)
        config["resourceSettings"]["harbor-beacon"].update(height=9, amplitude=0.5, speed=1.3)
        if args.inject_failure:
            config["startResources"].append("runaway")
            config["resourceBudgets"] = {"runaway": {"instructionBlocks": 2, "heapKiB": 512}}
        config_file = folder / "server.json"
        config_file.write_text(json.dumps(config), encoding="utf-8")
        resources = Path(shutil.copytree(args.scenario / "resources", folder / "resources"))
        if args.inject_failure:
            bad = resources / "runaway"
            bad.mkdir()
            (bad / "resource.json").write_text(json.dumps(dict(name="runaway", script="main.lua")))
            (bad / "main.lua").write_text("function on_tick() while true do end end")
        ignored = resources / "unselected"
        ignored.mkdir()
        (ignored / "resource.json").write_text("{", encoding="utf-8")
        base = [server, "--config", config_file, "--world", "empty", "--run-for-ms", "4000"]
        missing = subprocess.run(base, capture_output=True, text=True, timeout=4)
        assert missing.returncode == 1 and "startResources requires --resources" in missing.stderr

        # ROCLIC
        log = folder / "server.log"
        with log.open("w", encoding="utf-8") as output:
            process = subprocess.Popen([*base, "--resources", resources,
                                       "--command", "harbor-beacon:inspect"], stdout=output,
                                       stderr=subprocess.STDOUT)
            try:
                deadline = time.monotonic() + 4
                while "Waiting for connections" not in log.read_text(encoding="utf-8"):
                    assert process.poll() is None and time.monotonic() < deadline, log.read_text()
                    time.sleep(0.025)
                observer = subprocess.run(
                    [client, "--port", str(port), "--name", "HarborGuest", "--run-for-ms", "2300",
                     "--resources", args.scenario / "resources",
                     "--command", "harbor-beacon:inspect"],
                    capture_output=True, text=True, timeout=7,
                )
                assert observer.returncode == 0, observer.stdout + observer.stderr
                assert "Disconnected cleanly" in observer.stdout, observer.stdout
                assert re.search(r"Snapshot \d+ \(4 entities\)", observer.stdout), observer.stdout
                heights = set(re.findall(r"position 0\.000, 0\.000, ([\d.]+) \(object\)", observer.stdout))
                assert len(heights) >= 2, observer.stdout
                assert all(8.5 <= float(height) <= 9.5 for height in heights), observer.stdout
                assert "position -6.000, 0.000, 1.000 (object)" in observer.stdout, observer.stdout
                assert "Beacon inspection requested" in observer.stdout, observer.stdout
                assert "[RESOURCE:harbor-beacon] Beacon status: moving" in observer.stdout, observer.stdout
                assert process.wait(timeout=6) == 0, log.read_text()
            finally:
                if process.poll() is None:
                    process.kill()
                    process.wait(timeout=3)

        server_output = log.read_text(encoding="utf-8")
        loaded = re.findall(r"\[RESOURCE\] Loaded (\S+)", server_output)
        if args.inject_failure:
            assert loaded[-1] == "runaway", loaded
            assert server_output.count("[RESOURCE] Disabled runaway:") == 1, server_output
            assert "execution budget" in server_output, server_output
            assert re.search(r"name=runaway active=false ticks=1 .* lua_heap_bytes=0 ", server_output)
            loaded = loaded[:-1]
        assert loaded == ["harbor-layout", "harbor-beacon"], loaded
        samples = active_samples(server_output)
        assert {name for name, *_ in samples} == set(loaded), server_output
        for name in loaded:
            counts = [int(ticks) for resource, ticks, *_ in samples if resource == name]
            assert len(counts) >= 2 and 0 < counts[0] < counts[-1], samples
        for _, _, elapsed, maximum, current, peak in samples:
            assert 0 < int(maximum) <= int(elapsed) and 0 < int(current) <= int(peak), samples
        assert "[RESOURCE:harbor-beacon] Dock marker height: 0" in server_output, server_output
        activity = re.findall(r"\[RESOURCE:harbor-beacon\] (Harbor[^\n]+)", server_output)
        assert activity == ["Harbor occupied: 1", "Harbor idle"], server_output
        guests = re.findall(r"\[RESOURCE:harbor-beacon\] Guest (arrived|departed): HarborGuest "
                            r"\(session (\d+)\)", server_output)
        assert len(guests) == 2, server_output
        assert guests == [("arrived", guests[0][1]), ("departed", guests[0][1])], server_output
    print("Harbor lifecycle, marker signal and a Lua event round trip verified")


if __name__ == "__main__":
    main()
# ROCLIC
