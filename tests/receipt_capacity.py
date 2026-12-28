# ROCLIC
"""Measure a candidate receipt table in a disposable SQLite database. No runtime migration."""
import argparse
from contextlib import closing
import hashlib
import json
import os
from pathlib import Path
import sqlite3
import subprocess
import sys
import tempfile

from roleplay_smoke import launch

BACKUP = Path(__file__).resolve().parents[1] / "scripts/resource_backup.py"
INSERT = "INSERT INTO trial_receipts VALUES (?,?,?,?,?,?,?)"
WALLETS = "SELECT key,value FROM resource_values WHERE resource='rp' AND key IN ('wallet_20','wallet_21') ORDER BY key"
SCHEMA = """
CREATE TABLE trial_policy(
    scope TEXT PRIMARY KEY, used INTEGER NOT NULL, quota INTEGER NOT NULL,
    CHECK(used BETWEEN 0 AND quota)
) WITHOUT ROWID;
INSERT INTO trial_policy VALUES ('community-0',0,1),('community-1',0,2);
CREATE TABLE trial_receipts(
    scope TEXT NOT NULL, seller INTEGER NOT NULL, seq INTEGER NOT NULL, buyer INTEGER NOT NULL,
    item TEXT NOT NULL, price INTEGER NOT NULL, recorded INTEGER NOT NULL,
    PRIMARY KEY(scope,seller,seq)
) WITHOUT ROWID;
CREATE INDEX trial_buyer ON trial_receipts(scope,buyer,recorded);
CREATE TRIGGER trial_account BEFORE INSERT ON trial_receipts BEGIN
    UPDATE trial_policy SET used=used+1 WHERE scope=NEW.scope AND used<quota;
    SELECT CASE WHEN changes()!=1 THEN RAISE(ABORT,'receipt quota') END;
END;
"""


def row(scope, seq):
    return (scope, 20, seq, 21, "water", 175, 1800000000 + seq)


def counts(db):
    usage = dict(db.execute("SELECT scope,used FROM trial_policy"))
    assert usage == dict(db.execute("SELECT scope,count(*) FROM trial_receipts GROUP BY scope"))
    return usage


def fingerprint(db):
    digest = hashlib.sha256()
    for record in db.execute("SELECT * FROM trial_receipts ORDER BY scope,seller,seq"):
        digest.update(json.dumps(record).encode("ascii") + b"\n")
    return digest.hexdigest()


def rejected(db, attempted, reason):
    before = db.execute(WALLETS).fetchall()
    assert len(before) == 2
    usage = counts(db)
    try:
        with db:
            db.execute("UPDATE resource_values SET value=? WHERE resource='rp' AND key IN ('wallet_20','wallet_21')",
                       (b"rollback-fixture",))
            db.execute(INSERT, attempted)
    except sqlite3.IntegrityError as error:
        assert reason in str(error), error
    else:
        raise AssertionError("Unexpected receipt acceptance")
    assert db.execute(WALLETS).fetchall() == before
    assert counts(db) == usage


def migrate_trial(db, records):
    """Replay one batch from a synthetic archive without charging wallets or quotas twice."""
    with db:
        db.execute("BEGIN IMMEDIATE")
        for record in records:
            current = db.execute("SELECT * FROM trial_receipts WHERE scope=? AND seller=? AND seq=?",
                                 record[:3]).fetchone()
            if current is None:
                db.execute(INSERT, record)
            elif current != record:
                raise ValueError("Conflicting receipt")


def initial_batch():
    return [row(scope, 1) for scope in ("community-0", "community-1")]


def interrupted_batch(db):
    # Make the worker exit without unwinding the partially applied transaction.
    def records():
        yield initial_batch()[0]
        assert db.execute("SELECT count(*) FROM trial_receipts").fetchone() == (1,)
        os._exit(37)

    migrate_trial(db, records())


