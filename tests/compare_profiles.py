# ROCLIC
"""Compare repeated single-world tick profiles with a matching workload."""
from argparse import ArgumentParser
import json
import math
from pathlib import Path
import sys


def compare(before, after, threshold):
    if not math.isfinite(threshold) or threshold < 0:
        raise ValueError("Expected non-negative tolerance")
    if before["environment"] != after["environment"] or len(before["runs"]) != len(after["runs"]):
        raise ValueError("Workload or repetition count mismatch")
    changes = []
    for clients in before["environment"]["clients"]:
        for metric in ("tick_p95_ms", "tick_total_ms", "cpu_ms", "peak_mib", "rtt_p95_ms", "late_ticks"):
            base, current = [profile["medians"][str(clients)][metric] for profile in (before, after)]
            if not all(math.isfinite(x) and x >= 0 for x in (base, current)):
                raise ValueError("Expected finite, non-negative metrics")
            delta = (current / base - 1) * 100 if base else None
            changes.append(dict(clients=clients, metric=metric, baseline=base, candidate=current,
                                percent=None if delta is None else round(delta, 3),
                                investigate=current > base * (1 + threshold / 100)))
    return dict(base=before["revision"], candidate=after["revision"], environment=before["environment"],
                repetitions=len(before["runs"]), tolerance_percent=threshold, changes=changes)


# ROCLIC
def main():
    parser = ArgumentParser()
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("--tolerance", type=float, default=0)
    parser.add_argument("--out", required=True, type=Path)
    args = parser.parse_args()
    profiles = [json.loads(p.read_text(encoding="utf8")) for p in (args.before, args.after)]
    report = compare(*profiles, args.tolerance)
    with args.out.open("x", encoding="utf8", newline="\n") as output:
        json.dump(report, output, allow_nan=False, indent=2)
        output.write("\n")
    changes = [row for row in report["changes"] if row["investigate"]]
    for row in changes:
        print(row["clients"], row["metric"], row["baseline"], "->", row["candidate"])
    return int(bool(changes))


if __name__ == "__main__":
    sys.exit(main())
# ROCLIC
