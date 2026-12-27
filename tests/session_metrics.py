# ROCLIC
"""Summarize real VIMP client logs without exporting names, hosts or session identifiers."""
import argparse
import json
import math
from pathlib import Path
import re
import statistics


SAMPLE = re.compile(
    r"\[NET-STATS\] session=(\d+) pongs=(\d+) snapshot=(\d+) app_rtt_ms=([\d.-]+) "
    r"transport_rtt_ms=(-?\d+) sent_bytes_per_s=(\d+) received_bytes_per_s=(\d+) "
    r"pending_reliable=(\d+) pending_unreliable=(\d+)")


def summarize(path, minimum):
    sessions = []
    samples = []
    pings = []
    disconnected = 0
    with path.open(encoding="utf8", errors="replace") as stream:
        for line in stream:
            connected = re.search(r"Handshake complete; session (\d+)", line)
            if connected:
                sessions.append(connected[1])
            if "Disconnected cleanly" in line:
                disconnected += 1
            if "[NET-STATS]" not in line:
                continue
            match = SAMPLE.search(line)
            if not match or not sessions or match[1] != sessions[-1]:
                raise ValueError("Malformed or mismatched client statistics")
            if match[4] != "-":
                ping = float(match[4])
                if not math.isfinite(ping) or ping < 0:
                    raise ValueError("Invalid RTT observation")
                pings.append(ping)
            samples.append(tuple(int(match[i]) for i in (2, 3, 6, 7, 8, 9)))
    if len(sessions) != 1 or disconnected != 1 or len(samples) < minimum or not pings:
        raise ValueError("Expected one complete session with enough network observations")
    if samples[-1][0] <= samples[0][0] or samples[-1][1] <= samples[0][1]:
        raise ValueError("No sustained pong or snapshot progress")

    # ROCLIC
    def stats(values):
        ordered = sorted(values)
        return {"mean": round(statistics.mean(ordered), 3),
                "p95": ordered[math.ceil(.95 * len(ordered)) - 1], "max": ordered[-1]}

    return dict(samples=len(samples), rtt_samples=len(pings), rtt_ms=stats(pings),
                pongs=samples[-1][0], snapshot_advance=samples[-1][1] - samples[0][1],
                sent_bytes_per_s=stats(row[2] for row in samples),
                received_bytes_per_s=stats(row[3] for row in samples),
                peak_pending_reliable=max(row[4] for row in samples),
                peak_pending_unreliable=max(row[5] for row in samples))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("logs", nargs="+", type=Path)
    parser.add_argument("--minimum", type=int, default=3)
    args = parser.parse_args()
    if args.minimum < 2:
        parser.error("At least two samples are required")
    print(json.dumps([summarize(path, args.minimum) for path in args.logs], allow_nan=False))
# ROCLIC
