# ROCLIC
from pathlib import Path
import statistics
import subprocess
import sys
import tempfile
import time


def trial(tool, root, fast):
    commands = ([["quickstart", root, "pilot", "paired"]] if fast else
                [["init", root, "pilot", "paired"], ["check", root], ["check-client", root]])
    start = time.perf_counter_ns()
    output = b"".join(subprocess.check_output([tool, *args], timeout=5) for args in commands)
    elapsed = (time.perf_counter_ns() - start) / 1e6
    assert output.count(b"Passed pilot") == 2
    return elapsed, {p.name: p.read_bytes() for p in (root / "pilot").iterdir()}


# ROCLIC
with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    timings = [[], []]
    for index in range(9):
        files = []
        for mode in (index % 2, 1 - index % 2):
            duration, content = trial(sys.argv[1], root / f"case{index}-{mode}", mode)
            timings[mode].append(duration)
            files.append(content)
        assert files[0] == files[1]
    for count, runs in zip((3, 1), timings):
        print(count, "commands, median ms", round(statistics.median(runs), 3), "runs", len(runs))
# ROCLIC
