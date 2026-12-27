# ROCLIC
"""Exercise repeated session waves on one dedicated Harbor process, without remote targets."""
import argparse
from contextlib import suppress
import ctypes as c
import json
import os
from pathlib import Path
import re
import socket
import statistics
import subprocess
import sys
import tempfile
import time

from load_dedicated import read_output, read_tick_profile, stop_process


def usage(process):
    if sys.platform == "win32":
        from ctypes import wintypes as w

        class Counters(c.Structure):
            _fields_ = [("size", w.DWORD), ("faults", w.DWORD), ("peak", c.c_size_t),
                        ("resident", c.c_size_t), ("remaining", c.c_size_t * 6),
                        ("private", c.c_size_t)]

        counters = Counters()
        kernel = c.WinDLL("kernel32", use_last_error=True)
        memory = c.WinDLL("psapi", use_last_error=True).GetProcessMemoryInfo
        memory.argtypes = [w.HANDLE, c.POINTER(Counters), w.DWORD]
        handle = w.HANDLE(int(process._handle))
        stamps = [c.c_uint64() for _ in range(4)]
        if not memory(handle, c.byref(counters), c.sizeof(counters)) or not kernel.GetProcessTimes(
                handle, *(c.byref(value) for value in stamps)):
            raise c.WinError(c.get_last_error())
        cycles = c.c_ulonglong()
        query = kernel.QueryProcessCycleTime
        query.argtypes = [w.HANDLE, c.POINTER(c.c_ulonglong)]
        query.restype = w.BOOL
        count = cycles.value if query(handle, c.byref(cycles)) else None
        return counters.resident, (stamps[2].value + stamps[3].value) / 1e7, count

    proc = Path("/proc") / str(process.pid)
    fields = (proc / "stat").read_text().rsplit(")", 1)[1].split()
    return int(fields[21]) * os.sysconf("SC_PAGE_SIZE"), (
        int(fields[11]) + int(fields[12])) / os.sysconf("SC_CLK_TCK"), None


def cpu_delta(start, end, precision):
    _, start_time, start_cycles = start
    _, end_time, end_cycles = end
    if end_time < start_time:
        raise RuntimeError("Process CPU time regressed")
    elapsed = round(end_time - start_time, precision)
    counters = dict(cpu_s=elapsed, cpu_time_advanced=elapsed > 0)
    if start_cycles is not None and end_cycles is not None:
        if end_cycles < start_cycles:
            raise RuntimeError("Process cycle count regressed")
        counters["windows_cycles"] = end_cycles - start_cycles
    return counters


def run(binary, folder, waves, count, seconds):
    suffix = ".exe" if sys.platform == "win32" else ""
    harbor = Path(__file__).resolve().parents[1] / "examples/scenarios/harbor"
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", 0))
        port = probe.getsockname()[1]
    config = json.loads((harbor / "server.json").read_text(encoding="utf8"))
    config.update(host="127.0.0.1", port=port, maxPlayers=count, logLevel="info", tickRate=30,
                  snapshotRateHz=10)
    settings = folder / "server.json"
    settings.write_text(json.dumps(config), encoding="utf8")
    log, lease, status = (folder / name for name in ("server.log", "lease", "status.json"))
    lease.touch()
    command = [binary / ("vimp-server" + suffix), "--config", settings, "--world", "empty",
               "--resources", harbor / "resources", "--supervisor-lease", lease, "--tick-profile", "1",
               "--status-file", status, "--run-for-ms", str(1000 * (30 + waves * (seconds + 45)))]
    with log.open("wb") as stream:
        server = subprocess.Popen(command, cwd=folder, stdin=subprocess.DEVNULL,
                                  stdout=stream, stderr=subprocess.STDOUT)
    started = time.monotonic()
    rows = []

    def sample():
        if server.poll() is not None:
            raise RuntimeError("Dedicated exited early: " + read_output(log)[-500:])
        lease.touch()
        return usage(server)

    # ROCLIC
    try:
        while "Waiting for connections" not in read_output(log):
            sample()
            if time.monotonic() - started > 10:
                raise RuntimeError("Dedicated failed to start")
            time.sleep(.1)
        initial = sample()
        for wave in range(waves):
            output = folder / "sessions.json"
            errors = folder / "sessions.log"
            args = [binary / ("vimp-load-bots" + suffix), "--dedicated-port", str(port),
                    "--bots", str(count), "--hold-ms", str(seconds * 1000),
                    "--disconnect", "paced", "--format", "json"]
            samples = []
            deadline = time.monotonic() + seconds + 35
            with output.open("wb") as out, errors.open("wb") as err:
                bots = subprocess.Popen(args, cwd=folder, stdout=out, stderr=err, stdin=subprocess.DEVNULL)
            try:
                while bots.poll() is None:
                    samples.append(sample()[0])
                    if time.monotonic() > deadline:
                        raise RuntimeError("Session deadline exceeded")
                    time.sleep(.5)
                if bots.returncode:
                    raise RuntimeError(read_output(errors)[-500:])
            finally:
                stop_process(bots)
            session = json.loads(read_output(output))
            if (session["graceful_disconnects"] != count or session["hold_elapsed_ms"] < seconds * 1000
                    or session["client_pongs"] < count):
                raise RuntimeError("Incomplete wave")
            for _ in range(6):
                sample()
                time.sleep(.5)
            drained = sample()
            row = dict(wave=wave + 1, sessions=count, pongs=session["client_pongs"],
                       median_rss_bytes=statistics.median(samples), peak_sampled_bytes=max(samples),
                       drained_rss_bytes=drained[0], **cpu_delta(initial, drained, 3),
                       elapsed_s=round(time.monotonic() - started, 3), rtt_ms=session["rtt_ms"])
            rows.append(row)
            print(json.dumps(row), flush=True)
    finally:
        with suppress(FileNotFoundError):
            lease.unlink()
        result = stop_process(server, 8)
    text = read_output(log)
    closed = len(re.findall(r"\[PLAYER\] Client \d+ disconnected: Client requested disconnect$", text, re.M))
    state = json.loads(read_output(status))
    if result or closed != count * waves or state["players"] != 0 or state["online"] is not False:
        raise RuntimeError("Incomplete dedicated shutdown or session drain")
    return dict(platform=sys.platform, scope="dedicated_harbor_loopback", tick_hz=30, snapshot_hz=10,
                wave_seconds=seconds, baseline_rss_bytes=initial[0], graceful_disconnects=closed,
                after_warmup_delta_bytes=rows[-1]["drained_rss_bytes"] - rows[0]["drained_rss_bytes"],
                waves=rows, initial_tick_window=read_tick_profile(text, 30, True))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin", type=Path, required=True)
    parser.add_argument("--bots", type=int, default=128)
    parser.add_argument("--waves", type=int, default=6)
    parser.add_argument("--seconds", type=int, default=150)
    parser.add_argument("--out", required=True, type=Path)
    args = parser.parse_args()
    if not 4 <= args.bots <= 500 or not 2 <= args.waves <= 60 or not 4 <= args.seconds <= 600:
        parser.error("Expected 4..500 bots, 2..60 waves and 4..600 seconds")
    if args.out.exists():
        parser.error("Use a new output file")
    with tempfile.TemporaryDirectory() as work:
        report = run(args.bin.resolve(), Path(work), args.waves, args.bots, args.seconds)
    with args.out.open("x", encoding="utf8", newline="\n") as stream:
        json.dump(report, stream, indent=2, allow_nan=False)
        stream.write("\n")
# ROCLIC
