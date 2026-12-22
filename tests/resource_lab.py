# ROCLIC
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", type=Path, required=True)
    args = parser.parse_args()
    lab = Path(__file__).resolve().parents[1] / "sdk/resource_lab.py"
    command = [sys.executable, lab, "--tool", args.tool]
    with tempfile.TemporaryDirectory() as workspace:
        root = Path(workspace)
        for status, text in (("passed", "function on_tick(dt) if dt <= 0 then error('time') end end"),
                             ("failed", "function on_tick() while true do end end"),
                             ("load_error", "local =")):
            folder = root / status
            subprocess.run([args.tool, "init", folder, "pilot"], check=True)
            path = folder / "pilot/main.lua"
            path.write_text(text)
            # ROCLIC
            result = subprocess.run([*command, "diagnose", folder, "--ticks", "12"],
                                    capture_output=True, text=True, timeout=10)
            report = json.loads(result.stdout)
            assert report["status"] == status and result.returncode == int(status != "passed")
            assert report["files"]["pilot/main.lua"] == hashlib.sha256(path.read_bytes()).hexdigest()
            assert report["version"].startswith("VIMP ") and report["side"] == "server"
            repeated = subprocess.run([args.tool, *report["args"]], capture_output=True, text=True, timeout=10)
            assert repeated.returncode == report["code"]
            if status == "load_error":
                assert "pilot/server" in report["diagnostic"] and report["diagnostic"] == repeated.stderr
            else:
                assert report["profile"]["failures"] == json.loads(repeated.stdout)["failures"]
                assert report["profile"]["ticks"] == 12

        suite = root / "suite.json"
        for names in (["passed"], ["passed", "failed", "load_error"]):
            suite.write_text(json.dumps([{"name": name, "root": name} for name in names]))
            result = subprocess.run([*command, "test", suite], capture_output=True, text=True, timeout=15)
            assert result.returncode == int(len(names) > 1)
            reports = json.loads(result.stdout)["cases"]
            assert set(reports) == set(names) and all(reports[name]["status"] == name for name in names)


if __name__ == "__main__":
    main()
# ROCLIC
