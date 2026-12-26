# ROCLIC
"""Measure paired simulation rates on one local moving world per process."""
import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import platform
import statistics
import subprocess

from scale import aggregate, run


def measure(tool, count, hz, duration):
    workers = run(tool, count, 1024, duration, hz)
    if len(workers) != 1 or workers[0].get("tick_hz") != hz or workers[0].get("snapshot_hz") != 5:
        raise ValueError("Expected a single worker declaring its actual rate settings")
    stage = aggregate(workers)
    row = {k: stage[k] for k in ("clients", "active_lua", "closed", "moves", "min_moves", "error_mm",
                                 "hz", "late_ticks", "cpu_ms", "peak_rss", "up_Bps", "down_Bps",
                                 "up_pps", "down_pps", "fragments_sent", "fragments_received",
                                 "active_mean_mm", "active_max_mm", "settle_ms")}
    seconds = stage["mean_shard_seconds"]
    row.update(seconds=seconds, target_hz=hz, snapshots_hz=5, cpu_cores=stage["cpu_ms"] / (1000 * seconds),
               fragment_loss_pct=stage["loss_pct"], tick_p95_ms=stage["work_ms"]["p95"],
               ticks=stage["work_ms"]["count"], rtt_p95_ms=stage["rtt_ms"]["p95"],
               rtt_samples=stage["rtt_ms"]["count"])
    return row


def summarize(rows, repetitions):
    summary = []
    for count in (64, 128, 256):
        for hz in (30, 60):
            group = [r for r in rows if (r["clients"], r["target_hz"]) == (count, hz)]
            if sorted(r["round"] for r in group) != list(range(1, repetitions + 1)):
                raise ValueError("Incomplete paired measurement")
            medians = {key: statistics.median(r[key] for r in group)
                       for key in ("hz", "tick_p95_ms", "rtt_p95_ms", "cpu_cores", "peak_rss",
                                   "up_Bps", "down_Bps", "up_pps", "down_pps")}
            summary.append(dict(clients=count, target_hz=hz, medians=medians,
                                late_ticks=sum(r["late_ticks"] for r in group),
                                max_fragment_loss_pct=max(r["fragment_loss_pct"] for r in group)))
    return summary


# ROCLIC
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--tool", type=Path, required=True)
    parser.add_argument("--duration", type=int, default=8, choices=range(4, 601), metavar="SECONDS")
    parser.add_argument("--rounds", type=int, default=3, choices=range(2, 11))
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    tool = args.tool.resolve(strict=True)
    root = Path(__file__).resolve().parents[1]
    revision = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=root, text=True).strip()
    report = dict(revision=revision, started=datetime.now(timezone.utc).isoformat(),
                  tool_sha256=hashlib.sha256(tool.read_bytes()).hexdigest(), platform=platform.platform(),
                  cpu=platform.processor(), threads=os.cpu_count(), duration_s=args.duration,
                  rounds=args.rounds, runs=[], complete=False)
    with args.out.open("x", encoding="utf8", newline="\n") as out:
        try:
            for index in range(args.rounds):
                for count in (64, 128, 256):
                    for hz in ((30, 60) if index % 2 == 0 else (60, 30)):
                        print(index + 1, count, hz, flush=True)
                        row = measure(tool, count, hz, args.duration)
                        report["runs"].append(dict(row, round=index + 1))
            if hashlib.sha256(tool.read_bytes()).hexdigest() != report["tool_sha256"]:
                raise ValueError("Worker changed during measurement")
            report["summary"] = summarize(report["runs"], args.rounds)
            report["complete"] = True
        finally:
            report["finished"] = datetime.now(timezone.utc).isoformat()
            json.dump(report, out, indent=2, allow_nan=False)
            out.write("\n")


if __name__ == "__main__":
    main()
# ROCLIC
