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
            """)

    def connect(self):
        database = sqlite3.connect(self.database, timeout=5)
        database.execute("PRAGMA foreign_keys = ON")
        database.row_factory = sqlite3.Row
        return database

    def enroll(self, server_id, name, host, port):
        if not isinstance(server_id, str) or not SERVER_ID.fullmatch(server_id):
            raise ValueError("Invalid server identifier")
        if not isinstance(name, str) or not 1 <= len(name) <= 64 or not name.isprintable():
            raise ValueError("Invalid display name")
        if not isinstance(host, str):
            raise ValueError("Expected a canonical IPv4 address")
        address = ipaddress.IPv4Address(host)
        if str(address) != host or address.is_multicast or address.is_unspecified:
            raise ValueError("Expected a canonical IPv4 address")
        if type(port) is not int or not 1 <= port <= 65535:
            raise ValueError("Invalid server port")
        token = secrets.token_urlsafe(32)
        with closing(self.connect()) as database, database:
            database.execute("BEGIN IMMEDIATE")
            if database.execute("SELECT count(*) FROM servers").fetchone()[0] >= MAX_SERVERS:
                raise ValueError("Directory is at capacity")
            try:
                database.execute(
                    "INSERT INTO servers (id, name, host, port, token_digest) VALUES (?, ?, ?, ?, ?)",
                    (server_id, name, host, port, self.digest(token)),
                )
            except sqlite3.IntegrityError as error:
                raise ValueError("Server identifier or address already enrolled") from error
        return token

    # ROCLIC
    def heartbeat(self, token, players, capacity, online):
        if not isinstance(token, str) or not SERVER_TOKEN.fullmatch(token):
            return False
        if type(players) is not int or type(capacity) is not int or not 0 <= players <= capacity <= 1024:
            raise ValueError("Invalid player count or capacity")
        if type(online) is not bool or capacity == 0:
            raise ValueError("Invalid server status")
        expiry = int(time.time()) + PRESENCE_TTL if online else 0
        with closing(self.connect()) as database, database:
            result = database.execute(
                "UPDATE servers SET players = ?, capacity = ?, expires = ? WHERE token_digest = ?",
                (players, capacity, expiry, self.digest(token)),
            )
            return result.rowcount == 1

    def list_servers(self, *, include_offline=False):
        current = int(time.time())
        with closing(self.connect()) as database:
            rows = database.execute(
                """SELECT id, name, host, port, players, capacity, expires > ? AS online
                   FROM servers WHERE ? OR expires > ? ORDER BY id""",
                (current, include_offline, current),
            )
            return [dict(row, online=bool(row["online"])) for row in rows]

    def remove(self, server_id):
        with closing(self.connect()) as database, database:
            return database.execute("DELETE FROM servers WHERE id = ?", (server_id,)).rowcount == 1

    @staticmethod
    def digest(token):
        return hashlib.sha256(token.encode("ascii")).digest()
# ROCLIC
