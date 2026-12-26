# ROCLIC
"""Combine gcov line hits for the independent VIMP synchronization labs."""
import gzip
import json
from pathlib import Path


def summarize(root):
    paths = ["engine/protocol/protocol.cpp", "engine/synchronization/world_assembly.cpp",
             "engine/synchronization/interest.cpp"]
    hits = {root / path: {} for path in paths}
    for file in root.glob("*.gcov.json.gz"):
        with gzip.open(file, "rt", encoding="utf8") as source:
            report = json.load(source)
        for unit in report["files"]:
            path = (root / unit["file"]).resolve()
            if path not in hits:
                continue
            lines = hits[path]
            for row in unit["lines"]:
                line = row["line_number"]
                lines[line] = lines.get(line, 0) + row["count"]

    # ROCLIC
    result = {}
    for file, lines in hits.items():
        if not any(lines.values()):
            raise ValueError(f"Missing coverage for {file.name}")
        missing = sorted(n for n, count in lines.items() if not count)
        result[file.relative_to(root).as_posix()] = {
            "lines": len(lines), "covered": len(lines) - len(missing), "missing": missing,
        }
    return result


if __name__ == "__main__":
    print(json.dumps(summarize(Path.cwd()), indent=2))
# ROCLIC
