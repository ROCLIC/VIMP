# ROCLIC
"""Exercise repeated session waves on one dedicated Harbor process, without remote targets."""
import argparse
from contextlib import suppress
import ctypes as c
import json
import math
import os
from pathlib import Path
import re
import socket
import statistics
import subprocess
import sys
import tempfile
import time

from resource_profile_smoke import active_samples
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


def resource_cost(text):
    samples = active_samples(text)
    report = {}
    if "[RESOURCE] Disabled " in text:
        raise RuntimeError("Resource disabled during load")
    for name in ("harbor-layout", "harbor-beacon"):
        rows = [tuple(map(int, values)) for key, *values in samples if key == name]
        if len(rows) < 2:
            raise ValueError(f"Missing samples for {name}")
        previous = 0
        for ticks, elapsed, maximum, heap, peak in rows:
            if not (ticks > previous and 0 < maximum <= elapsed and 0 < heap <= peak):
                raise ValueError(f"Invalid profile for {name}")
            previous = ticks
        report[name] = dict(samples=len(rows), ticks=ticks, mean_tick_ns=round(elapsed / ticks, 2),
                            max_tick_ns=maximum, heap_bytes=heap, peak_heap_bytes=peak)
    return report


class CoreCheckpoint:
    """Persist one bounded snapshot outside the disposable server workspace."""
    def __init__(self, path):
        self.path = path
        self.offset = 0
        self.lifetime = None
        self.saved = 0
        self.next_read = 0
        self.resources = {}
        if path.exists():
            raise FileExistsError(path)

    def update(self, log, rows, initial, current, elapsed, force=False):
        if elapsed < self.next_read and not force:
            return
        self.next_read = elapsed + 1
        with log.open("rb") as source:
            source.seek(self.offset)
            for line in source:
                if not line.endswith(b"\n"):
                    break
                self.offset += len(line)
                if b"[CORE-CHECKPOINT] " in line:
                    self.lifetime = json.loads(line.split(b"[CORE-CHECKPOINT] ", 1)[1])
                elif b"[LUA-PROFILE]" in line:
                    for name, *values in active_samples(line.decode("utf8", errors="replace")):
                        if name in ("harbor-layout", "harbor-beacon"):
                            self.resources[name] = dict(zip(
                                ("ticks", "tick_wall_ns", "max_tick_ns", "heap_bytes", "peak_heap_bytes"),
                                map(int, values), strict=True))
        if not self.lifetime or (not force and self.saved == self.lifetime["observed_ticks"]):
            return
        data = dict(final_verified=False, completed_waves=len(rows), waves=rows,
                    elapsed_s=round(elapsed, 3), rss_bytes=current[0], lifetime=self.lifetime,
                    resources=self.resources, **cpu_delta(initial, current, 3))
        with tempfile.NamedTemporaryFile(mode="w", dir=self.path.parent, delete=False,
                                         encoding="utf8", prefix=".core-") as stream:
            json.dump(data, stream, allow_nan=False)
            stream.flush()
            os.fsync(stream.fileno())
        for attempt in range(5):
            try:
                os.replace(stream.name, self.path)
                break
            except PermissionError:
                if attempt == 4:
                    raise
                time.sleep(0.05)
        self.saved = self.lifetime["observed_ticks"]


def run(binary, folder, waves, count, seconds, profile_resources=False, checkpoint=None):
    suffix = ".exe" if sys.platform == "win32" else ""
    harbor = Path(__file__).resolve().parents[1] / "examples/scenarios/harbor"
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", 0))
        port = probe.getsockname()[1]
    config = json.loads((harbor / "server.json").read_text(encoding="utf8"))
    config.update(host="127.0.0.1", port=port, maxPlayers=count, logLevel="info", tickRate=30,
                  snapshotRateHz=10)
    if profile_resources:
        config["resourceProfileIntervalMs"] = 1000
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
    initial = None

    def sample():
        if server.poll() is not None:
            raise RuntimeError("Dedicated exited early: " + read_output(log)[-500:])
        lease.touch()
        current = usage(server)
        if checkpoint and initial is not None:
            checkpoint.update(log, rows, initial, current, time.monotonic() - started)
        return current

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
            if checkpoint:
                checkpoint.update(log, rows, initial, drained, row["elapsed_s"], force=True)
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
    report = dict(platform=sys.platform, scope="dedicated_harbor_loopback", tick_hz=30, snapshot_hz=10,
                  wave_seconds=seconds, baseline_rss_bytes=initial[0], graceful_disconnects=closed,
                  after_warmup_delta_bytes=rows[-1]["drained_rss_bytes"] - rows[0]["drained_rss_bytes"],
                  waves=rows, initial_tick_window=read_tick_profile(text, 30, True))
    if profile_resources:
        report["resources"] = resource_cost(text)
    return report


