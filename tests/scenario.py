# ROCLIC
"""Record, replay and compare VIMP loopback scenarios."""
import argparse
import hashlib
import json
from pathlib import Path
import random
import subprocess
import sys
import tempfile


def plan(seed, traffic, count):
    if not 2 <= count <= 128 or traffic not in ("cruise", "burst"):
        raise ValueError("Expected 2..128 steps and cruise or burst")
    rng = random.Random(seed)
    steps = []
    for i in range(count):
        active = traffic == "burst" and i % 4 < 3
        driver = rng.choice("NESW") if active or i % 2 == 0 else "idle"
        passenger = "ping" if active or i % 4 == 0 else "idle"
        walker = rng.choice("NESW") if active or i % 3 == 0 else "idle"
        steps.append({"delay_ms": 120 if active else 210, "actions": [driver, passenger, walker]})
    return {"seed": seed, "traffic": traffic, "steps": steps}


def execute(tool, scenario):
    root = Path(__file__).resolve().parents[1]
    with tempfile.TemporaryDirectory() as tmp:
        directory = Path(tmp)
        request = directory / "scenario.json"
        request.write_text(json.dumps(scenario), encoding="utf8")
        scripts = directory / "resources"
        orbit = root / "examples/resources/orbit/main.lua"
        source = orbit.read_bytes()
        for name, data in [("orbit", source), ("fault", b"function on_tick() while true do end end")]:
            folder = scripts / name
            folder.mkdir(parents=True)
            (folder / "main.lua").write_bytes(data)
            (folder / "resource.json").write_text(json.dumps({"name": name, "script": "main.lua"}))
        proc = subprocess.run([tool, request, scripts], text=True, timeout=180, capture_output=True)
        if proc.returncode:
            raise RuntimeError(proc.stderr)
        report = json.loads(proc.stdout)
        report["plan"] = scenario
        report["source_sha256"] = hashlib.sha256(source).hexdigest()
        return report


def difference(left, right, path="$"):
    if type(left) is type(right):
        if isinstance(left, dict) and left.keys() == right.keys():
            return next((diff for key in sorted(left)
                         if (diff := difference(left[key], right[key], path + "." + key))), None)
        if isinstance(left, list) and len(left) == len(right):
            return next((diff for i, (a, b) in enumerate(zip(left, right))
                         if (diff := difference(a, b, f"{path}[{i}]"))), None)
        if left == right:
            return None
    return f"{path}: {str(left)[:120]} != {str(right)[:120]}"


# ROCLIC
def changes(expected, observed):
    def index(positions):
        points = {entry["id"]: entry["mm"] for entry in positions}
        if len(points) != len(positions):
            raise ValueError("Duplicate entity in snapshot")
        return points
    a, b = index(expected), index(observed)
    return [{"entity": key, "expected": a.get(key), "observed": b.get(key)}
            for key in sorted(a.keys() | b.keys()) if a.get(key) != b.get(key)]


def diagnose(trace):
    for step, (frame, views) in enumerate(zip(trace["frames"], trace["replicas"], strict=True)):
        if len(views) != len(frame["actors"]):
            raise ValueError("Missing replica")
        for observer, view in enumerate(views):
            delta = changes(frame["positions"], view)
            if delta:
                yield dict(step=step, time_ms=frame["time_ms"], observer=observer, differences=delta)


def compare(left, right):
    for key in ("plan", "source_sha256", "frames", "failures", "reconnected"):
        diff = difference(left[key], right[key], key)
        if diff:
            return diff
    return None


def read(path):
    with path.open("rb") as stream:
        raw = stream.read(1048577)
    if len(raw) > 1048576:
        raise ValueError("Recording too large")
    return json.loads(raw)


def main():
    parser = argparse.ArgumentParser()
    subs = parser.add_subparsers(dest="command", required=True)
    for name in ("record", "replay", "diff"):
        cmd = subs.add_parser(name)
        cmd.add_argument("trace", type=Path)
        if name != "diff":
            cmd.add_argument("--tool", required=True, type=Path)
        else:
            cmd.add_argument("other", type=Path)
        if name == "record":
            cmd.add_argument("--seed", type=int, default=42)
            cmd.add_argument("--steps", type=int, default=8)
            cmd.add_argument("--traffic", choices=("burst", "cruise"), default="burst")
    subs.add_parser("diagnose").add_argument("trace", type=Path)
    args = parser.parse_args()
    if args.command == "diagnose":
        differences = list(diagnose(read(args.trace)))
        print(json.dumps(differences))
        sys.exit(int(bool(differences)))
    if args.command == "record":
        result = execute(args.tool, plan(args.seed, args.traffic, args.steps))
        with args.trace.open("x", encoding="utf8") as out:
            json.dump(result, out, sort_keys=True)
    else:
        reference = read(args.trace)
        sample = read(args.other) if args.command == "diff" else execute(args.tool, reference["plan"])
        diff = compare(reference, sample)
        if diff:
            sys.exit(diff)
        print("VIMP states match")


if __name__ == "__main__":
    main()
# ROCLIC
