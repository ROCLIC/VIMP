# ROCLIC
"""Persistent server enrollment and bounded, authenticated presence updates."""
from contextlib import closing
import hashlib
import ipaddress
import pathlib
import re
import secrets
import sqlite3
import time


MAX_SERVERS = 500
PRESENCE_TTL = 40
SERVER_ID = re.compile(r"[a-z][a-z0-9_-]{0,31}\Z")
SERVER_TOKEN = re.compile(r"[A-Za-z0-9_-]{43}\Z")


class DirectoryConflict(ValueError):
    pass


class DirectoryStore:
    def __init__(self, database):
        self.database = pathlib.Path(database)
        with closing(self.connect()) as database, database:
            database.executescript("""
                PRAGMA journal_mode = WAL;
                CREATE TABLE IF NOT EXISTS servers (
                    id TEXT PRIMARY KEY,
                    name TEXT NOT NULL,
                    host TEXT NOT NULL,
                    port INTEGER NOT NULL,
                    token_digest BLOB NOT NULL UNIQUE,
                    players INTEGER NOT NULL DEFAULT 0,
                    capacity INTEGER NOT NULL DEFAULT 0,
                    expires INTEGER NOT NULL DEFAULT 0,
                    UNIQUE(host, port)
                );
                CREATE TABLE IF NOT EXISTS directory_activity (
                    seq INTEGER PRIMARY KEY,
                    recorded_at INTEGER NOT NULL,
                    operator TEXT NOT NULL,
                    action TEXT NOT NULL,
                    target TEXT NOT NULL
                );
            """)
            database.execute("BEGIN IMMEDIATE")
            columns = {row["name"] for row in database.execute("PRAGMA table_info(servers)")}
            for name, definition in (
                ("listed", "INTEGER NOT NULL DEFAULT 1"),
                ("last_seen", "INTEGER NOT NULL DEFAULT 0"),
                ("revision", "INTEGER NOT NULL DEFAULT 0"),
            ):
                if name not in columns:
                    database.execute(f"ALTER TABLE servers ADD COLUMN {name} {definition}")

    def connect(self):
        database = sqlite3.connect(self.database, timeout=5)
        database.execute("PRAGMA foreign_keys = ON")
        database.row_factory = sqlite3.Row
        return database

    @staticmethod
    def validate_id(server_id):
        if not isinstance(server_id, str) or not SERVER_ID.fullmatch(server_id):
            raise ValueError("Invalid server identifier")

    @staticmethod
    def validate_address(name, host, port):
        if not isinstance(name, str) or not 1 <= len(name) <= 64 or not name.strip() or not name.isprintable():
            raise ValueError("Invalid display name")
        if not isinstance(host, str):
            raise ValueError("Expected a canonical IPv4 address")
        address = ipaddress.IPv4Address(host)
        if str(address) != host or address.is_multicast or address.is_unspecified:
            raise ValueError("Expected a canonical IPv4 address")
        if type(port) is not int or not 1 <= port <= 65535:
            raise ValueError("Invalid server port")

    def enroll(self, server_id, name, host, port, *, operator="cli"):
        self.validate_id(server_id)
        self.validate_address(name, host, port)
        token = secrets.token_urlsafe(32)
        with closing(self.connect()) as database, database:
            database.execute("BEGIN IMMEDIATE")
            if database.execute("SELECT count(*) FROM servers").fetchone()[0] >= MAX_SERVERS:
                raise DirectoryConflict("Directory is at capacity")
            try:
                database.execute(
                    "INSERT INTO servers (id, name, host, port, token_digest) VALUES (?, ?, ?, ?, ?)",
                    (server_id, name, host, port, self.digest(token)),
                )
            except sqlite3.IntegrityError as error:
                raise DirectoryConflict("Server identifier or address already enrolled") from error
            self._record(database, operator, "enroll", server_id)
        return token

    # ROCLIC
    def heartbeat(self, token, players, capacity, online, *, managed_id=None):
        if not isinstance(token, str) or not SERVER_TOKEN.fullmatch(token):
            return False
        if type(players) is not int or type(capacity) is not int or not 0 <= players <= capacity <= 1024:
            raise ValueError("Invalid player count or capacity")
        if type(online) is not bool or capacity == 0:
            raise ValueError("Invalid server status")
        observed = int(time.time())
        expiry = observed + PRESENCE_TTL if online else 0
        with closing(self.connect()) as database, database:
            result = database.execute(
                """UPDATE servers SET players = ?, capacity = ?, expires = ?, last_seen = ?
                   WHERE token_digest = ? AND id != coalesce(?, '')""",
                (players, capacity, expiry, observed, self.digest(token), managed_id),
            )
            return result.rowcount == 1

    def managed_presence(self, server_id, players, capacity, online):
        now = int(time.time())
        with closing(self.connect()) as database, database:
            result = database.execute(
                "UPDATE servers SET players = ?, capacity = ?, expires = ?, last_seen = ? WHERE id = ?",
                (players, capacity, now + PRESENCE_TTL if online else 0, now, server_id),
            )
            return result.rowcount == 1

    def list_servers(self, *, include_offline=False):
        current = int(time.time())
        with closing(self.connect()) as database:
            rows = database.execute(
                """SELECT id, name, host, port, players, capacity, expires > ? AS online
                   FROM servers WHERE ? OR (listed = 1 AND expires > ?) ORDER BY id""",
                (current, include_offline, current),
            )
            return [dict(row, online=bool(row["online"])) for row in rows]

    def overview(self):
        current = int(time.time())
        with closing(self.connect()) as database, database:
            database.execute("BEGIN")
            servers = database.execute(
                """SELECT id, name, host, port, players, capacity, expires > ? AS online,
                          listed, last_seen, revision FROM servers ORDER BY id""",
                (current,),
            )
            entries = [dict(row, online=bool(row["online"]), listed=bool(row["listed"])) for row in servers]
            activity = database.execute(
                """SELECT recorded_at, operator, action, target FROM directory_activity
                   ORDER BY seq DESC LIMIT 40"""
            )
            return {"servers": entries, "activity": [dict(row) for row in activity]}

    def change(self, server_id, revision, *, operator, action, name=None, host=None, port=None, listed=None):
        self.validate_id(server_id)
        if type(revision) is not int or revision < 0:
            raise ValueError("Invalid revision")
        token = None
        with closing(self.connect()) as database, database:
            database.execute("BEGIN IMMEDIATE")
            existing = database.execute("SELECT revision FROM servers WHERE id = ?", (server_id,)).fetchone()
            if not existing:
                raise KeyError(server_id)
            if revision != existing["revision"]:
                raise DirectoryConflict("Server entry changed")
            if action == "edit":
                self.validate_address(name, host, port)
                if type(listed) is not bool:
                    raise ValueError("Invalid server visibility")
                try:
                    database.execute(
                        """UPDATE servers SET name = ?, host = ?, port = ?, listed = ?, revision = revision + 1
                           WHERE id = ?""",
                        (name, host, port, listed, server_id),
                    )
                except sqlite3.IntegrityError as error:
                    raise DirectoryConflict("Server address already enrolled") from error
            elif action == "rotate":
                token = secrets.token_urlsafe(32)
                database.execute(
                    """UPDATE servers SET token_digest = ?, expires = 0, players = 0, last_seen = 0, revision = revision + 1
                       WHERE id = ?""",
                    (self.digest(token), server_id),
                )
            elif action == "remove":
                database.execute("DELETE FROM servers WHERE id = ?", (server_id,))
            else:
                raise ValueError("Invalid directory action")
            self._record(database, operator, action, server_id)
        return token

    def remove(self, server_id, *, operator="cli"):
        with closing(self.connect()) as database, database:
            removed = database.execute("DELETE FROM servers WHERE id = ?", (server_id,)).rowcount == 1
            if removed:
                self._record(database, operator, "remove", server_id)
            return removed

    def record(self, operator, action, target):
        with closing(self.connect()) as database, database:
            self._record(database, operator, action, target)

    @staticmethod
    def _record(database, operator, action, target):
        database.execute(
            "INSERT INTO directory_activity (recorded_at, operator, action, target) VALUES (?, ?, ?, ?)",
            (int(time.time()), operator, action, target),
        )
        database.execute("DELETE FROM directory_activity WHERE seq <= last_insert_rowid() - 1000")

    @staticmethod
    def digest(token):
        return hashlib.sha256(token.encode("ascii")).digest()
# ROCLIC
