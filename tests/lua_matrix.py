# ROCLIC
"""Check SDK budgets, live restarts and SQLite contention on one configuration."""
from contextlib import closing
from pathlib import Path
import argparse
import hashlib
import json
import socket
import sqlite3
import subprocess
import os
import tempfile
import time

from dedicated_soak import usage
from resource_storage_smoke import write_contention_probe

provider = """-- ROCLIC
local n, trip = 0, false
function on_start()
    commands.listen("trip")
    console.info("provider ready")
end
function on_command(name)
    if name == "trip" then trip = true end
end
-- ROCLIC
function on_tick()
    n=n+1
    if trip or (not settings.flag('manual') and n == 60) then
        local total=0
        for i=1,2000 do total=total+i end
    end
end
-- ROCLIC
"""
def write_graph(root):
    root.mkdir()
    for name, deps, source in [
        ("base", [], provider),
        ("leaf", ["base"], "-- ROCLIC\n-- ROCLIC\nfunction on_start() console.info('leaf ready') end\n-- ROCLIC"),
        ("other", [], """-- ROCLIC
function on_start()
    commands.listen('probe')
    events.add('verified', function() console.info('event handled') end)
    console.info('other ready')
end
-- ROCLIC
function on_command(name)
    if name == 'probe' then
        console.info('probe handled')
        if events.trigger('verified', true) then console.info('event queued') end
    end
end
-- ROCLIC""")
    ]:
        resource = root / name
        resource.mkdir()
        manifest = dict(name=name, script="main.lua", clientScript="client.lua", dependencies=deps)
        (resource / "resource.json").write_text(json.dumps(manifest))
        for side in ("main.lua", "client.lua"):
            (resource / side).write_text(source, encoding="utf8")

def restart_metrics(samples, budgets):
    if len(samples) != 100:
        raise ValueError("Expected 100 completed resource restarts")

    def describe(values):
        if any(type(value) is not int or value <= 0 for value in values):
            raise ValueError("Invalid memory observation")
        return dict(min=min(values), max=max(values), first=values[0], last=values[-1],
                    samples=len(values), delta=values[-1] - values[0])

    resources = {}
    for name in ("base", "leaf"):
        stats = describe([row[name] for row in samples])
        if stats["max"] > budgets[name]["heapKiB"] * 1024:
            raise ValueError(f"{name} exceeded its Lua heap budget")
        resources[name] = stats
    return dict(restart_resource_heap_bytes=resources,
                restart_process_rss_bytes=describe([row["rss"] for row in samples]))


