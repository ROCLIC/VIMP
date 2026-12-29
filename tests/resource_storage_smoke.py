# ROCLIC
"""Exercise persisted Lua values through two actual dedicated server runs."""
import argparse
from contextlib import closing
import json
import os
from pathlib import Path
import socket
import struct
import sqlite3
import subprocess
import sys
import tempfile
import time

from load_smoke import stop
from profile_smoke import check_profiles
from storage_disconnect import check_disconnect
from storage_recovery import check_recovery


def write_resource(root, name, lua_value, expected):
    resource = root / name
    resource.mkdir()
    (resource / "resource.json").write_text(
        json.dumps({"name": name, "script": "main.lua"}), encoding="utf-8"
    )
    (resource / "main.lua").write_text(
        f"""
local lookup, saved, erased
function on_start()
    lookup = storage.get("balance")
end
function on_storage_result(id, status, value)
    if id == lookup then
        if status == "missing" then
            saved = storage.put("balance", {lua_value})
            storage.put("temporary", true)
            erased = storage.erase("temporary")
        elseif status == "ok" and value == {expected} then
            console.info("recovered")
        end
    elseif id == saved and status == "stored" then
        console.info("stored")
    elseif id == erased and status == "removed" then
        console.info("removed")
    end
end
""",
        encoding="utf-8",
    )


