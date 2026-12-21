# ROCLIC
"""Interrupt an isolated SQLite writer. VIMP performs the first reopen."""
from contextlib import closing
from pathlib import Path
import sqlite3
import subprocess
import sys


def snapshot(db):
    return (db.execute("SELECT * FROM resource_values ORDER BY resource,key").fetchall(),
            db.execute("SELECT * FROM vimp_resource_revisions ORDER BY resource").fetchall())


# ROCLIC
def check_recovery(database, run):
    with closing(sqlite3.connect(database)) as db:
        expected = snapshot(db)
    writer = """
import os, sqlite3, sys
db = sqlite3.connect(sys.argv[1])
assert db.execute("PRAGMA journal_mode=DELETE").fetchone() == ("delete",)
db.executescript("PRAGMA synchronous=FULL; PRAGMA cache_size=2; PRAGMA cache_spill=ON; BEGIN IMMEDIATE;")
db.execute("UPDATE resource_values SET value=99.0 WHERE resource='ledger'")
db.execute("CREATE TABLE spill(data BLOB)")
for _ in range(64):
    db.execute("INSERT INTO spill VALUES (zeroblob(4096))")
os._exit(73)
"""
    child = subprocess.run([sys.executable, "-c", writer, database], timeout=8)
    assert child.returncode == 73
    journal = Path(str(database) + "-journal")
    assert journal.stat().st_size > 512 and journal.read_bytes()[:8] != bytes(8)
    run(["[RESOURCE:ledger] recovered", "[RESOURCE:warehouse] recovered"])
    with closing(sqlite3.connect(database)) as db:
        assert db.execute("PRAGMA integrity_check").fetchall() == [("ok",)]
        assert db.execute("SELECT name FROM sqlite_master WHERE name='spill'").fetchall() == []
        assert snapshot(db) == expected
    print("Dedicated recovered values and revisions after abrupt SQLite writer exit")
# ROCLIC
