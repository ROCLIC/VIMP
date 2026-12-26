# ROCLIC
"""Exercise synchronized workers with independent loopback listeners."""
from pathlib import Path
import sys
import subprocess

from scale import aggregate, run, summary
from tick_profile import summarize
from compare_profiles import compare


def main(tool):
    for invalid in [(0, 1, 4), (33, 1, 4), (1, 0, 4), (1, 1025, 4), (16, 8, 2), (16, 8, 601)]:
        try:
            run(tool, *invalid)
        except ValueError:
            continue
        raise AssertionError(invalid)
    assert summary(range(1, 101))["p99"] == 99
    workers = run(tool, 16, 8, 5)
    stage = aggregate(workers)
    assert stage["sizes"] == [8, 8] and stage["overlap_ms"] >= 4500
    assert stage["min_moves"] > 0 and stage["moves"] >= 16 * stage["min_moves"]
    assert stage["entities"] == stage["closed"] == 16 and stage["active_lua"] == 2
    # ROCLIC
    assert stage["server_ms"] >= stage["encode_ms"] > 0
    assert stage["work_ms"]["count"] > 0 and stage["rtt_ms"]["count"] >= 16
    assert 0 <= stage["loss_pct"] <= 100 and stage["fragments_received"] > 0
    assert stage["error_mm"] == 0 <= stage["active_mean_mm"] <= stage["active_max_mm"]
    assert stage["peak_bytes_per_bot"] > 0 and stage["active_positions"] >= 16
    assert all(p["clients"] == 8 for series in stage["series"] for p in series)
    profile = summarize(aggregate(workers[:1]))
    assert profile["cpu_ms"] >= 0 and profile["peak_mib"] > 0 and profile["encode_ms"] > 0
    assert abs(sum(profile[k] for k in ("lua_roster_ms", "poll_without_encode_ms", "encode_ms"))
               - sum(workers[0]["ticks_ms"])) < 1e-6
    try:
        summarize(stage)
    except ValueError:
        pass
    else:
        raise AssertionError("Multi-world timing mixed into one tick")
    size = workers[0]["clients"]
    profile_pair = dict(environment={"clients": [size]}, revision="base", runs=[{}],
                        medians={str(size): profile})
    assert not any(row["investigate"] for row in compare(profile_pair, profile_pair, 0)["changes"])
    slower = dict(profile, tick_p95_ms=profile["tick_p95_ms"] * 1.25)
    candidate = dict(profile_pair, revision="test", medians={str(size): slower})
    regression = compare(profile_pair, candidate, 10)
    alerts = [row for row in regression["changes"] if row["investigate"]]
    assert len(alerts) == 1 and alerts[0]["metric"] == "tick_p95_ms"
    assert alerts[0]["clients"] == size and alerts[0]["percent"] == 25
    try:
        compare(profile_pair, dict(candidate, environment={"clients": [size + 1]}), 0)
    except ValueError:
        pass
    else:
        raise AssertionError("Unrelated workloads compared")
    fast = run(tool, 8, 8, 5, 60)
    assert fast[0]["tick_hz"] == 60 and fast[0]["snapshot_hz"] == 5
    assert workers[0]["tick_hz"] == 30 and workers[0]["snapshot_hz"] == 5
    assert aggregate(fast)["hz"] > 45 and 20 < stage["hz"] < 40
    try:
        aggregate([workers[0], fast[0]])
    except ValueError as error:
        assert "rates" in str(error)
    else:
        raise AssertionError("Mixed rates accepted")
    for args in (["--tick-hz", "60"], ["--scale-gate", ".", "--tick-hz", "42"]):
        rejected = subprocess.run([tool, *args], stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=5)
        assert rejected.returncode != 0 and b"--tick-hz" in rejected.stderr
    workers[0]["start_ms"] += 10000
    try:
        aggregate(workers)
    except ValueError:
        return
    raise AssertionError("Non-overlapping runs were combined")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
# ROCLIC
