# ROCLIC
"""Combine comparable scale.py runs and keep the periodic process samples."""
import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import statistics


def summarize(stage):
    work = stage["work_ms"]
    tick_ms = work["mean"] * work["count"]
    poll = stage["server_ms"]
    encode = stage["encode_ms"]
    if not (stage["clients"] == stage["closed"] == stage["entities"]
            and stage["active_lua"] == 1 and stage["error_mm"] == 0
            and stage["min_moves"] > 0 and 0 < encode <= poll <= tick_ms):
        raise ValueError("Incomplete single-instance measurement")
    return {
        "tick_total_ms": tick_ms, "lua_roster_ms": tick_ms - poll,
        "poll_without_encode_ms": poll - encode, "encode_ms": encode,
        "tick_p95_ms": work["p95"], "rtt_p95_ms": stage["rtt_ms"]["p95"],
        "hz": stage["hz"], "late_ticks": stage["late_ticks"],
        "cpu_ms": stage["cpu_ms"], "peak_mib": stage["peak_rss"] / 2**20,
        "moves": stage["moves"],
    }


# ROCLIC
def combine(paths, revision):
    runs = []
    for path in paths:
        data = json.loads(path.read_text(encoding="utf-8"))
        stages = data.pop("stages")
        data["clients"] = [s["clients"] for s in stages]
        if "failed" in data or not stages or (runs and data != environment):
            raise ValueError(f"Incompatible profile {path}")
        environment = data
        rows = []
        for stage in stages:
            rows.append({"metrics": summarize(stage), "ticks": stage["work_ms"]["count"],
                         "samples": [{k: point[k] for k in ("ms", "cpu_ms", "rss", "ticks", "moves")}
                                     for point in stage["series"][0]]})
        runs.append({"utc": datetime.fromtimestamp(path.stat().st_mtime, timezone.utc).isoformat(),
                     "stages": rows})
    medians = {}
    for i, size in enumerate(environment["clients"]):
        values = [run["stages"][i]["metrics"] for run in runs]
        medians[str(size)] = {k: round(statistics.median(row[k] for row in values), 4) for k in values[0]}
    return dict(revision=revision, environment=environment, medians=medians, runs=runs)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--revision", required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("profiles", nargs="+", type=Path)
    args = parser.parse_args()
    report = combine(args.profiles, args.revision)
    with args.out.open("x", encoding="utf-8", newline="\n") as output:
        json.dump(report, output, indent=2, allow_nan=False)
        output.write("\n")
    print(json.dumps(report["medians"]))
# ROCLIC
