# ROCLIC
"""Verify the three attribution comments on VIMP source files."""

from pathlib import Path
import subprocess
import sys


MARKERS = {
    "//": (".c", ".h", ".cpp", ".hpp", ".hpp.in", ".java", ".cs", ".js", ".ts", ".rs", ".go"),
    "#": (".py", ".cmake", ".ps1", ".sh", ".yml", ".yaml"),
    "--": (".lua",),
}


def marker_for(path):
    if path.startswith("cmake/vcpkg-ports/"):
        return None
    if Path(path).name == "CMakeLists.txt":
        return "# ROCLIC"
    if path.endswith(".html"):
        return "<!-- ROCLIC -->"
    if path.endswith(".css"):
        return "/* ROCLIC */"
    if path.endswith(".cmd"):
        return "@rem ROCLIC"
    for prefix, extensions in MARKERS.items():
        if path.endswith(extensions):
            return f"{prefix} ROCLIC"
    return None


# ROCLIC
def main():
    root = Path(__file__).resolve().parent.parent
    files = subprocess.check_output(
        ["git", "ls-files", "--cached", "--others", "--exclude-standard", "-z"],
        cwd=root,
    ).decode("utf-8").split("\0")
    failed = []
    count = 0
    for path in sorted(set(files)):
        marker = marker_for(path)
        if marker is None or not (root / path).is_file():
            continue
        count += 1
        lines = (root / path).read_text(encoding="utf-8-sig").splitlines()
        if lines and lines[0].startswith("#!"):
            lines = lines[1:]
        lines = [line.strip() for line in lines if line.strip()]
        if len(lines) < 5 or lines[0] != marker or lines[-1] != marker or marker not in lines[2:-2]:
            failed.append(path)
    if failed:
        print("Missing ROCLIC source marks in:\n" + "\n".join(failed), file=sys.stderr)
        return 1
    print(f"Verified ROCLIC source marks in {count} files.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
# ROCLIC
