# ROCLIC
"""Exercise persisted Lua values through two actual dedicated server runs."""
import argparse
from contextlib import closing
import json
import os
from pathlib import Path
import socket
import sqlite3
import subprocess
import tempfile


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
function on_storage_result(id, status, value)
    if id == lookup and status == "ok" and value == 7 then
        submitted = ticks
        for i = 1, 4 do
            writes[storage.put("balance", 9)] = true
        end
    elseif writes[id] and status == "error" then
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
    args = parser.parse_args()
    server = args.bin_dir / ("vimp-server.exe" if os.name == "nt" else "vimp-server")
    with tempfile.TemporaryDirectory(prefix="vimp-store-") as directory:
        folder = Path(directory)
        resources = folder / "resources"
        resources.mkdir()
        write_resource(resources, "ledger", "14.25", "14.25")
        write_resource(resources, "warehouse", '"stock\0data"', '"stock\0data"')
        config = folder / "server.json"
        database = folder / "resource data.sqlite"

        def run(resources_path=resources, *extra):
            with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
                probe.bind(("127.0.0.1", 0))
                port = probe.getsockname()[1]
            config.write_text(json.dumps({"port": port, "logLevel": "info"}), encoding="utf-8")
            result = subprocess.run(
                [server, "--config", config, "--world", "empty", "--resources", resources_path,
                 "--resource-db", database, "--run-for-ms", "1200", *extra],
                capture_output=True, text=True, timeout=9,
            )
            assert result.returncode == 0, result.stdout + result.stderr
            return result.stdout

        initial = run()
        for name in ("ledger", "warehouse"):
            assert f"[RESOURCE:{name}] stored" in initial, initial
            assert f"[RESOURCE:{name}] removed" in initial, initial
        with closing(sqlite3.connect(database)) as connection:
            rows = connection.execute(
                "SELECT resource, key, value FROM resource_values ORDER BY resource, key"
            ).fetchall()
        assert rows == [("ledger", "balance", 14.25),
                        ("warehouse", "balance", b"stock\x00data")], rows
        restarted = run()
        for name in ("ledger", "warehouse"):
            assert f"[RESOURCE:{name}] recovered" in restarted, restarted

        probe_resources = folder / "probe-resources"
        probe_resources.mkdir()
        write_contention_probe(probe_resources)
        with closing(sqlite3.connect(database)) as connection:
            with connection:
                connection.execute(
                    "INSERT INTO resource_values VALUES ('contention', 'balance', 7.0)"
                )
            connection.execute("BEGIN IMMEDIATE")
            contended = run(probe_resources, "--tick-profile", "1")
            marker = "[RESOURCE:contention] ticks advanced while four writes were blocked"
            assert marker in contended, contended
            prefix = "VIMP_TICK_PROFILE "
            profile = next(json.loads(line[len(prefix):]) for line in contended.splitlines()
                           if line.startswith(prefix))
            assert profile["sample_ticks"] >= 30, profile
            assert profile["period_ns"] < 50_000_000, profile
            assert profile["work_ns"]["p95"] < profile["period_ns"], profile
            assert connection.execute(
                "SELECT value FROM resource_values WHERE resource = 'contention' AND key = 'balance'"
            ).fetchone() == (7,), contended
    print("SQLite persisted and restored isolated Lua resource values after a restart")
    print("Dedicated ticks continued while a separate process held the SQLite write lock")


if __name__ == "__main__":
    main()
# ROCLIC
