# ROCLIC
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import runpy
import sys
import tempfile
from unittest.mock import patch


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", type=Path, required=True)
    parser.add_argument("--reference", type=Path, help="Trusted extracted preview containing sdk and bin")
    args = parser.parse_args()
    lab = Path(__file__).resolve().parents[1] / "sdk/resource_lab.py"
    command = [sys.executable, lab, "--tool", args.tool]
    diagnose = runpy.run_path(str(lab))["diagnose"]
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
            assert report["schema_version"] == 1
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

        # Keep the server script valid so testing the wrong side cannot hide client failures.
        def check_client(driver, tool):
            for status in ("passed", "failed", "load_error"):
                folder = root / ("client-" + status)
                script = folder / "pilot/client.lua"
                if not folder.exists():
                    script.parent.mkdir(parents=True)
                    (script.parent / "resource.json").write_text(json.dumps(
                        dict(name="pilot", script="main.lua", clientScript="client.lua")))
                    (script.parent / "main.lua").write_text("function on_start() end")
                    script.write_bytes((root / status / "pilot/main.lua").read_bytes())
                result = subprocess.run([sys.executable, "-B", driver, "--tool", tool, "diagnose",
                                         folder, "--side", "client", "--ticks", "12"],
                                        capture_output=True, text=True, timeout=15)
                data = json.loads(result.stdout)
                assert result.returncode == int(status != "passed") and data["status"] == status, data
                assert data["side"] == "client" and data["args"][0] == "profile-client"
                assert data["files"]["pilot/client.lua"] == hashlib.sha256(script.read_bytes()).hexdigest()
                if driver == lab:
                    assert data["schema_version"] == 1
                if status == "load_error":
                    assert "pilot/client" in data["diagnostic"], data
                else:
                    assert data["profile"]["ticks"] == 12
                    assert bool(data["profile"]["failures"]) == (status == "failed")

        check_client(lab, args.tool)
        if args.reference:
            previous = args.reference.resolve(strict=True)
            binary = previous / "bin" / args.tool.name
            scripts = previous / "sdk/resource_lab.py"
            if binary.samefile(args.tool) or scripts.samefile(lab):
                raise ValueError("Expected a separate reference distribution")
            for driver, tool in ((lab, binary), (scripts, args.tool)):
                for status in ("passed", "failed", "load_error"):
                    result = subprocess.run([sys.executable, "-B", driver, "--tool", tool,
                                             "diagnose", root / status, "--ticks", "12"],
                                            capture_output=True, text=True, timeout=30)
                    data = json.loads(result.stdout)
                    assert result.returncode == int(status != "passed") and data["status"] == status
                    assert data["files"]["pilot/main.lua"] == hashlib.sha256(
                        (root / status / "pilot/main.lua").read_bytes()).hexdigest()
                    if driver == lab:
                        assert data["schema_version"] == 1
                    if status != "load_error":
                        assert data["profile"]["ticks"] == 12
                check_client(driver, tool)
            print("SDK cross-check passed in both directions for three server and three client cases")

        sample = {"name": "pilot", "active": True, "ticks": 12, "tick_wall_ns": 300,
                  "max_tick_wall_ns": 100, "lua_heap_bytes": 200, "lua_peak_heap_bytes": 250}
        envelope = {"ticks": 12, "resources": [sample], "failures": []}
        for invalid in (None, {}, dict(envelope, ticks=11), dict(envelope, resources=[sample, sample]),
                        dict(envelope, failures=[{"name": "pilot", "reason": "unexpected"}]),
                        dict(envelope, resources=[dict(sample, active=False)]),
                        dict(envelope, resources=[dict(sample, ticks=11)]),
                        dict(envelope, resources=[dict(sample, cpu_samples=13)]),
                        dict(envelope, resources=[dict(sample, cpu_samples=True)]),
                        dict(envelope, resources=[dict(sample, failure="stopped")]),
                        dict(envelope, resources=[dict(sample, lua_heap_bytes=251)]),
                        dict(envelope, resources=[dict(sample, max_tick_wall_ns=301)])):
            result = subprocess.CompletedProcess([], 0, json.dumps(invalid), "")
            with patch.object(subprocess, "check_output", return_value="VIMP test"), patch.object(
                    subprocess, "run", return_value=result):
                report = diagnose(args.tool, root / "passed", "server", 12)
            assert report["status"] == "tool_error" and "profile" not in report

        config = root / "limits.json"
        config.write_text(json.dumps({"resourceBudgets": {"pilot": {"heapKiB": 768}}}))
        suite = root / "suite.json"
        case = {"name": "limited", "root": "passed", "budgets": config.name}
        suite.write_text(json.dumps([case]))
        for options in (["diagnose", root / "passed", "--budgets", config], ["test", suite]):
            result = subprocess.run([*command, *options], capture_output=True, text=True,
                                    timeout=15, check=True)
            report = json.loads(result.stdout)
            if options[0] == "test":
                report = report["cases"]["limited"]
            assert report["budget_sha256"] == hashlib.sha256(config.read_bytes()).hexdigest()
            assert report["profile"]["resources"][0]["budget"]["heapKiB"] == 768
        for invalid in ("../outside.json", None, 12):
            suite.write_text(json.dumps([{**case, "budgets": invalid}]))
            result = subprocess.run([*command, "test", suite], capture_output=True, timeout=15)
            assert result.returncode == 2 and not result.stdout

        for names in (["passed"], ["passed", "failed", "load_error"]):
            suite.write_text(json.dumps([{"name": name, "root": name} for name in names]))
            result = subprocess.run([*command, "test", suite], capture_output=True, text=True, timeout=15)
            assert result.returncode == int(len(names) > 1)
            document = json.loads(result.stdout)
            assert document["schema_version"] == 1
            reports = document["cases"]
            assert all(item["schema_version"] == 1 for item in reports.values())
            assert set(reports) == set(names) and all(reports[name]["status"] == name for name in names)


if __name__ == "__main__":
    main()
# ROCLIC
