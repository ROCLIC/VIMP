# ROCLIC
"""Run synchronized VIMP scale stages on loopback. No external targets."""
import argparse
from contextlib import ExitStack
import json
import math
import os
from pathlib import Path
import platform
import statistics
import subprocess
import tempfile
import time


def summary(values):
    ordered = sorted(values)
    return {"count": len(values), "mean": statistics.mean(values),
            "p95": ordered[math.ceil(.95 * len(values)) - 1],
            "p99": ordered[math.ceil(.99 * len(values)) - 1],
            "max": ordered[-1], "sd": statistics.pstdev(values)}


def stop(proc):
    if proc.poll() is None:
        proc.terminate()
        proc.wait(timeout=8)


def run(tool, count, width, duration, tick_hz=30):
    if tick_hz not in (30, 60):
        raise ValueError("Expected 30 or 60 Hz")
    if not 1 <= width <= 1024 or not 1 <= count <= 32 * width or not 4 <= duration <= 600:
        raise ValueError("Stage exceeds laboratory limits")
    shards = math.ceil(count / width)
    sizes = [count // shards + int(i < count % shards) for i in range(shards)]
    with tempfile.TemporaryDirectory() as temp, ExitStack() as stack:
        root = Path(temp)
        gate = root / "start"
        jobs = []
        for i, size in enumerate(sizes):
            log = root / f"shard-{i}.txt"
            stream = stack.enter_context(log.open("wb"))
            args = [tool, "--bots", str(size), "--hold-ms", str(duration * 1000), "--scale-gate", gate]
            if tick_hz != 30:
                args.extend(["--tick-hz", str(tick_hz)])
            proc = subprocess.Popen(args, stdout=stream, stderr=stream, stdin=subprocess.DEVNULL)
            stack.callback(stop, proc)
            jobs.append((proc, log, size))
            time.sleep(.04)
        deadline = time.monotonic() + 75
        while True:
            ready = 0
            for proc, log, size in jobs:
                if proc.poll() is not None or time.monotonic() > deadline:
                    raise RuntimeError(f"Ramp {ready}/{count}: " + log.read_text(errors="replace")[-300:])
                if log.read_text().strip() == f"READY {size}":
                    ready += size
            if ready == count:
                break
            time.sleep(.025)
        gate.touch()
        results = []
        for proc, log, size in jobs:
            if proc.wait(timeout=duration + 45):
                raise RuntimeError(log.read_text(errors="replace")[-300:])
            report = json.loads(log.read_text().splitlines()[-1])
            if report.get("tick_hz", 30) != tick_hz or report.get("snapshot_hz", 5) != 5:
                raise ValueError("Worker rate differs from request")
            if not (report["closed"] == report["clients"] == report["entities"] == size
                    and report["min_moves"] > 0 and report["positions_checked"] >= size
                    and report["error_mm"] == 0 and report["active_lua"] and report["encode_ms"] > 0
                    and report["series"] and report["seconds"] >= duration):
                raise ValueError("Incomplete scale run")
            results.append(report)
    return results


def aggregate(results):
    if not results or len({(r.get("tick_hz", 30), r.get("snapshot_hz", 5)) for r in results}) != 1:
        raise ValueError("Expected compatible worker rates")
    def total(key):
        return sum(row[key] for row in results)
    def pooled(key):
        return summary([item for row in results for item in row[key]])
    count = total("clients")
    overlap = min(r["start_ms"] + 1000*r["seconds"] for r in results) - max(r["start_ms"] for r in results)
    if overlap < .9 * min(row["seconds"] for row in results) * 1000:
        raise ValueError("Inadequate overlap")
    elapsed = statistics.mean(r["seconds"] for r in results)
    values = {"clients": count, "sizes": [row["clients"] for row in results], "overlap_ms": overlap,
              "mean_shard_seconds": elapsed, "rtt_ms": pooled("rtt_ms"), "work_ms": pooled("ticks_ms"),
              "jitter_ms": total("jitter_sum_ms") / total("jitter_count"),
              "hz": statistics.mean(len(r["ticks_ms"]) / r["seconds"] for r in results),
              "cycles_per_bot": total("cycles") / count, "peak_bytes_per_bot": total("peak_rss") / count,
              "min_moves": min(r["min_moves"] for r in results), "error_mm": max(r["error_mm"] for r in results),
              "settle_ms": max(r["settle_ms"] for r in results),
              "loss_pct": 100 * (total("fragments_sent") - total("fragments_received")) / total("fragments_sent")}
    for key in ("cpu_ms", "cycles", "peak_rss", "moves", "encode_ms", "server_ms", "active_lua",
                "positions_checked", "entities", "closed", "late_ticks", "fragments_received", "fragments_sent"):
        values[key] = total(key)
    for key in ("up_Bps", "down_Bps", "up_pps", "down_pps"):
        values[key] = sum(statistics.mean(p[key] for p in r["series"]) for r in results)
    values["series"] = [row["series"] for row in results]
    points = [p for series in values["series"] for p in series]
    values["active_positions"] = sum(p["views"] for p in points)
    values["active_mean_mm"] = sum(p["views"] * p["mean_mm"] for p in points) / values["active_positions"]
    values["active_max_mm"] = max(p["max_mm"] for p in points)
    return values


# ROCLIC
def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", type=Path, required=True)
    parser.add_argument("--stages", type=int, nargs="+", default=[16, 32, 64, 100, 250, 500, 1000, 2000, 5000])
    parser.add_argument("--tick-hz", type=int, choices=(30, 60), default=30)
    parser.add_argument("--duration", type=int, default=8)
    parser.add_argument("--width", type=int, default=1024)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    if not args.stages or args.stages != sorted(set(args.stages)) or args.stages[0] < 1:
        parser.error("Choose positive, strictly increasing stages")
    data = {"system": platform.platform(), "cpu": platform.processor(), "threads": os.cpu_count(),
            "duration_s": args.duration, "width": args.width, "tick_hz": args.tick_hz,
            "snapshot_hz": 5, "stages": []}
    with args.out.open("x", encoding="utf8", newline="\n") as out:
        try:
            for count in args.stages:
                print("VIMP starting", count, flush=True)
                result = aggregate(run(args.tool.resolve(), count, args.width, args.duration, args.tick_hz))
                data["stages"].append(result)
                print(count, result["sizes"], "cycles", result["cycles"], "Hz", round(result["hz"], 2),
                      "RTT p95", round(result["rtt_ms"]["p95"], 2), "ms", flush=True)
        except Exception as error:
            data["failed"] = {"clients": count, "error": str(error)[:400]}
            raise
        finally:
            json.dump(data, out, indent=2, allow_nan=False)
            out.write("\n")


if __name__ == "__main__":
    main()
# ROCLIC
