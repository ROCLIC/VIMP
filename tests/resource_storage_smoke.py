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

        def run():
            with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
                probe.bind(("127.0.0.1", 0))
                port = probe.getsockname()[1]
            config.write_text(json.dumps({"port": port, "logLevel": "info"}), encoding="utf-8")
            result = subprocess.run(
                [server, "--config", config, "--world", "empty", "--resources", resources,
                 "--resource-db", database, "--run-for-ms", "1200"],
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
    print("SQLite persisted and restored isolated Lua resource values after a restart")


if __name__ == "__main__":
    main()
# ROCLIC
