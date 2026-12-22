# ROCLIC
"""VIMP resource diagnostics and local test runner."""
import argparse
import hashlib
import json
from pathlib import Path
import platform
import subprocess
import sys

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


def diagnose(tool, root, side, ticks):
    mode = "profile-client" if side == "client" else "profile"
    if not root.is_dir() or type(ticks) is not int or not 1 <= ticks <= 300 or side not in ("server", "client"):
        raise ValueError("Invalid resource case")
    version = subprocess.check_output([tool, "--version"], timeout=5, text=True).strip()
    args = [mode, str(root.resolve()), "--ticks", str(ticks)]
    files = fingerprint(root)
    result = subprocess.run([tool, *args], capture_output=True, timeout=20,
                            encoding="utf8", errors="replace")
    if files != fingerprint(root):
        raise ValueError("Inputs changed while profiling")
    report = {"version": version, "platform": platform.system(), "args": args,
              "files": files, "code": result.returncode, "side": side}
    if result.returncode == 1 and "[FATAL]" in result.stderr:
        report.update(status="load_error", diagnostic=result.stderr[:2048])
    elif result.returncode in (0, 1):
        profile = json.loads(result.stdout)
        if not profile["resources"]:
            report.update(status="load_error", diagnostic="No scripts on selected side")
        else:
            report.update(status="failed" if result.returncode else "passed", profile=profile)
    else:
        report.update(status="tool_error", diagnostic=result.stderr[:2048])
    return report


# ROCLIC
def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", type=Path, default=DEFAULT)
    actions = parser.add_subparsers(dest="action", required=True)
    diag = actions.add_parser("diagnose")
    diag.add_argument("root", type=Path)
    diag.add_argument("--side", choices=["client", "server"], default="server")
    diag.add_argument("--ticks", type=int, default=10)
    args = parser.parse_args()
    report = diagnose(args.tool, args.root, args.side, args.ticks)
    print(json.dumps(report, sort_keys=True))
    return int(report["status"] != "passed")


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (ValueError, OSError, RecursionError, subprocess.SubprocessError) as error:
        print(str(error), file=sys.stderr)
        sys.exit(2)
# ROCLIC
