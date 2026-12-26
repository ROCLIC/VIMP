# ROCLIC
"""Create or restore an offline directory image without copying authentication material."""
import argparse
from contextlib import closing
import hashlib
import json
import os
from pathlib import Path
import sqlite3
from tempfile import TemporaryDirectory

from directory_store import DirectoryStore
from operator_auth import OperatorAuth
from panel_roles import Access
from player_auth import PlayerAuth
from private_file import create_private


FORMAT = 0x56494D50
VERSION = 1
# The order allows foreign keys to remain enabled throughout the import.
COLUMNS = {
    "servers": "id,name,host,port,listed,language,category,tags,region,revision",
    "operators": "name",
    "operator_roles": "name,role",
    "operator_rules": "name,capability,allowed",
    "player_accounts": "name",
    "player_profiles": "account,name,mode",
    "panel_thresholds": "scope,percent",
    "restricted_servers": "scope",
    "player_allowlist": "scope,player",
    "player_bans": "scope,player,expires",
    "panel_audit": "seq,recorded_at,operator,action,scope,result,detail",
    "security_events": "minute,event,actor,last_at,occurrences",
    "directory_activity": "seq,recorded_at,operator,action,target",
}
OMIT = {"catalog_revision", "player_grants", "player_sessions", "operator_sessions", "panel_reads"}
REQUIRED = set(COLUMNS) - {"operators", "operator_roles", "operator_rules", "player_accounts", "player_profiles"}


def checksum(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def check(db):
    if db.execute("PRAGMA quick_check(1)").fetchone() != ("ok",):
        raise ValueError("Directory integrity check failed")
    if db.execute("PRAGMA foreign_key_check").fetchone():
        raise ValueError("Directory contains invalid references")
    tables = {row[0] for row in db.execute("SELECT name FROM sqlite_master WHERE type='table'")}
    if not REQUIRED <= tables or tables - set(COLUMNS) - OMIT:
        raise ValueError("Unrecognized directory schema")
    if ("operators" in tables) != ("operator_roles" in tables) or (
            ("player_accounts" in tables) != ("player_profiles" in tables)):
        raise ValueError("Incomplete account schema")
    if "operators" in tables and (db.execute(
            "SELECT name FROM operators EXCEPT SELECT name FROM operator_roles").fetchone()):
        raise ValueError("Missing operator role")
    return tables


def open_source(path, recovery=False):
    uri = path.resolve(strict=True).as_uri() + "?mode=ro"
    db = sqlite3.connect(uri + ("&immutable=1" if recovery else ""), uri=True, timeout=2)
    db.execute("PRAGMA trusted_schema=OFF")
    db.execute("PRAGMA query_only=ON")
    db.execute("BEGIN")
    return db


def require_image(path, expected):
    if any(os.path.lexists(str(path) + suffix) for suffix in ("-wal", "-shm", "-journal")):
        raise ValueError("Expected a standalone backup")
    digest = checksum(path)
    if digest != expected.lower():
        raise ValueError("Backup SHA-256 mismatch")
    with closing(open_source(path, True)) as db:
        if (db.execute("PRAGMA application_id").fetchone()[0] != FORMAT or
                db.execute("PRAGMA user_version").fetchone()[0] != VERSION):
            raise ValueError("Unsupported backup format")
        if check(db) != set(COLUMNS) | OMIT:
            raise ValueError("Incomplete directory image")
        for table in OMIT - {"catalog_revision"}:
            if db.execute(f"SELECT 1 FROM {table} LIMIT 1").fetchone():
                raise ValueError("Unexpected temporary data")
        for table in ("operators", "player_accounts"):
            if db.execute(f"SELECT 1 FROM {table} WHERE length(verifier)<>0 LIMIT 1").fetchone():
                raise ValueError("Unexpected login data")
        if db.execute("SELECT 1 FROM servers WHERE expires<>0 OR players<>0 OR capacity<>0 "
                      "OR last_seen<>0 OR access_digest IS NOT NULL LIMIT 1").fetchone():
            raise ValueError("Unexpected presence data")
        return {"sha256": digest, "format": VERSION, "rows": {
            table: db.execute(f"SELECT count(*) FROM {table}").fetchone()[0] for table in COLUMNS}}


# ROCLIC
def transfer(source, target, expected=None):
    recovery = expected is not None
    target = Path(target)
    source = Path(source)
    if any(os.path.lexists(str(target) + suffix) for suffix in ("", "-wal", "-shm", "-journal")):
        raise FileExistsError("Destination or its SQLite sidecar already exists")
    if recovery:
        require_image(source, expected)
    with TemporaryDirectory(dir=target.parent, prefix=".vimp-recovery-") as work:
        staged = Path(work) / "directory.sqlite"
        os.close(create_private(staged))
        store = DirectoryStore(staged)
        OperatorAuth(store)
        Access(store)
        PlayerAuth(store)
        with closing(open_source(source, recovery)) as src, closing(sqlite3.connect(staged)) as dest, dest:
            if not recovery and (src.execute("PRAGMA user_version").fetchone()[0] or
                                 src.execute("PRAGMA application_id").fetchone()[0]):
                raise ValueError("Expected a live VIMP directory")
            tables = check(src)
            for table in tables:
                # A newer schema needs an explicit decision about every new field.
                def fields(connection):
                    return {row[1] for row in connection.execute(f"PRAGMA table_xinfo({table})")}
                if fields(src) != fields(dest):
                    raise ValueError("Unexpected directory columns")
            dest.execute("PRAGMA foreign_keys=ON")
            if dest.execute("PRAGMA journal_mode=DELETE").fetchone()[0] != "delete":
                raise ValueError("Failed to create standalone image")
            dest.execute("BEGIN IMMEDIATE")
            for table, columns in COLUMNS.items():
                if table not in tables:
                    continue
                rows = src.execute(f"SELECT {columns} FROM {table}")
                values = ",".join("?" for _ in columns.split(","))
                if table == "servers":
                    columns += ",token_digest"
                    values += ",randomblob(32)"
                elif table in ("operators", "player_accounts"):
                    columns += ",salt,verifier"
                    values += ",randomblob(16),zeroblob(0)"
                dest.executemany(f"INSERT INTO {table} ({columns}) VALUES ({values})", rows)
            if recovery:
                DirectoryStore._record(dest, "cli", "restore", "@directory")
            else:
                dest.execute(f"PRAGMA application_id={FORMAT}")
                dest.execute(f"PRAGMA user_version={VERSION}")
            check(dest)
        if recovery:
            if checksum(source) != expected.lower():
                raise ValueError("Backup changed during recovery")
            report = {"restored": True, "online": False, "credentials_reset": True}
        else:
            report = require_image(staged, checksum(staged))
        # Both names are on the same volume. Never replace an existing database.
        os.link(staged, target)
        return report


def main():
    parser = argparse.ArgumentParser()
    commands = parser.add_subparsers(dest="operation", required=True)
    for action in ("backup", "verify", "restore"):
        command = commands.add_parser(action)
        command.add_argument("source", type=Path)
        if action != "verify":
            command.add_argument("target", type=Path)
        if action != "backup":
            command.add_argument("--sha256", required=True)
    args = parser.parse_args()
    try:
        if args.operation == "verify":
            result = require_image(args.source, args.sha256)
        else:
            result = transfer(args.source, args.target, getattr(args, "sha256", None))
    except (ValueError, OSError, sqlite3.Error) as error:
        parser.exit(1, f"Directory {args.operation} failed ({type(error).__name__}): {error}\n")
    print(json.dumps(result, sort_keys=True))


if __name__ == "__main__":
    main()
# ROCLIC
