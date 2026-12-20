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
    query = f"SELECT resource,item,payload FROM {table} ORDER BY resource,item;"
    with tempfile.TemporaryFile() as output:
        subprocess.run(remote_command(engine), input=query.encode(), stdout=output, check=True, timeout=30)
        if output.tell() > 16 * 1024 * 1024:
            raise ValueError("Snapshot too large")
        output.seek(0)
        records = [line.decode("ascii").rstrip("\r\n").split("\t") for line in output]
    validate_remote(records)
    body = json.dumps(records, separators=(",", ":")).encode("ascii")
    with destination.open("xb") as stream:
        stream.write(b"VIMP1 " + hashlib.sha256(body).hexdigest().encode() + b"\n" + body)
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
    parser.add_argument("action", choices=["backup"])
    parser.add_argument("engine", choices=["sqlite", "postgresql", "mysql", "mariadb"])
    parser.add_argument("path", type=Path)
    parser.add_argument("--database", type=Path)
    args = parser.parse_args()
    if bool(args.database) != (args.engine == "sqlite"):
        parser.error("Use --database only for SQLite, where it is required")
    if args.engine == "sqlite":
        count = publish(args.path, lambda output: sqlite_copy(args.database, output))
    else:
        count = publish(args.path, lambda output: remote_snapshot(args.engine, output))
    print(f"VIMP {args.action}: {count} values")


if __name__ == "__main__":
    main()
# ROCLIC
