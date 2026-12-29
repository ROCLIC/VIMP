# ROCLIC
"""Create consistent VIMP resource snapshots without replacing existing files."""
import argparse
from contextlib import closing
import hashlib
import json
import math
import os
from pathlib import Path
import re
import shutil
import sqlite3
import struct
import subprocess
import tempfile
import time


def check_record(resource, key, value):
    if not all(isinstance(s, str) and re.fullmatch(r"[a-z][a-z0-9_-]{0,31}", s)
               for s in (resource, key)):
        raise ValueError("Invalid resource or key")
    if not (type(value) is int and value in (0, 1)
            or isinstance(value, float) and math.isfinite(value)
            or isinstance(value, bytes) and len(value) <= 128):
        raise ValueError("Invalid resource value")


def verify(db):
    db.execute("PRAGMA trusted_schema=OFF")
    if db.execute("PRAGMA integrity_check").fetchall() != [("ok",)]:
        raise ValueError("Database integrity check failed")
    if db.execute("SELECT version FROM vimp_storage_schema WHERE module='resources'").fetchall() != [(1,)]:
        raise ValueError("Unsupported resource schema")
    expected = {"vimp_insert", "vimp_update", "vimp_erase"}
    if {row[0] for row in db.execute("SELECT name FROM sqlite_master WHERE type='trigger' "
                                    "AND tbl_name='resource_values'")} != expected:
        raise ValueError("Missing resource triggers")
    if db.execute("SELECT 1 FROM resource_values v LEFT JOIN vimp_resource_revisions r "
                  "USING(resource) GROUP BY v.resource HAVING count(*)>128 OR "
                  "min(r.revision) IS NULL OR min(r.revision)<1 LIMIT 1").fetchone():
        raise ValueError("Invalid resource revision or quota")
    count = 0
    for record in db.execute("SELECT resource,key,value FROM resource_values"):
        check_record(*record)
        count += 1
    return count


def sqlite_copy(source, destination):
    deadline = time.monotonic() + 30

    def progress(status, remaining, total):
        if time.monotonic() > deadline or total > 1024:
            raise TimeoutError("Snapshot exceeded the time or page budget")

    with closing(sqlite3.connect(source.resolve(strict=True).as_uri() + "?mode=ro", uri=True,
                                 timeout=2)) as live, closing(sqlite3.connect(destination)) as copy:
        live.execute("PRAGMA trusted_schema=OFF")
        live.backup(copy, pages=64, progress=progress, sleep=0.025)
        copy.execute("PRAGMA journal_mode=DELETE")
        return verify(copy)


def remote_command(engine):
    if engine == "postgresql":
        if not os.environ.get("PGDATABASE"):
            raise ValueError("PGDATABASE required")
        return ["psql", "-X", "-w", "-qAt", "-F", "\t", "-v", "ON_ERROR_STOP=1"]
    path = Path(os.environ.get(f"VIMP_{engine.upper()}_FILE", ""))
    if not path.is_absolute() or not path.is_file():
        raise ValueError("An absolute client configuration path is required")
    client = "mariadb" if engine == "mariadb" and shutil.which("mariadb") else "mysql"
    return [client, "--defaults-file=" + str(path),
            "--batch", "--skip-column-names", "--raw"]


# ROCLIC
def validate_remote(records):
    seen = set()
    counts = {}
    for name, key, payload in records:
        if not re.fullmatch(r"b[01]|d[0-9a-f]{16}|s(?:[0-9a-f]{2}){0,128}", payload):
            raise ValueError("Invalid payload")
        if payload[0] == "b":
            value = int(payload[1])
        elif payload[0] == "d":
            value = struct.unpack(">d", bytes.fromhex(payload[1:]))[0]
        else:
            value = bytes.fromhex(payload[1:])
        check_record(name, key, value)
        counts[name] = counts.get(name, 0) + 1
        if (name, key) in seen or counts[name] > 128:
            raise ValueError("Duplicate or over-quota resource")
        seen.add((name, key))


def remote_snapshot(engine, destination):
    table = ("public." if engine == "postgresql" else "") + "vimp_resource_values"
    schema = ("public." if engine == "postgresql" else "") + "vimp_storage_schema"
    version = subprocess.check_output(remote_command(engine), timeout=10, input=(
        f"SELECT version FROM {schema} WHERE module='resources';").encode())
    if version.strip() != b"1":
        raise ValueError("Unsupported resource schema")
    query = f"SELECT resource,item,payload FROM {table} ORDER BY resource,item;"
    with tempfile.TemporaryFile() as output:
        subprocess.run(remote_command(engine), input=query.encode(), stdout=output, check=True, timeout=30)
        if output.tell() > 16 * 1024 * 1024:
            raise ValueError("Snapshot too large")
        output.seek(0)
        records = [line.decode("ascii").rstrip("\r\n").split("\t") for line in output]
    return write_snapshot(records, destination)