def measure(db):
    db.execute("PRAGMA trusted_schema=OFF")
    assert db.execute("PRAGMA max_page_count=1024").fetchone()[0] == 1024
    page_size = db.execute("PRAGMA page_size").fetchone()[0]
    samples = []

    def record(rows):
        pages = db.execute("PRAGMA page_count").fetchone()[0]
        samples.append(dict(rows=rows, pages=pages, total_bytes=pages * page_size))

    record(0)
    db.executescript(SCHEMA)
    wallets = db.execute(WALLETS).fetchall()
    path = db.execute("PRAGMA database_list").fetchone()[2]
    worker = subprocess.run([sys.executable, "-B", "-c",
                             "import receipt_capacity as m, sys; "
                             "m.interrupted_batch(m.sqlite3.connect(sys.argv[1]))", path],
                            cwd=Path(__file__).resolve().parent, timeout=15)
    assert worker.returncode == 37
    assert db.execute("SELECT count(*) FROM trial_receipts").fetchone() == (0,)
    assert db.execute("SELECT sum(used) FROM trial_policy").fetchone() == (0,)
    migrate_trial(db, initial_batch())
    migrate_trial(db, initial_batch())
    assert counts(db) == {"community-0": 1, "community-1": 1}
    before = fingerprint(db)
    try:
        migrate_trial(db, [row("community-1", 2), (*initial_batch()[0][:-2], 176, 1800000001)])
    except ValueError as error:
        assert str(error) == "Conflicting receipt"
    else:
        raise AssertionError("Receipt conflict ignored")
    assert fingerprint(db) == before and db.execute(WALLETS).fetchall() == wallets
    assert counts(db) == {"community-0": 1, "community-1": 1}
    rejected(db, row("community-0", 2), "receipt quota")
    rejected(db, row("unconfigured", 1), "receipt quota")
    rejected(db, row("community-1", 1), "UNIQUE")
    with db:
        db.execute(INSERT, row("community-1", 2))
    assert counts(db) == {"community-0": 1, "community-1": 2}

    # ROCLIC
    with db:
        db.execute("UPDATE trial_policy SET quota=65536")
        db.execute(INSERT, row("community-0", 2))
    previous = 4
    refused = None
    for target in (512, 2048, 8192, 16384, 32768, 65536, 131072):
        try:
            with db:
                db.executemany(INSERT, (row("community-" + str(i % 2), 1 + i // 2)
                                        for i in range(previous, target)))
        except sqlite3.OperationalError as error:
            full = (error.sqlite_errorcode == sqlite3.SQLITE_FULL if hasattr(error, "sqlite_errorcode")
                    else str(error) == "database or disk is full")
            if not full:
                raise
            refused = target
            break
        previous = target
        record(target)
    assert previous >= 2048
    assert counts(db) == {"community-0": previous // 2, "community-1": previous // 2}
    return dict(samples=samples, page_bytes=page_size, first_failed_batch_target=refused,
                restored_rows=previous, sha256=fingerprint(db), sqlite=sqlite3.sqlite_version)


def check(server, root):
    launch(server, root, "inventory 20 add water 2", "[RESOURCE:rp] rp stored 0 0 2 0 0 0 0")
    launch(server, root, "economy 21 credit 500", "[RESOURCE:rp] rp stored 500 0 0 0 0 1 500")
    source = root / "profiles.sqlite"
    with closing(sqlite3.connect(source)) as db:
        report = measure(db)
        wallets = db.execute(WALLETS).fetchall()
    copy, restored = root / "snapshot", root / "restored/profiles.sqlite"
    restored.parent.mkdir()
    for action, database in (("backup", source), ("restore", restored)):
        subprocess.run([sys.executable, "-B", BACKUP, action, "sqlite", copy, "--database", database],
                       check=True, timeout=35, stdout=subprocess.DEVNULL)
    launch(server, restored.parent, "inventory 20 get", "[RESOURCE:rp] rp read 0 0 2 0 0 0 0")
    launch(server, restored.parent, "inventory 21 get", "[RESOURCE:rp] rp read 500 0 0 0 0 1 500")
    with closing(sqlite3.connect(restored)) as db:
        migrate_trial(db, initial_batch())
        assert db.execute(WALLETS).fetchall() == wallets
        assert fingerprint(db) == report["sha256"]
        assert sum(counts(db).values()) == report["restored_rows"]
        assert db.execute("PRAGMA integrity_check").fetchall() == [("ok",)]
    return report


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("Assertions required")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bin-dir", type=Path, required=True)
    args = parser.parse_args()
    binary = args.bin_dir.resolve() / ("vimp-server.exe" if os.name == "nt" else "vimp-server")
    with tempfile.TemporaryDirectory(prefix="vimp-receipt-capacity-") as directory:
        print(json.dumps(check(binary, Path(directory)), sort_keys=True))
# ROCLIC