def run(bins, folder):
    extension = ".exe" if os.name == "nt" else ""
    root = folder / "resources"
    write_graph(root)
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1",0))
        port = sock.getsockname()[1]
    config = folder / "server.json"
    limits = dict(heapKiB=512, instructionBlocks=1, cpuUnitsPerTick=0)
    budgets = {"base":limits, "leaf":dict(heapKiB=1024), "other":dict(heapKiB=768,instructionBlocks=4)}
    config.write_text(json.dumps(dict(port=port, logLevel="info", host='127.0.0.1', resourceBudgets=budgets,
                                      resourceSettings={'base': {'manual': True}})))
    result = dict(budgets=budgets, config_sha256=hashlib.sha256(config.read_bytes()).hexdigest())
    for side in ("profile","profile-client"):
        command = [bins/("vimp-resource" + extension),side,root,"--ticks","90"]
        plain = subprocess.run(command, capture_output=True, timeout=8, check=True)
        assert not json.loads(plain.stdout)["failures"]
        limited = subprocess.run([*command,"--budgets",config], capture_output=True, timeout=8)
        assert limited.returncode == 1 and limited.stdout, limited.stderr
        report = json.loads(limited.stdout)
        rows = {r["name"]:r for r in report["resources"]}
        assert {r["name"] for r in report["failures"]} == {"base","leaf"}, report
        assert "execution budget" in rows["base"]["failure"] and rows["base"]["ticks"]==60
        assert rows["base"]["budget"] == limits and rows["leaf"]["failure"]=="Dependency stopped"
        assert rows["other"]["active"] and rows["other"]["ticks"]==90
        result[side] = report

    database = folder / "state.sqlite"
    lease = folder / "lease"
    lease.touch()
    log = folder / "server.log"
    cmd = [bins/("vimp-server" + extension),"--config",config,"--world","empty","--resources",root,
           "--resource-db",database,"--supervisor-lease",lease,"--panel-control","1"]
    write_contention_probe(root)
    subprocess.run([*cmd,"--run-for-ms","350"],capture_output=True,timeout=6,check=True)
    # ROCLIC
    os.utime(lease)
    with closing(sqlite3.connect(database)) as writer:
        writer.execute("INSERT INTO resource_values VALUES ('contention','balance',7.0)")
        writer.commit()
        writer.execute("BEGIN IMMEDIATE")
        with log.open("wb") as out:
            proc = subprocess.Popen(cmd, stdout=out, stderr=subprocess.STDOUT)
        frames = []
        samples = []
        def observe(predicate):
            end = time.monotonic() + 7
            while time.monotonic() < end and proc.poll() is None:
                os.utime(lease)
                try:
                    frame = json.loads((folder/"panel.json").read_bytes())
                    states = {r["name"]:r["active"] for r in frame["resources"]}
                    if predicate(frame,states):
                        frames.append(dict(sequence=frame["sequence"],accepted=frame["accepted"],active=states))
                        return frame
                except (OSError,json.JSONDecodeError):
                    pass
                time.sleep(.03)
            raise RuntimeError((frames,log.read_text(errors="replace")[-2000:]))
        def command(seq,action,name,accepted=True):
            pending = folder/"request.pending"
            body = dict(action=action, sequence=seq)
            if action == "command":
                body.update(name=name, argument="")
            else:
                body["resource"] = name
            pending.write_text(json.dumps(body))
            end = time.monotonic() + 1
            while True:
                try:
                    pending.replace(folder/"request.json")
                    break
                except PermissionError:
                    if time.monotonic() >= end:
                        raise
                    time.sleep(.02)
            return observe(lambda f,s:f["sequence"]==seq and f["accepted"]==accepted)
        def stopped(f,s):
            return not s["base"] and not s["leaf"] and s["other"] and s["contention"]
        try:
            observe(lambda f,s:len(s)==4 and all(s.values()))
            for seq in range(1, 101):
                frame = command(seq,"restart","base")
                assert all(frames[-1]["active"].values())
                heaps = {row["name"]: row["heap_bytes"] for row in frame["resources"]
                         if row["name"] in ("base", "leaf")}
                samples.append(dict(heaps, rss=usage(proc)[0]))
            result.update(restart_metrics(samples, budgets))
            # A single resource can exceed its limit while the combined heap still fits.
            invalid = [*samples[:-1], dict(samples[-1], base=limits["heapKiB"] * 1024 + 1, leaf=1)]
            try:
                restart_metrics(invalid, budgets)
            except ValueError as error:
                assert "base exceeded" in str(error)
            else:
                raise AssertionError("Per-resource heap violation went unnoticed")
            restart_heaps = [row["base"] + row["leaf"] for row in samples]
            assert len(restart_heaps) == 100 and min(restart_heaps) > 0
            assert max(restart_heaps) <= sum(budgets[name]["heapKiB"] for name in ("base","leaf")) * 1024
            command(101,"command","base:trip")
            observe(stopped)
            command(102,"command","other:probe")
            command(103,"start","leaf",False)
            command(104,"start","base")
            command(105,"start","leaf")
            assert all(frames[-1]["active"].values())
            command(106,"command","base:trip")
            observe(stopped)
            command(107,"command","other:probe")
            deadline = time.monotonic() + 5
            while True:
                trace = log.read_text(errors="replace")
                if ("ticks advanced while four writes were blocked" in trace
                        and trace.count("[RESOURCE:other] event handled") == 2):
                    break
                os.utime(lease)
                assert proc.poll() is None and time.monotonic() < deadline, log.read_text(errors="replace")
                time.sleep(.02)
            lease.unlink()
            assert proc.wait(timeout=5)==0
        finally:
            if proc.poll() is None:
                proc.kill()
                proc.wait(timeout=5)
        trace = log.read_text(errors="replace")
        assert trace.count("[RESOURCE:base] provider ready")==102, trace
        assert trace.count("[RESOURCE:leaf] leaf ready")==102, trace
        assert trace.count("[RESOURCE:other] other ready")==1, trace
        assert trace.count("[RESOURCE:other] probe handled")==2, trace
        assert trace.count("[RESOURCE:other] event queued")==2, trace
        assert trace.count("[RESOURCE:other] event handled")==2, trace
        assert trace.count("execution budget")==2 and trace.count("Dependency stopped")==2, trace
        assert trace.count("ticks advanced while four writes were blocked")==1, trace
        assert writer.in_transaction
        writer.rollback()
        assert writer.execute("SELECT value FROM resource_values WHERE resource='contention' AND key='balance'").fetchone()==(7,)
        assert writer.execute("PRAGMA integrity_check").fetchone()==("ok",)
    assert hashlib.sha256(config.read_bytes()).hexdigest()==result["config_sha256"]
    result.update(frames=frames, busy_writes=4, stored_balance=7, integrity="ok", provider_starts=102,
                  restart_heap_bytes=dict(min=min(restart_heaps), max=max(restart_heaps),
                                          first=restart_heaps[0], last=restart_heaps[-1]),
                  consumer_starts=102, other_starts=1, budget_stops=2, dependency_stops=2)
    return result

if __name__=="__main__":
    if not __debug__:
        raise RuntimeError("Assertions required")
    parser=argparse.ArgumentParser()
    parser.add_argument("--bin-dir",type=Path,required=True)
    args=parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="vimp-lua-matrix-") as directory:
        print(json.dumps(run(args.bin_dir.resolve(),Path(directory)),indent=2))
# ROCLIC