def write_snapshot(records, destination):
    validate_remote(records)
    # A database collation must not affect the bytes of a portable archive.
    body = json.dumps(sorted(records), separators=(",", ":")).encode("ascii")
    if len(body) > 32 * 1024 * 1024:
        raise ValueError("Snapshot too large")
    with destination.open("xb") as stream:
        stream.write(b"VIMP1 " + hashlib.sha256(body).hexdigest().encode() + b"\n" + body)
    return len(records)


def sqlite_export(source, destination):
    # Snapshot the live database with the same integrity and page limits as native backups.
    copy = destination.with_name("export.sqlite")
    sqlite_copy(source, copy)
    with closing(sqlite3.connect(copy.resolve(strict=True).as_uri() + "?mode=ro", uri=True)) as db:
        db.execute("PRAGMA trusted_schema=OFF")
        records = []
        for name, key, value in db.execute("SELECT resource,key,value FROM resource_values"):
            check_record(name, key, value)
            if type(value) is int:
                payload = "b" + str(value)
            elif isinstance(value, float):
                payload = "d" + struct.pack(">d", value).hex()
            else:
                payload = "s" + value.hex()
            records.append([name, key, payload])
    return write_snapshot(records, destination)


def load_snapshot(source):
    with source.open("rb") as stream:
        header = stream.readline(80)
        body = stream.read(32 * 1024 * 1024 + 1)
    if len(body) > 32 * 1024 * 1024 or header != (
            b"VIMP1 " + hashlib.sha256(body).hexdigest().encode() + b"\n"):
        raise ValueError("Invalid snapshot checksum or format")
    records = json.loads(body)
    if not isinstance(records, list) or not all(
            isinstance(row, list) and len(row) == 3 and all(type(x) is str for x in row)
            for row in records):
        raise ValueError("Invalid record list")
    validate_remote(records)
    return records


def restore_remote(engine, source):
    records = load_snapshot(source)
    postgres = engine == "postgresql"
    table = ("public." if postgres else "") + "vimp_resource_values"
    column = "varchar" if postgres else "VARBINARY"
    schema = (f"CREATE TABLE {table}(resource {column}(32) NOT NULL, "
              f"item {column}(32) NOT NULL, payload {column}(257) NOT NULL, "
              "PRIMARY KEY(resource,item))" + ("" if postgres else " ENGINE=InnoDB") + ";")
    # DDL is transactional on PostgreSQL. InnoDB starts its DML transaction after DDL.
    metadata = ("public." if postgres else "") + "vimp_storage_schema"
    create_metadata = (f"CREATE TABLE {metadata}(module {column}(32) PRIMARY KEY, version INTEGER NOT NULL)"
                       + ("" if postgres else " ENGINE=InnoDB") + ";")
    statements = (["BEGIN;", schema, create_metadata] if postgres
                  else [schema, create_metadata, "START TRANSACTION;"])
    statements.append(f"INSERT INTO {metadata} VALUES('resources',1);")
    for index in range(0, len(records), 256):
        # validate_remote allows only bounded ASCII identifiers and tagged hex data.
        values = ",".join(f"('{name}','{key}','{payload}')"
                          for name, key, payload in records[index:index + 256])
        statements.append(f"INSERT INTO {table}(resource,item,payload) VALUES {values};")
    statements.append("COMMIT;")
    subprocess.run(remote_command(engine), input="\n".join(statements).encode("ascii"),
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=True, timeout=60)
    with tempfile.TemporaryDirectory() as folder:
        check = Path(folder) / "check.vimp"
        remote_snapshot(engine, check)
        if sorted(records) != sorted(load_snapshot(check)):
            raise ValueError("Restored data differs from snapshot")
    return len(records)


def publish(destination, generate):
    if destination.exists() or destination.is_symlink():
        raise FileExistsError("Expected a new destination")
    with tempfile.TemporaryDirectory(dir=destination.parent, prefix=".vimp-copy-") as folder:
        candidate = Path(folder) / "snapshot"
        count = generate(candidate)
        candidate.chmod(0o600)
        with candidate.open("rb+") as handle:
            os.fsync(handle.fileno())
        os.link(candidate, destination)
        return count


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("action", choices=["backup", "restore", "export"])
    parser.add_argument("engine", choices=["sqlite", "postgresql", "mysql", "mariadb"])
    parser.add_argument("path", type=Path)
    parser.add_argument("--database", type=Path)
    args = parser.parse_args()
    if bool(args.database) != (args.engine == "sqlite"):
        parser.error("Use --database only for SQLite, where it is required")
    if args.action == "export":
        if args.engine != "sqlite":
            parser.error("export converts SQLite resource values to a portable VIMP1 snapshot")
        count = publish(args.path, lambda output: sqlite_export(args.database, output))
    elif args.engine == "sqlite":
        src, dst = (args.database, args.path) if args.action == "backup" else (args.path, args.database)
        count = publish(dst, lambda output: sqlite_copy(src, output))
    elif args.action == "restore":
        count = restore_remote(args.engine, args.path)
    else:
        count = publish(args.path, lambda output: remote_snapshot(args.engine, output))
    print(f"VIMP {args.action}: {count} values")


if __name__ == "__main__":
    main()
# ROCLIC
