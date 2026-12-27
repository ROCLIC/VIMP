# ROCLIC
"""Check the reference resources using only the dedicated server CLI."""
import argparse
import json
import os
from pathlib import Path
import socket
import subprocess
import tempfile
import time

from load_smoke import stop

REFERENCE = Path(__file__).resolve().parents[1] / "examples/roleplay"


def launch(server, root, command, marker, resources=REFERENCE / "resources", entry="rp"):
    config = {"host": "127.0.0.1", "logLevel": "info"}
    if entry == "rp":
        config = json.loads((REFERENCE / "server.json").read_text(encoding="utf-8"))
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", 0))
        config["port"] = probe.getsockname()[1]
    config["startResources"] = [entry] if entry else []
    path = root / "config.json"
    path.write_text(json.dumps(config), encoding="utf-8")
    lease, log = root / "control", root / "server.log"
    lease.touch()
    args = [server, "--config", path, "--world", "empty", "--supervisor-lease", lease]
    if resources:
        args += ["--resources", resources, "--resource-db", root / "profiles.sqlite"]
    if command:
        args += ["--command", entry + ":run", "--command-arg", command]
    with log.open("wb") as output:
        process = subprocess.Popen(args, stdout=output, stderr=subprocess.STDOUT, cwd=root)
    # ROCLIC
    try:
        deadline = time.monotonic() + 6
        while True:
            text = log.read_text(encoding="utf-8", errors="replace")
            assert process.poll() is None and time.monotonic() < deadline, (command, text)
            if any(line.endswith(marker) for line in text.splitlines()):
                break
            time.sleep(0.02)
        lease.unlink()
        assert process.wait(timeout=4) == 0, text
        return log.read_text(encoding="utf-8", errors="replace")
    finally:
        stop(process)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", type=Path, required=True)
    parser.add_argument("--modules", nargs="+", help="Replay through the last selected command including its prerequisites")
    args = parser.parse_args()
    server = args.bin_dir.resolve() / ("vimp-server.exe" if os.name == "nt" else "vimp-server")
    with tempfile.TemporaryDirectory(prefix="vimp-roleplay-") as folder:
        root = Path(folder)
        plain = launch(server, root, None, "Waiting for connections...", resources=None, entry=None)
        assert "[RESOURCE:" not in plain and not (root / "profiles.sqlite").exists()
        community = root / "alternative" / "community"
        community.mkdir(parents=True)
        (community / "resource.json").write_text(json.dumps({
            "name": "community", "script": "local.lua", "serverPermissions": []
        }), encoding="utf-8")
        (community / "local.lua").write_text("""
function on_start() commands.listen("run") end
function on_command(name, text)
    if name == "run" and text == "join" then console.info("welcome guest") end
end
""", encoding="utf-8")
        custom = launch(server, root, "join", "[RESOURCE:community] welcome guest",
                        resources=community.parent, entry="community")
        assert "[RESOURCE:rp]" not in custom and "[RESOURCE] Loaded identity" not in custom
        cases = [
            ("identity 1 register Luz", "stored Luz"),
            ("identity 1 register Other", "denied"),
            ("identity 1 get", "read Luz"),
            ("characters 1 create 1 Luz", "stored 0 Luz - -"),
            ("characters 1 create 2 Rio", "stored 0 Luz Rio -"),
            ("characters 1 select 2", "stored 2 Luz Rio -"),
            ("characters 1 select 3", "denied"),
            ("characters 1 profile 3", "denied"),
            ("characters 1 profile 1", "read 1 Luz 1 0 0 0"),
            ("characters 1 style 1 hair 17", "stored 1 Luz 1 0 17 0"),
            ("characters 1 style 1 face 255", "stored 1 Luz 1 255 17 0"),
            ("characters 1 style 1 outfit -1", "denied"),
            ("characters 1 style 1 hair 256", "denied"),
            ("characters 1 style 1 unknown 5", "denied"),
            ("characters 1 profile 2", "read 2 Rio 1 0 0 0"),
            ("characters 1 rename 1 Sol", "stored 2 Sol Rio -"),
            ("characters 1 select 1", "stored 1 Sol Rio -"),
            ("characters 1 get", "read 1 Sol Rio -"),
            ("characters 2 select 1", "denied"),
            ("characters 1 profile 1", "read 1 Sol 1 255 17 0"),
            ("characters 2 create 1 Sol", "stored 0 Sol - -"),
            ("characters 2 style 1 outfit 5", "stored 4 Sol 1 0 0 5"),
            ("characters 1 profile 1", "read 1 Sol 1 255 17 0"),
            ("inventory 1 add water 4", "stored 0 0 4 0 0 0 0"),
            ("inventory 1 add kit 1", "stored 0 0 4 1 0 0 0"),
            ("inventory 1 remove water 2", "stored 0 0 2 1 0 0 0"),
            ("inventory 1 remove water 3", "denied"),
            ("inventory 1 add radio -1", "denied"),
            ("inventory 1 get", "read 0 0 2 1 0 0 0"),
            ("inventory 2 get", "read 0 0 0 0 0 0 0"),
            ("inventory 20 add water 2", "stored 0 0 2 0 0 0 0"),
            ("economy 21 credit 500", "stored 500 0 0 0 0 1 500"),
            ("inventory 20 sell 20 water 1", "denied"),
            ("inventory 20 sell 21 radio 1", "denied"),
            ("inventory 20 sell 21 water -1", "denied"),
            ("inventory 20 sell 21 water 501", "denied"),
            ("inventory 20 get", "read 0 0 2 0 0 0 0"),
            ("inventory 21 get", "read 500 0 0 0 0 1 500"),
            ("admin 21 suspend 900 review", "stored suspended review"),
            ("inventory 20 sell 21 water 175", "denied"),
            ("admin 21 restore 900", "stored active -"),
            ("inventory 20 sell 21 water 175", "stored 175 0 1 0 0 1 175"),
            ("inventory 21 get", "read 325 0 1 0 0 2 -175"),
            ("inventory 20 get", "read 175 0 1 0 0 1 175"),
            ("economy 1 credit 5000", "stored 5000 0 2 1 0 1 5000"),
            ("economy 1 debit 100", "stored 4900 0 2 1 0 2 -100"),
            ("economy 1 debit 5000", "denied"),
            ("economy 1 credit 0", "denied"),
            ("economy 1 get", "read 4900 0 2 1 0 2 -100"),
            ("bank 1 deposit 2000", "stored 2900 2000 2 1 0 3 -2000"),
            ("bank 1 withdraw 500", "stored 3400 1500 2 1 0 4 500"),
            ("bank 1 withdraw 2000", "denied"),
            ("bank 1 deposit 4000", "denied"),
            ("bank 1 get", "read 3400 1500 2 1 0 4 500"),
            ("jobs 1 assign police", "stored police 0 0"),
            ("jobs 1 work", "denied"),
            ("jobs 1 start", "stored police 1 0"),
            ("jobs 1 assign medic", "denied"),
            ("jobs 1 work", "stored police 1 1"),
            ("jobs 1 finish", "stored police 0 1"),
            ("jobs 1 get", "read police 0 1"),
            ("jobs 1 start", "stored police 1 1"),
            ("jobs 2 assign medic", "stored medic 0 0"),
            ("jobs 2 start", "stored medic 1 0"),
            ("police 3 hold 2 theft", "denied"),
            ("police 3 hold 1 theft", "stored held 1 theft"),
            ("police 3 hold 1 theft", "denied"),
            ("police 3 get 1", "read held 1 theft"),
            ("police 3 release 9", "denied"),
            ("police 3 release 1", "stored free 1 -"),
            ("police 1 hold 1 theft", "denied"),
            ("medical 3 admit 1", "denied"),
            ("medical 3 treat 2", "denied"),
            ("medical 3 admit 2", "stored admitted 2"),
            ("medical 3 discharge 2", "denied"),
            ("medical 3 treat 2", "stored treated 2"),
            ("medical 3 get 2", "read treated 2"),
            ("medical 3 discharge 2", "stored released 2"),
            ("organizations 5 create 1 Port", "stored Port 1 0 0 0"),
            ("organizations 5 invite 1 2", "stored Port 1 2 0 0"),
            ("organizations 5 invite 1 2", "denied"),
            ("organizations 5 get 2", "read Port 1 2 0 0"),
            ("organizations 5 transfer 1 2", "stored Port 2 1 0 0"),
            ("organizations 5 remove 1 2", "denied"),
            ("organizations 5 remove 2 1", "stored Port 2 0 0 0"),
            ("organizations 5 get 1", "denied"),
            ("gangs 5 create 3 South", "stored South 3 0 0 0"),
            ("gangs 5 invite 3 2", "stored South 3 2 0 0"),
            ("gangs 5 get 2", "read South 3 2 0 0"),
            ("gangs 5 invite 2 1", "denied"),
            ("gangs 5 leave 3", "denied"),
            ("gangs 5 leave 2", "stored South 3 0 0 0"),
            ("gangs 5 get 2", "denied"),
            ("organizations 5 get 2", "read Port 2 0 0 0"),
            ("properties 8 register 1", "stored 1 1"),
            ("properties 8 register 2", "denied"),
            ("properties 8 unlock 1", "stored 1 0"),
            ("properties 8 transfer 1 2", "stored 2 1"),
            ("properties 8 unlock 1", "denied"),
            ("properties 8 get 2", "read 2 1"),
            ("garage 9 register 1 PORT9", "stored 1 PORT9 1 100"),
            ("garage 9 retrieve 2", "denied"),
            ("garage 9 retrieve 1", "stored 1 PORT9 0 100"),
            ("garage 9 retrieve 1", "denied"),
            ("garage 9 park 1", "stored 1 PORT9 1 100"),
            ("garage 9 get 1", "read 1 PORT9 1 100"),
            ("vehicles 9 fuel 1 65", "stored 1 PORT9 1 65"),
            ("vehicles 9 transfer 1 2", "stored 2 PORT9 1 65"),
            ("garage 9 retrieve 1", "denied"),
            ("garage 9 retrieve 2", "stored 2 PORT9 0 65"),
            ("vehicles 9 transfer 2 1", "denied"),
            ("vehicles 9 get 2", "read 2 PORT9 0 65"),
            ("shops 1 buy radio 1", "stored 900 1500 2 1 1 5 -2500"),
            ("shops 1 buy radio 1", "denied"),
            ("shops 1 buy water -2", "denied"),
            ("shops 1 buy gold 1", "denied"),
            ("inventory 1 get", "read 900 1500 2 1 1 5 -2500"),
            ("bank 1 get", "read 900 1500 2 1 1 5 -2500"),
            ("admin 4 suspend 10 policy", "denied"),
            ("admin 4 suspend 900 policy", "stored suspended policy"),
            ("admin 4 get 900", "read suspended policy"),
            ("admin 4 restore 10", "denied"),
            ("admin 4 restore 900", "stored active -"),
            ("admin 900 suspend 900 policy", "denied"),
            ("admin 6 suspend 900 review", "stored suspended review"),
            ("jobs 6 assign medic", "denied"),
            ("properties 3 register 6", "denied"),
            ("admin 6 restore 900", "stored active -"),
            ("jobs 6 assign medic", "stored medic 0 0"),
            ("admin 1 suspend 900 review", "stored suspended review"),
            ("characters 1 style 1 face 0", "denied"),
            ("shops 1 buy water 1", "denied"),
            ("bank 1 withdraw 100", "denied"),
            ("admin 1 restore 900", "stored active -"),
            ("inventory 1 get", "read 900 1500 2 1 1 5 -2500"),
        ]
        if args.modules:
            groups = [command.split()[0] for command, _ in cases]
            if unknown := set(args.modules) - set(groups):
                parser.error("Unknown command groups: " + ", ".join(sorted(unknown)))
            last = max(i for i, group in enumerate(groups) if group in args.modules)
            cases = cases[:last + 1]
        for command, expected in cases:
            log = launch(server, root, command, "[RESOURCE:rp] rp " + expected)
            module, target, action, *_ = command.split()
            event = (f"[RESOURCE:activity] module={module} target={target} "
                     f"action={action} result={expected.split()[0]}")
            assert log.count(event) == 1 and "activity unavailable" not in log, log
        print(f"VIMP roleplay passed {len(cases)} commands across dedicated restarts")


if __name__ == "__main__":
    main()
# ROCLIC
