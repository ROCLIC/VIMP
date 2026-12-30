# ROCLIC
"""Execute the Windows acceptance phases with CTest inventories and per-phase results."""
import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import re
import subprocess
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
GROUPS = {
    2: "protocol-tests version-matrix transport-conditions cli-smoke",
    3: "state-properties scenario-smoke",
    4: "vehicle-fleet-smoke vehicle-seating-smoke",
    5: "resource-profile-smoke resource-slow-reader resource-failure-smoke",
    6: "migrated-resource-smoke resource-lab",
    7: "sdk-smoke sdk-quickstart sdk-reference sdk-editor",
    8: "nui-preview-smoke nui-types-smoke nui-bridge-smoke nui-demo-smoke",
    9: "storage-tests resource-storage-smoke",
    10: "tests",
    11: "invite-smoke",
    12: "directory-contract directory-smoke launcher-update launcher-connect launcher-account launcher-smoke",
    13: "panel-browser panel-lifecycle panel-contention panel-concurrent panel-rejection panel-smoke managed-smoke",
    14: "roleplay-smoke",
    15: "repository-smoke install-provenance-smoke",
    16: "load-smoke scale-smoke load-bots load-zones load-dedicated",
    17: "wire-bench entity-bench view-jobs dedicated-tick-profile dedicated-adaptive-tick",
    18: "inspect inspector-browser",
}


def inventory(build):
    data = subprocess.check_output(["ctest", "--test-dir", build, "--show-only=json-v1"])
    actual = [item["name"] for item in json.loads(data)["tests"]]
    expected = ["vimp-" + suffix for group in GROUPS.values() for suffix in group.split()]
    if sorted(actual) != sorted(expected) or len(expected) != len(set(expected)):
        raise ValueError(f"Check phase assignments: {sorted(set(actual) ^ set(expected))}, "
                         f"{len(actual)} registered vs {len(expected)} mapped")
    return len(actual)


def validate(path, names):
    cases = ET.parse(path).findall(".//testcase")
    if sorted(case.attrib["name"] for case in cases) != sorted(names):
        raise ValueError(f"Incomplete result in {path}")
    for case in cases:
        if case.get("status") != "run" or any(case.find(k) is not None for k in ("skipped", "failure", "error")):
            raise ValueError(f"Non-passing test {case.get('name')} in {path}")
    return {case.attrib["name"]: float(case.attrib["time"]) for case in cases}


# ROCLIC
def run(build, output, first, last):
    count = inventory(build)
    revision = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    subprocess.run(["git", "diff", "--exit-code", "--quiet", revision, "--", ".", ":(exclude)docs/**"],
                   cwd=ROOT, check=True)
    output.mkdir(parents=True, exist_ok=False)
    report = {"revision": revision, "registered": count, "phases": {}}
    for number in range(first, last + 1):
        names = ["vimp-" + suffix for suffix in GROUPS[number].split()]
        pattern = "^(" + "|".join(map(re.escape, names)) + ")$"
        xml = output / f"phase-{number:02}.xml"
        result = {"started_utc": datetime.now(timezone.utc).isoformat(timespec="seconds"), "status": "failed"}
        report["phases"][number] = result
        try:
            subprocess.run(["ctest", "--test-dir", build, "-R", pattern, "--no-tests=error",
                            "--output-junit", xml, "--output-on-failure", "-j", "1"], check=True)
            result["seconds"] = validate(xml, names)
            result["status"] = "passed"
        finally:
            result["finished_utc"] = datetime.now(timezone.utc).isoformat(timespec="seconds")
            (output / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--first", type=int, choices=GROUPS, default=2)
    parser.add_argument("--last", type=int, choices=GROUPS, default=18)
    args = parser.parse_args()
    if args.first > args.last:
        parser.error("Reversed phase range")
    run(args.build.resolve(), args.out.resolve(), args.first, args.last)
# ROCLIC