# ROCLIC
def write_contention_probe(root):
    resource = root / "contention"
    resource.mkdir()
    (resource / "resource.json").write_text(
        json.dumps({"name": "contention", "script": "main.lua"}), encoding="utf-8"
    )
    (resource / "main.lua").write_text(
        """
local lookup
local writes = {}
local failures = 0
local ticks, submitted = 0, 0
function on_start()
    lookup = storage.get("balance")
end
function on_tick()
    ticks = ticks + 1
end
function on_storage_result(id, status, value, diagnostic)
    if id == lookup and status == "ok" and value == 7 and diagnostic == nil then
        submitted = ticks
        for i = 1, 4 do
            writes[storage.put("balance", 9)] = true
        end
    elseif writes[id] and status == "error" and diagnostic == "busy" and value == nil then
        writes[id] = nil
        failures = failures + 1
        if failures == 4 and ticks >= submitted + 3 then
            console.info("ticks advanced while four writes were blocked")
        end
    end
end
""",
        encoding="utf-8",
    )


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", type=Path, required=True)
    parser.add_argument("--reference-bin-dir", type=Path,
                        help="Write with an earlier distribution and reopen the restored copy with both builds")
    args = parser.parse_args()
    server = args.bin_dir / ("vimp-server.exe" if os.name == "nt" else "vimp-server")
    writer_server = server
    if args.reference_bin_dir:
        writer_server = args.reference_bin_dir / server.name
        if writer_server.samefile(server) or writer_server.read_bytes() == server.read_bytes():
            parser.error("Use a distinct reference server binary")
    with tempfile.TemporaryDirectory(prefix="vimp-store-") as directory:
        folder = Path(directory)
        resources = folder / "resources"
        resources.mkdir()
        write_resource(resources, "ledger", "14.25", "14.25")
        write_resource(resources, "warehouse", '"stock\0data"', '"stock\0data"')
        config = folder / "server.json"
        database = folder / "resource data.sqlite"

        def run(markers, resources_path=resources, *, profile=False, visit=None, executable=server):
            with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
                probe.bind(("127.0.0.1", 0))
                port = probe.getsockname()[1]
            config.write_text(json.dumps({"port": port, "logLevel": "info"}), encoding="utf-8")
            lease, log = folder / "supervisor.lease", folder / "server.log"
            lease.touch()
            command = [executable, "--config", config, "--world", "empty", "--resources",
                       resources_path, "--resource-db", database, "--supervisor-lease", lease]
            if profile:
                command += ["--tick-profile", "1"]
            with log.open("wb") as output:
                process = subprocess.Popen(command, stdout=output, stderr=subprocess.STDOUT)
            try:
                deadline = time.monotonic() + 6
                ready_at = None
                while True:
                    now = time.monotonic()
                    text = log.read_text(encoding="utf-8", errors="replace")
                    assert process.poll() is None and now < deadline, text
                    if ready_at is None and "Waiting for connections" in text:
                        ready_at = now
                    if visit and "[RESOURCE:visits] ready for visit" in text:
                        visit(port)
                        visit = None
                    if (all(marker in text for marker in markers) and
                            (not profile or (ready_at is not None and now - ready_at >= 1.2))):
                        break
                    time.sleep(0.025)
                lease.unlink()
                assert process.wait(timeout=4) == 0, log.read_text(encoding="utf-8")
                return log.read_text(encoding="utf-8")
            finally:
                stop(process)
                lease.unlink(missing_ok=True)

        run([f"[RESOURCE:{name}] {event}"
             for name in ("ledger", "warehouse") for event in ("stored", "removed")], executable=writer_server)
        with closing(sqlite3.connect(database)) as connection:
            rows = connection.execute(
                "SELECT resource, key, value FROM resource_values ORDER BY resource, key"
            ).fetchall()
        assert rows == [("ledger", "balance", 14.25),
                        ("warehouse", "balance", b"stock\x00data")], rows
        run([f"[RESOURCE:{name}] recovered" for name in ("ledger", "warehouse")])

        tool = Path(__file__).resolve().parents[1] / "scripts" / "resource_backup.py"
        portable = folder / "migration.vimp"
        export = [sys.executable, tool, "export", "sqlite", portable, "--database", database]
        snapshot = folder / "online.sqlite"
        backup = [sys.executable, tool, "backup", "sqlite", snapshot, "--database", database]
        with closing(sqlite3.connect(database)) as writer:
            writer.execute("BEGIN IMMEDIATE")
            writer.execute("UPDATE resource_values SET value=0.0 WHERE resource='ledger'")
            subprocess.run(backup, check=True, timeout=8)
            subprocess.run(export, check=True, timeout=8)
            from runpy import run_path
            load_snapshot = run_path(str(tool))["load_snapshot"]
            assert load_snapshot(portable) == [
                ["ledger", "balance", "d" + struct.pack(">d", 14.25).hex()],
                ["warehouse", "balance", "s" + b"stock\x00data".hex()],
            ]
            assert writer.in_transaction
            with closing(sqlite3.connect(snapshot)) as saved:
                assert saved.execute("SELECT resource,key,value FROM resource_values "
                                     "ORDER BY resource,key").fetchall() == rows
                assert saved.execute("PRAGMA integrity_check").fetchall() == [("ok",)]
            writer.rollback()
        before = portable.read_bytes()
        assert subprocess.run(export, capture_output=True, timeout=8).returncode != 0
        assert portable.read_bytes() == before
        original = snapshot.read_bytes()
        assert subprocess.run(backup, capture_output=True, timeout=8).returncode != 0
        assert snapshot.read_bytes() == original

        restored = folder / "restored.sqlite"
        restore = [sys.executable, tool, "restore", "sqlite", snapshot, "--database", restored]
        subprocess.run(restore, check=True, timeout=8)
        assert subprocess.run(restore, capture_output=True, timeout=8).returncode != 0
        damaged = folder / "damaged.sqlite"
        damaged.write_bytes(original[:100])
        denied = folder / "denied.sqlite"
        assert subprocess.run([sys.executable, tool, "restore", "sqlite", damaged,
                               "--database", denied], capture_output=True, timeout=8).returncode != 0
        assert not denied.exists()
        assert subprocess.run([sys.executable, tool, "export", "sqlite", denied,
                               "--database", damaged], capture_output=True, timeout=8).returncode != 0
        assert not denied.exists()
        live = database
        database = restored
        run([f"[RESOURCE:{name}] recovered" for name in ("ledger", "warehouse")])
        if args.reference_bin_dir:
            run([f"[RESOURCE:{name}] recovered" for name in ("ledger", "warehouse")],
                executable=writer_server)
        with closing(sqlite3.connect(restored)) as checked:
            assert checked.execute("PRAGMA integrity_check").fetchone() == ("ok",)
            assert checked.execute("SELECT resource,key,value FROM resource_values "
                                   "ORDER BY resource,key").fetchall() == rows
        database = live

        probe_resources = folder / "probe-resources"
        probe_resources.mkdir()
        write_contention_probe(probe_resources)
        with closing(sqlite3.connect(database)) as connection:
            with connection:
                connection.execute(
                    "INSERT INTO resource_values VALUES ('contention', 'balance', 7.0)"
                )
            connection.execute("BEGIN IMMEDIATE")
            marker = "[RESOURCE:contention] ticks advanced while four writes were blocked"
            contended = run([marker], probe_resources, profile=True)
            prefix = "VIMP_TICK_PROFILE "
            profile = next(json.loads(line[len(prefix):]) for line in contended.splitlines()
                           if line.startswith(prefix))
            assert profile["sample_ticks"] >= 30, profile
            assert profile["period_ns"] < 50_000_000, profile
            assert profile["work_ns"]["p95"] < profile["period_ns"], profile
            assert connection.execute(
                "SELECT value FROM resource_values WHERE resource = 'contention' AND key = 'balance'"
            ).fetchone() == (7,), contended
        check_profiles(folder, run)
        check_disconnect(folder, run, database, args.bin_dir)
        check_recovery(database, run)
    print("SQLite persisted and restored isolated Lua resource values after a restart")
    print("Dedicated ticks continued while a separate process held the SQLite write lock")


if __name__ == "__main__":
    main()
# ROCLIC
