# ROCLIC
"""Keep a SQLite writer lock across a real client disconnect."""
from contextlib import closing
import json
import os
import sqlite3
import subprocess


def check_disconnect(folder, run, database, bin_dir):
    root = folder / "disconnect"
    resource = root / "visits"
    resource.mkdir(parents=True)
    (resource / "resource.json").write_text(json.dumps({
        "name": "visits", "script": "main.lua", "serverPermissions": ["storage"]
    }), encoding="utf-8")
    (resource / "main.lua").write_text("""
local session, left, lookup
local outstanding, failed = 0, 0
function on_start()
    lookup = storage.get("score")
end
function on_player_joined(id, name)
    if name == "TestVisit" then session = id end
end
function on_tick()
    if session and not left then
        while outstanding < 4 do
            if not storage.put("score", 100) then return end
            outstanding = outstanding + 1
        end
    end
end
function on_player_left(id, name)
    if session == id and outstanding > 0 and failed > 0 then left = true end
end
function on_storage_result(id, status, value, fault)
    if id == lookup then
        if status == "ok" and value == 7 then
            if left then console.info("previous score intact")
            else console.info("ready for visit") end
        end
    elseif status == "error" and fault == "busy" then
        failed = failed + 1
        outstanding = outstanding - 1
        if left and outstanding == 0 then lookup = storage.get("score") end
    end
end
""", encoding="utf-8")

    # ROCLIC
    client = bin_dir / ("vimp-client.exe" if os.name == "nt" else "vimp-client")
    with closing(sqlite3.connect(database)) as db:
        with db:
            db.execute("INSERT INTO resource_values VALUES ('visits', 'score', 7.0)")

        def visit(port):
            db.execute("BEGIN IMMEDIATE")
            output = subprocess.run([client, "--host", "127.0.0.1", "--port", str(port),
                                     "--name", "TestVisit", "--run-for-ms", "1200"],
                                    capture_output=True, timeout=6, check=True)
            assert b"Disconnected cleanly" in output.stdout, output

        run(["[RESOURCE:visits] previous score intact"], root, visit=visit)
        db.rollback()
        assert db.execute("SELECT value FROM resource_values WHERE resource='visits' "
                          "AND key='score'").fetchall() == [(7,)]
    print("Pending writes across disconnect returned busy and preserved score")
# ROCLIC
