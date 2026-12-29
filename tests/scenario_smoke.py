# ROCLIC
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

import scenario


def main(tool):
    with tempfile.TemporaryDirectory() as temp:
        trace = Path(temp) / "run.json"
        cli = [sys.executable, "-B", scenario.__file__]
        subprocess.run([*cli, "record", trace, "--tool", tool], check=True)
        first = scenario.read(trace)
        if len(sys.argv) == 3:
            Path(sys.argv[2]).write_bytes(trace.read_bytes())
        slow = scenario.execute(tool, scenario.plan(42, "cruise", 8))
        assert first["plan"] == scenario.plan(42, "burst", 8)
        assert len(first["frames"]) == len(first["observed_ms"]) == 8
        for report in (first, slow):
            assert report["reconnected"]
            assert len(report["failures"]) == 1 and report["failures"][0]["resource"] == "fault"
            assert "budget" in report["failures"][0]["reason"]
            for i, frame in enumerate(report["frames"]):
                assert frame["resources"] == ["orbit"]
                assert report["observed_ms"][i] >= frame["time_ms"]
                entities = {e["id"]: e["mm"] for e in frame["positions"]}
                driver, passenger, walker = frame["actors"]
                assert [a["seat"] for a in frame["actors"]] == [0, 1, 255]
                assert entities[frame["car"]] == entities[passenger["id"]]
                assert all(a["moves"] == a["ack"] for a in frame["actors"])
                if i == 7:
                    assert frame["marker"] not in entities
                else:
                    assert entities[frame["marker"]] == [(i+1)*1000, 0, 2000]
            totals = [a["moves"] + a["pings"] for a in report["frames"][-1]["actors"]]
            assert totals == [sum(step["actions"][i] != "idle" for step in report["plan"]["steps"])
                              for i in range(3)]
            assert report["messages"] >= sum(totals)
            print(report["plan"]["traffic"], totals, report["messages"], report["observed_ms"])
        # ROCLIC
        assert first["messages"] > slow["messages"]
        subprocess.run([*cli, "replay", trace, "--tool", tool], check=True)
        delayed = scenario.execute(tool, dict(first["plan"], delay_fault=True))
        assert delayed["failures"] == first["failures"]
        diff = scenario.difference(first["frames"], delayed["frames"])
        assert diff is None, diff
        assert first["frames"][0]["positions"][1]["mm"] == [2978, 359, 2000]
        changed = copy.deepcopy(first)
        changed["frames"][3]["positions"][0]["mm"][1] += 1
        assert not list(scenario.diagnose(first))
        replica = copy.deepcopy(first)
        frame = first["frames"][3]
        points = replica["replicas"][3][1]
        points[0]["mm"][1] += 1
        removed = points.pop()
        damaged = trace.with_name("replica.json")
        damaged.write_text(json.dumps(replica))
        result = subprocess.run([*cli, "diagnose", damaged], text=True, capture_output=True)
        assert result.returncode == 1, result
        issue, = json.loads(result.stdout)
        assert (issue["step"], issue["time_ms"], issue["observer"]) == (3, frame["time_ms"], 1)
        mismatch, missing = issue["differences"]
        assert mismatch["entity"] == points[0]["id"] and mismatch["observed"][1] - mismatch["expected"][1] == 1
        assert missing["entity"] == removed["id"] and missing["observed"] is None
        other = trace.with_name("changed.json")
        other.write_text(json.dumps(changed))
        diff = subprocess.run([*cli, "diff", trace, other], text=True, capture_output=True)
        assert diff.returncode == 1 and "frames[3].positions[0].mm[1]" in diff.stderr


if __name__ == "__main__":
    main(sys.argv[1])
# ROCLIC