def check_wave_rows(rows, seconds, extended):
    previous_cpu = 0.0
    max_cpu = 0.0
    previous = 0
    for number, row in enumerate(rows, 1):
        rtt = row["rtt_ms"]
        if (row["wave"] != number or row["sessions"] != 128 or row["pongs"] < 128
                or rtt["samples"] != 128 or not 0 <= rtt["p95"] < 100
                or not math.isfinite(row["elapsed_s"]) or row["elapsed_s"] - previous < seconds
                or not 0 < row["drained_rss_bytes"]):
            raise ValueError(f"Harbor wave {number} incomplete or over latency budget")
        if extended:
            cpu = row.get("cpu_s")
            if (type(cpu) not in (float, int) or not math.isfinite(cpu)
                    or not 0 <= cpu - previous_cpu < (row["elapsed_s"] - previous) * 0.01):
                raise ValueError(f"Core CPU budget or counter invalid in wave {number}")
            max_cpu = max(max_cpu, 100 * (cpu - previous_cpu) / (row["elapsed_s"] - previous))
            previous_cpu = cpu
            peak = row.get("peak_sampled_bytes")
            if (type(peak) is not int or not 0 < peak < 64 * 1024**2
                    or row["drained_rss_bytes"] >= 64 * 1024**2):
                raise ValueError(f"Core RSS budget or counter invalid in wave {number}")
        previous = row["elapsed_s"]
    return max_cpu


def core_progress(stream):
    """Validate complete lines only. Never infer process liveness or final acceptance."""
    rows = []
    for line in stream:
        if not line.endswith(b"\n"):
            break
        if len(rows) == 96:
            raise ValueError("More than 96 waves in Core progress")
        rows.append(json.loads(line))
    result = dict(completed_waves=len(rows), expected_waves=96, final_verified=False)
    if rows:
        result.update(max_cpu_percent=check_wave_rows(rows, 450, True),
                      peak_rss_bytes=max(max(r["peak_sampled_bytes"], r["drained_rss_bytes"]) for r in rows),
                      worst_p95_ms=max(r["rtt_ms"]["p95"] for r in rows),
                      elapsed_s=rows[-1]["elapsed_s"])
    return result


def check_harbor_budget(report, *, endurance=False, six_hours=False, twelve_hours=False):
    """Fixed reference workload, not a WAN or production capacity guarantee."""
    if six_hours and twelve_hours:
        raise ValueError("Select one Core duration")
    extended = six_hours or twelve_hours
    if extended and not endurance:
        raise ValueError("Core duration requires endurance checks")
    seconds = 450 if extended else 150
    expected = 96 if twelve_hours else (48 if endurance else 6)
    minimum_ticks = expected * seconds * 30
    rows = report["waves"]
    if (report["scope"] != "dedicated_harbor_loopback" or report["tick_hz"] != 30
            or report["snapshot_hz"] != 10 or report["wave_seconds"] != seconds
            or len(rows) != expected or report["graceful_disconnects"] != expected * 128):
        raise ValueError("Incomplete Harbor reference workload")
    check_wave_rows(rows, seconds, extended)
    previous_cpu = rows[-1].get("cpu_s")
    if extended and previous_cpu <= 0:
        raise ValueError("Core CPU counter never advanced")
    delta = rows[-1]["drained_rss_bytes"] - rows[0]["drained_rss_bytes"]
    if delta != report["after_warmup_delta_bytes"] or not delta < 32 * 1024 * 1024:
        raise ValueError("Harbor memory budget exceeded or inconsistent")
    if endurance:
        profile = report["initial_tick_window"]
        lifetime = profile.get("lifetime", {})
        ticks = lifetime.get("observed_ticks", 0)
        if (ticks != profile["total_ticks"] or ticks < minimum_ticks or profile["tick_rate_hz"] != 30
                or not 0 <= lifetime["deadline_misses"] * 1000 < ticks):
            raise ValueError("Missing full tick coverage or missed deadline budget")
        for name in ("harbor-layout", "harbor-beacon"):
            resource = report.get("resources", {}).get(name, {})
            if (resource.get("samples", 0) < 2 or not minimum_ticks <= resource.get("ticks", 0) <= ticks
                    or not 0 < resource["heap_bytes"] <= resource["peak_heap_bytes"]):
                raise ValueError(f"Missing sustained Lua profile for {name}")


