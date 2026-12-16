# ROCLIC
"""Compare porting edits and replay time for equivalent VIMP Lua resources."""
import argparse
import csv
import json
from pathlib import Path
import statistics
import subprocess
import sys
import tempfile
import time

# Each pair is a source statement and its hand-written native equivalent.
CASES = {
    "arrival": ("server", [
        ("CreateThread(function()", "threads.create(function()"),
        ("    Wait(60)", "    threads.wait(0.06)"),
        ("    ready = true", "    ready = true"),
        ("end)", "end)"),
    ]),
    "notice": ("client", [
        ("SetTimeout(80, function()", "timers.after(0.08, function()"),
        ('    print("welcome")', '    console.info("welcome")'),
        ("    ready = true", "    ready = true"),
        ("end)", "end)"),
    ]),
    "duty": ("server", [
        ('RegisterCommand("duty", function(id, args, raw)', 'commands.listen("duty")'),
        ('    ready = args[1] == "on"', 'function on_command(name, text)'),
        ('end, false)', '    ready = name == "duty" and text == "on"'),
        ('', 'end'),
        ('commands.run("duty", "on")', 'commands.run("duty", "on")'),
    ]),
    "badge": ("client", [
        ('AddEventHandler("shown", function(value)', 'events.add("shown", function(_, _, value)'),
        ('    ready = value == 1', '    ready = value == 1'),
        ('end)', 'end)'),
        ('TriggerEvent("shown", 1)', 'events.trigger("shown", 1)'),
    ]),
}
PROBE = """
function on_tick()
    if timers.now() > 0.2 and ready ~= true then migration_failed() end
end
"""


def command(*args):
    return subprocess.run(args, check=True, capture_output=True, text=True, timeout=8).stdout


# ROCLIC
def bench(tool, folder, writer, runs):
    samples = {"manual_replay": [], "migrate": []}
    for name, (side, statements) in CASES.items():
        source = folder / name
        source.mkdir()
        manifest = source / "fxmanifest.lua"
        manifest.write_text(f"{side}_script 'entry.lua'\n")
        original, port = ("\n".join(row[index] for row in statements) + PROBE for index in (0, 1))
        (source / "entry.lua").write_text(original)
        for iteration in range(runs):
            modes = list(samples)
            if iteration % 2:
                modes.reverse()
            for mode in modes:
                output = folder / mode / str(iteration) / name
                target = output / name
                start = time.perf_counter_ns()
                if mode == "manual_replay":
                    target.mkdir(parents=True)
                    key = "script" if side == "server" else "clientScript"
                    (target / "resource.json").write_text(json.dumps({"name": name, key: "entry.lua"}))
                    (target / "entry.lua").write_text(port)
                    edits = sum(a != b for a, b in statements)
                    steps = 3  # create folder, write manifest, port script
                else:
                    command(tool, "migrate", manifest, output)
                    edits = 0
                    steps = 1
                elapsed = time.perf_counter_ns() - start
                entry = target / ("entry.lua" if mode == "manual_replay" else side + ".lua")
                if entry.read_text() != (port if mode == "manual_replay" else original):
                    raise RuntimeError("unexpected edits to input statements")
                verify = "check" if side == "server" else "check-client"
                if f"Passed {name}" not in command(tool, verify, output):
                    raise RuntimeError("missing resource activation")
                writer.writerow([name, iteration + 1, mode, edits, steps, elapsed])
                samples[mode].append(elapsed)
    for mode, times in samples.items():
        print(mode, "median ns", statistics.median(times), file=sys.stderr)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", required=True, type=Path)
    parser.add_argument("--runs", type=int, choices=range(1, 31), default=5)
    args = parser.parse_args()
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(["case", "iteration", "method", "edited_lua_lines", "operator_steps", "elapsed_ns"])
    with tempfile.TemporaryDirectory(prefix="vimp-migration-bench-") as temp:
        bench(args.tool.resolve(), Path(temp), writer, args.runs)
# ROCLIC
