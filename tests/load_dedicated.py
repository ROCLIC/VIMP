# ROCLIC
import argparse
import json
import re
import socket
import sqlite3
from contextlib import closing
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


def read_tick_profile(output, rate, publish_status, idle_rate=0, *, require_lifetime=False, require_peak=False):
    prefix = "VIMP_TICK_PROFILE "
    reports = [line[len(prefix):] for line in output.splitlines() if line.startswith(prefix)]
    if len(reports) != 1:
        raise RuntimeError("Expected exactly one dedicated tick profile")
    profile = json.loads(reports[0])
    if profile["tick_rate_hz"] != rate or profile["period_ns"] != 1_000_000_000 // rate:
        raise RuntimeError("Tick profile disagrees with the configured rate")
    if not 0 < profile["sample_ticks"] <= profile["total_ticks"]:
        raise RuntimeError("Tick profile has an invalid sample count")
    for key in ("deadline_misses", "work_overruns", "status_writes"):
        if not 0 <= profile[key] <= profile["sample_ticks"]:
            raise RuntimeError(f"Tick profile has an invalid {key} count")
    if require_lifetime or require_peak or "lifetime" in profile:
        summary = profile.get("lifetime", {})
        if summary.get("observed_ticks") != profile["total_ticks"]:
            raise RuntimeError("Tick profile did not observe the entire run")
        tail = profile["total_ticks"] - profile["sample_ticks"]
        for key in ("deadline_misses", "work_overruns"):
            if not 0 <= summary[key] - profile[key] <= tail:
                raise RuntimeError(f"Tick profile has inconsistent lifetime {key}")
        for key in ("work_ns", "finish_delay_ns"):
            maximum = summary["max_" + key]
            window = profile[key]["max"]
            if maximum < window or (not tail and maximum != window):
                raise RuntimeError(f"Tick profile has inconsistent lifetime maximum for {key}")
        if "finish_peak" in summary:
            worst = summary["finish_peak"]
            fields = ("tick", "rate_hz", "start_delay_ns", "work_ns", "finish_delay_ns")
            if not isinstance(worst, dict) or any(type(worst.get(k)) is not int or worst[k] < 0
                                                  for k in fields):
                raise RuntimeError("Invalid finish peak fields")
            hz = worst["rate_hz"]
            if not hz or hz not in (rate, idle_rate):
                raise RuntimeError("Invalid finish peak frequency")
            delay = worst["finish_delay_ns"]
            expected = max(0, worst["start_delay_ns"] + worst["work_ns"] - 1_000_000_000 // hz)
            if (not 1 <= worst["tick"] <= profile["total_ticks"]
                    or worst["work_ns"] > summary["max_work_ns"]
                    or delay != summary["max_finish_delay_ns"] or delay != expected
                    or (worst["tick"] <= profile["sample_ticks"]) != (delay == profile["finish_delay_ns"]["max"])):
                raise RuntimeError("Inconsistent finish peak timing")
    if bool(profile["status_writes"]) != publish_status:
        raise RuntimeError("Tick profile disagrees with the status publication mode")
    phases = ("simulation_ns", "lua_ns", "receive_ns", "sessions_ns", "replication_ns")
    peak = profile.get("lifetime", {}).get("peak")
    if require_peak or peak is not None:
        if not isinstance(peak, dict) or any(type(peak.get(key)) is not int
                                             for key in ("tick", "work_ns", *phases)):
            raise RuntimeError("Missing or invalid lifetime peak tick or duration")
        if not 1 <= peak["tick"] <= profile["total_ticks"]:
            raise RuntimeError("Missing or invalid lifetime peak tick")
        if peak["work_ns"] != summary["max_work_ns"]:
            raise RuntimeError("Lifetime peak disagrees with maximum work")
        extra = ("admission_ns", "maintenance_ns", "reporting_ns", "status_ns")
        if any(key in peak for key in extra):
            if any(type(peak.get(key)) is not int for key in extra):
                raise RuntimeError("Incomplete lifetime peak phase costs")
        else:
            extra = ()  # Earlier servers only emitted the initial five phases.
        core = ("stop_check_ns", "idle_check_ns", "expiry_ns")
        if any(key in peak for key in core):
            if not extra or any(type(peak.get(key)) is not int for key in core):
                raise RuntimeError("Incomplete core peak phase costs")
        else:
            core = ()
        costs = [peak[key] for key in (*phases, *extra, *core)]
        if min(costs) < 0 or sum(costs) > peak["work_ns"]:
            raise RuntimeError("Invalid lifetime peak phase costs")
        # TickTotals retains the first maximum, including when later ticks tie.
        in_window = peak["tick"] <= profile["sample_ticks"]
        if in_window != (peak["work_ns"] == profile["work_ns"]["max"]):
            raise RuntimeError("Lifetime peak contradicts the initial window")
    for key in ("work_ns", "start_delay_ns", "finish_delay_ns", "status_write_ns", *phases):
        p50, p95, p99, maximum = (profile[key][rank] for rank in ("p50", "p95", "p99", "max"))
        if not 0 <= p50 <= p95 <= p99 <= maximum:
            raise RuntimeError(f"Tick profile has unordered {key} percentiles")
        if key in phases and maximum > profile["work_ns"]["max"]:
            raise RuntimeError(f"Tick profile has a {key} phase longer than the complete tick")
    if profile["work_ns"]["max"] <= 0:
        raise RuntimeError("Tick profile did not measure any work")
    if idle_rate:
        if profile["idle_tick_rate_hz"] != idle_rate:
            raise RuntimeError("Tick profile disagrees with the configured idle rate")
        if profile["first_rate_hz"] != idle_rate or profile["last_rate_hz"] != idle_rate:
            raise RuntimeError("Dedicated did not start and return to the idle rate")
        if not 1 < profile["idle_ticks"] < profile["sample_ticks"] - 1 or profile["rate_changes"] < 2:
            raise RuntimeError("Dedicated did not sample both rates and switch between them")
        if min(profile["mean_idle_interval_ns"], profile["mean_active_interval_ns"]) <= 0:
            raise RuntimeError("Dedicated did not measure live intervals for both rates")
    return profile


def run_benchmark(args, folder, server_log, bots_stdout, bots_stderr):
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", 0))
        port = probe.getsockname()[1]

    config = json.loads(args.config.read_text(encoding="utf-8"))
    if not isinstance(config, dict):
        raise ValueError("The server configuration must be a JSON object")
    if args.resources is None:
        config.pop("startResources", None)
        config.pop("resourceSettings", None)
        config.pop("resourceProfileIntervalMs", None)
    config.update(host="127.0.0.1", port=port, maxPlayers=args.bots, logLevel="info")
    if args.idle_tick_rate is not None:
        config["idleTickRate"] = args.idle_tick_rate
    idle_rate = config.get("idleTickRate", 0)
    config_path = folder / "server.json"
    config_path.write_text(json.dumps(config), encoding="utf-8")

    lease = folder / "supervisor.lease"
    # Allow time for the bots to connect, hold, and drain the entire batch.
    bots_timeout = args.hold_ms / 1000 + 35
    server_command = [
        args.server, "--config", config_path, "--world", args.world,
        "--supervisor-lease", lease, "--run-for-ms", str(int((bots_timeout + 15) * 1000)),
    ]
    status = folder / "status.json"
    if args.tick_profile:
        server_command.extend(["--tick-profile", "1"])
    if args.publish_status:
        server_command.extend(["--status-file", status])
    if args.resources is not None:
        server_command.extend(["--resources", args.resources.resolve()])
    if args.storage_load:
        resources = folder / "writers"
        database = folder / "load.sqlite"
        for index in range(4):
            name = f"writer{index}"
            directory = resources / name
            directory.mkdir(parents=True)
            (directory / "resource.json").write_text(json.dumps({
                "name": name, "script": "main.lua", "serverPermissions": ["storage"]
            }), encoding="utf-8")
            (directory / "main.lua").write_text("""
local sequence = 0
local pending
function on_tick()
    if not pending then
        pending = storage.put("sequence", sequence + 1)
    end
end
function on_storage_result(id, status)
    if id == pending and status == "stored" then
        sequence = sequence + 1
        pending = nil
    else
        console.info("write failed")
    end
end
""", encoding="utf-8")
        server_command.extend(["--resources", resources, "--resource-db", database])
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

        if idle_rate and args.tick_profile:
            time.sleep(0.5)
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
        if idle_rate and args.tick_profile:
            lease.touch()
            time.sleep(1)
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

    server_output = read_output(server_log)
    accepted = len(re.findall(r"\[PLAYER\] Client \d+ disconnected: Client requested disconnect$",
                              server_output, re.MULTILINE))
    if accepted != args.bots:
        raise RuntimeError(f"Dedicated server accepted {accepted} disconnects, expected {args.bots}")
    result["server_accepted_disconnects"] = accepted
    if args.publish_status:
        final_status = json.loads(read_output(status))
        if final_status["online"] is not False or final_status["players"] != 0:
            raise RuntimeError("Dedicated did not publish its offline state")
    if args.tick_profile:
        result["server_tick_profile"] = read_tick_profile(
            server_output, config.get("tickRate", 30), args.publish_status, idle_rate,
            require_lifetime=args.require_lifetime, require_peak=args.require_peak)
        if args.world == "demo" and result["server_tick_profile"]["simulation_ns"]["max"] <= 0:
            raise RuntimeError("Tick profile did not measure the demo simulation")
        result["server_published_status"] = args.publish_status
    if args.storage_load:
        with closing(sqlite3.connect(database)) as db:
            counts = dict(db.execute("SELECT resource,value FROM resource_values WHERE key='sequence'"))
            integrity = db.execute("PRAGMA integrity_check").fetchall()
        if (integrity != [("ok",)] or "write failed" in server_output or
                any(counts.get(f"writer{i}", 0) < 10 for i in range(4))):
            raise RuntimeError(f"Incomplete storage run {counts} {integrity}")
        result["storage_commits"] = counts
        profile = result["server_tick_profile"]
        if profile["work_ns"]["p99"] >= profile["period_ns"]:
            raise RuntimeError(f"Storage p99 exceeded tick budget {profile}")
    return result


def main():
    parser = argparse.ArgumentParser(description="Run a VIMP load test against a private loopback server.")
    parser.add_argument("--server", required=True, type=Path, help="Path to vimp-server")
    parser.add_argument("--bots-tool", required=True, type=Path, help="Path to vimp-load-bots")
    parser.add_argument("--config", required=True, type=Path, help="Path to the base server JSON")
    parser.add_argument("--bots", type=int, default=16, help="4..1024 headless sessions (default: 16)")
    parser.add_argument("--hold-ms", type=int, default=3000, help="2000..30000 ms (default: 3000)")
    parser.add_argument("--disconnect", choices=("burst", "paced"), default="burst")
    parser.add_argument("--tick-profile", action="store_true", help="Measure the complete dedicated tick")
    parser.add_argument("--require-peak", action="store_true", help="Require lifetime peak phase costs")
    parser.add_argument("--require-lifetime", action="store_true", help="Require counters for all ticks")
    parser.add_argument("--idle-tick-rate", type=int, help="Override idleTickRate for the dedicated server")
    parser.add_argument("--publish-status", action="store_true", help="Publish status during the benchmark")
    parser.add_argument("--resources", type=Path, help="Load server Lua resources during the benchmark")
    parser.add_argument("--world", choices=("empty", "demo"), default="empty")
    parser.add_argument("--storage-load", action="store_true", help="Profile four SQLite writers")
    args = parser.parse_args()
    if args.require_lifetime or args.require_peak:
        args.tick_profile = True
    if args.storage_load:
        if args.resources:
            parser.error("--storage-load provides its own resources")
        args.tick_profile = True
    if not 4 <= args.bots <= 1024:
        parser.error("--bots must be in 4..1024")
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