def check_endurance_stalls(report, *, six_hours=False, twelve_hours=False):
    """Reject a single long pause even when the overall miss rate is low."""
    check_harbor_budget(report, endurance=True, six_hours=six_hours, twelve_hours=twelve_hours)
    profile = report["initial_tick_window"]
    read_tick_profile("VIMP_TICK_PROFILE " + json.dumps(profile), 30, True,
                      require_lifetime=True, require_peak=True)
    lifetime = profile["lifetime"]
    if twelve_hours:
        if "finish_peak" not in lifetime:
            raise ValueError("Missing Core finish peak")
        if lifetime["max_finish_delay_ns"] >= 100_000_000:
            raise ValueError("Core finish delay reached 100 ms")
    for key in ("max_work_ns", "max_finish_delay_ns"):
        value = lifetime.get(key)
        if type(value) is not int or not 0 <= value < 500_000_000:
            raise ValueError(f"Harbor stall budget exceeded or invalid {key}={value}")


if __name__ == "__main__":
    if sys.argv[1:2] == ["progress"]:
        reader = argparse.ArgumentParser(description="Read a running twelve-hour Core log without starting a server")
        reader.add_argument("log", type=Path)
        with reader.parse_args(sys.argv[2:]).log.open("rb") as stream:
            print(json.dumps(core_progress(stream), allow_nan=False))
        sys.exit(0)

    parser = argparse.ArgumentParser()
    parser.add_argument("--bin", type=Path, required=True)
    parser.add_argument("--bots", type=int, default=128)
    parser.add_argument("--waves", type=int)
    parser.add_argument("--seconds", type=int)
    parser.add_argument("--out", required=True, type=Path)
    budget = parser.add_mutually_exclusive_group()
    budget.add_argument("--endurance", action="store_true",
                        help="Require 48 waves of 128 clients for 150 s each and profile Lua")
    budget.add_argument("--core-twelve-hours", action="store_true",
                        help="Run 96 waves of 450 s with 128 clients and require finish delay below 100 ms")
    budget.add_argument("--core-six-hours", action="store_true",
                        help="Run 48 waves of 450 s with 128 clients and enforce Core budgets")
    budget.add_argument("--harbor-budget", action="store_true",
                        help="Enforce six 150 s waves of 128 clients, p95 < 100 ms and growth < 32 MiB")
    parser.add_argument("--profile-resources", action="store_true",
                        help="Collect per-resource Lua heap and tick wall time at one-second intervals")
    args = parser.parse_args()
    extended = args.core_six_hours or args.core_twelve_hours
    expected_seconds = 450 if extended else 150
    expected_waves = 96 if args.core_twelve_hours else 48
    if args.seconds is None:
        args.seconds = expected_seconds
    if extended:
        args.endurance = True
    if args.waves is None:
        args.waves = expected_waves if args.endurance else 6
    if args.endurance:
        args.profile_resources = True
        if (args.bots, args.waves, args.seconds) != (128, expected_waves, expected_seconds):
            parser.error(f"Endurance requires 128 bots, {expected_waves} waves and {expected_seconds} seconds")
    if args.harbor_budget and (args.bots, args.waves, args.seconds) != (128, 6, 150):
        parser.error("--harbor-budget requires 128 bots, 6 waves and 150 seconds")
    max_waves = 96 if args.core_twelve_hours else 60
    if not 4 <= args.bots <= 500 or not 2 <= args.waves <= max_waves or not 4 <= args.seconds <= 600:
        parser.error(f"Expected 4..500 bots, 2..{max_waves} waves and 4..600 seconds")
    if args.out.exists():
        parser.error("Use a new output file")
    checkpoint = CoreCheckpoint(args.out.with_suffix(".partial.json")) if args.profile_resources else None
    with tempfile.TemporaryDirectory() as work:
        report = run(args.bin.resolve(), Path(work), args.waves, args.bots, args.seconds, args.profile_resources, checkpoint)
    with args.out.open("x", encoding="utf8", newline="\n") as stream:
        json.dump(report, stream, indent=2, allow_nan=False)
        stream.write("\n")
    if args.endurance:
        check_endurance_stalls(report, six_hours=args.core_six_hours, twelve_hours=args.core_twelve_hours)
    elif args.harbor_budget:
        check_harbor_budget(report)
# ROCLIC
