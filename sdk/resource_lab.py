# ROCLIC
"""VIMP resource diagnostics and local test runner."""
import argparse
import hashlib
import json
from pathlib import Path
import platform
import subprocess
import sys

REPORT_SCHEMA = 1
DEFAULT = Path(__file__).resolve().parents[1] / "bin" / ("vimp-resource.exe" if sys.platform == "win32" else "vimp-resource")


def fingerprint(root):
    files = {}
    total = 0
    for count, path in enumerate(root.rglob("*"), 1):
        if count > 2048 or path.is_symlink() or (hasattr(path, "is_junction") and path.is_junction()):
            raise ValueError("Unbounded or linked input")
        if path.is_dir():
            continue
        if not path.is_file() or path.stat().st_size > 2 ** 20:
            raise ValueError("Invalid input file")
        with path.open("rb") as stream:
            data = stream.read(2 ** 20 + 1)
        total += len(data)
        if total > 32 * 2 ** 20 or len(data) > 2 ** 20:
            raise ValueError("Input too large")
        files[path.relative_to(root).as_posix()] = hashlib.sha256(data).hexdigest()
    return files


def budget_digest(path):
    if not path.is_file() or path.is_symlink() or path.stat().st_size > 16384:
        raise ValueError("Invalid budget configuration")
    with path.open("rb") as stream:
        data = stream.read(16385)
    if len(data) > 16384:
        raise ValueError("Budget configuration too large")
    return hashlib.sha256(data).hexdigest()


def read_profile(output, ticks, code):
    """Validate the native profile before marking a resource case as passed."""
    data = json.loads(output)
    if (not isinstance(data, dict) or type(data.get("ticks")) is not int or data["ticks"] != ticks
            or not isinstance(data.get("resources"), list) or not isinstance(data.get("failures"), list)
            or bool(data["failures"]) != bool(code)):
        raise ValueError("Invalid profile envelope")
    seen = set()
    for item in data["resources"]:
        if (not isinstance(item, dict) or not isinstance(item.get("name"), str)
                or not item["name"] or item["name"] in seen or type(item.get("active")) is not bool
                or type(item.get("ticks")) is not int or not 0 <= item["ticks"] <= ticks
                or (code == 0 and not item["active"])):
            raise ValueError("Invalid resource sample")
        if item["active"] and (item["ticks"] != ticks or item.get("failure")):
            raise ValueError("Active resource did not complete the requested profile")
        if "cpu_samples" in item and (type(item["cpu_samples"]) is not int
                                     or not 0 <= item["cpu_samples"] <= item["ticks"]):
            raise ValueError("Invalid CPU sample count")
        for field in ("tick_wall_ns", "max_tick_wall_ns", "lua_heap_bytes", "lua_peak_heap_bytes"):
            if type(item.get(field)) is not int or item[field] < 0:
                raise ValueError("Invalid profile measurement")
        if (item["max_tick_wall_ns"] > item["tick_wall_ns"]
                or item["lua_heap_bytes"] > item["lua_peak_heap_bytes"]):
            raise ValueError("Inconsistent profile measurement")
        seen.add(item["name"])
    for error in data["failures"]:
        if (not isinstance(error, dict) or not isinstance(error.get("name"), str)
                or error["name"] not in seen or not isinstance(error.get("reason"), str)):
            raise ValueError("Invalid failure record")
    return data


def diagnose(tool, root, side, ticks, budgets=None):
    mode = "profile-client" if side == "client" else "profile"
    if not root.is_dir() or type(ticks) is not int or not 1 <= ticks <= 300 or side not in ("server", "client"):
        raise ValueError("Invalid resource case")
    version = subprocess.check_output([tool, "--version"], timeout=5, text=True).strip()
    args = [mode, str(root.resolve()), "--ticks", str(ticks)]
    if budgets is not None:
        digest = budget_digest(budgets)
        args.extend(["--budgets", str(budgets.resolve())])
    files = fingerprint(root)
    result = subprocess.run([tool, *args], capture_output=True, timeout=20,
                            encoding="utf8", errors="replace")
    if files != fingerprint(root):
        raise ValueError("Inputs changed while profiling")
    report = {"schema_version": REPORT_SCHEMA, "version": version, "platform": platform.system(), "args": args,
              "files": files, "code": result.returncode, "side": side}
    if budgets is not None:
        if digest != budget_digest(budgets):
            raise ValueError("Budget configuration changed while profiling")
        report["budget_sha256"] = digest
    if result.returncode == 1 and "[FATAL]" in result.stderr:
        report.update(status="load_error", diagnostic=result.stderr[:2048])
    elif result.returncode in (0, 1):
        try:
            profile = read_profile(result.stdout, ticks, result.returncode)
        except (ValueError, RecursionError):
            report.update(status="tool_error", diagnostic="Invalid native resource profile")
            return report
        if not profile["resources"]:
            report.update(status="load_error", diagnostic="No scripts on selected side")
        else:
            report.update(status="failed" if result.returncode else "passed", profile=profile)
    else:
        report.update(status="tool_error", diagnostic=result.stderr[:2048])
    return report


# ROCLIC
def suite(tool, path):
    with path.open("rb") as stream:
        raw = stream.read(32769)
    if len(raw) > 32768:
        raise ValueError("Suite too large")
    cases = json.loads(raw)
    if not isinstance(cases, list) or not 1 <= len(cases) <= 64:
        raise ValueError("Expected 1..64 cases")
    parent = path.resolve().parent
    reports = {}
    for case in cases:
        if (not isinstance(case, dict) or not {"name", "root"} <= set(case)
                or set(case) - {"name", "root", "side", "ticks", "budgets"}
                or ("budgets" in case and not isinstance(case["budgets"], str))
                or not isinstance(case["name"], str) or not 1 <= len(case["name"]) <= 64
                or case["name"] in reports or not isinstance(case["root"], str)):
            raise ValueError("Invalid or duplicate case")
        root = (parent / case["root"]).resolve()
        if not root.is_relative_to(parent):
            raise ValueError("Case outside suite")
        budgets = None
        if "budgets" in case:
            budgets = parent / case["budgets"]
            if not budgets.resolve().is_relative_to(parent):
                raise ValueError("Budget configuration outside suite")
        reports[case["name"]] = diagnose(tool, root, case.get("side", "server"),
                                         case.get("ticks", 10), budgets)
    print(json.dumps({"schema_version": REPORT_SCHEMA, "cases": reports}, sort_keys=True))
    return int(any(result["status"] != "passed" for result in reports.values()))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", type=Path, default=DEFAULT)
    actions = parser.add_subparsers(dest="action", required=True)
    diag = actions.add_parser("diagnose")
    diag.add_argument("root", type=Path)
    diag.add_argument("--side", choices=["client", "server"], default="server")
    diag.add_argument("--budgets", type=Path)
    diag.add_argument("--ticks", type=int, default=10)
    actions.add_parser("test").add_argument("suite", type=Path)
    args = parser.parse_args()
    if args.action == "test":
        return suite(args.tool, args.suite)
    report = diagnose(args.tool, args.root, args.side, args.ticks, args.budgets)
    print(json.dumps(report, sort_keys=True))
    return int(report["status"] != "passed")


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (ValueError, OSError, RecursionError, subprocess.SubprocessError) as error:
        print(str(error), file=sys.stderr)
        sys.exit(2)
# ROCLIC
