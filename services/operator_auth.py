# ROCLIC
"""Operator password validation and revocable sessions for the VIMP panel."""
from contextlib import closing
import hashlib
import hmac
import re
import secrets
from threading import BoundedSemaphore, Lock
import time

from directory_store import DirectoryStore, SERVER_TOKEN


OPERATOR_NAME = re.compile(r"[a-z][a-z0-9_-]{0,31}\Z")
SESSION_SECONDS = 3600


class LoginThrottle:
    def __init__(self):
        self.lock = Lock()
        self.window = 0
        self.by_address = {}
        self.slots = BoundedSemaphore(2)

    def allow(self, address):
        window = int(time.monotonic()) // 60
        with self.lock:
            if window != self.window:
                self.window = window
                self.by_address.clear()
            if len(self.by_address) >= 512 and address not in self.by_address:
                return False
            attempts = self.by_address.get(address, 0)
            if attempts >= 8:
                return False
            self.by_address[address] = attempts + 1
            return True


class OperatorAuth:
    def __init__(self, store):
        self.store = store
        self.throttle = LoginThrottle()
        self.dummy_salt = secrets.token_bytes(16)
        with closing(store.connect()) as database, database:
            database.executescript("""
                CREATE TABLE IF NOT EXISTS operators (
                    name TEXT PRIMARY KEY,
                    salt BLOB NOT NULL,
                    verifier BLOB NOT NULL
                );
                CREATE TABLE IF NOT EXISTS operator_roles (
                    name TEXT PRIMARY KEY REFERENCES operators(name) ON DELETE CASCADE,
                    role TEXT NOT NULL
                );
                CREATE TABLE IF NOT EXISTS operator_sessions (
                    digest BLOB PRIMARY KEY,
                    name TEXT NOT NULL REFERENCES operators(name) ON DELETE CASCADE,
                    csrf TEXT NOT NULL,
                    expires INTEGER NOT NULL
                );
                CREATE INDEX IF NOT EXISTS operator_sessions_expiry ON operator_sessions(expires);
            """)

            database.execute("INSERT OR IGNORE INTO operator_roles SELECT name,'admin' FROM operators")

    def role(self, name):
        with closing(self.store.connect()) as db:
            row = db.execute("SELECT role FROM operator_roles WHERE name=?", (name,)).fetchone()
            return row[0] if row else "viewer"

    def set_password(self, name, password, *, role=None):
        if role not in (None, "viewer", "admin", "operator", "moderator"):
            raise ValueError("Invalid role")
        if not isinstance(name, str) or not OPERATOR_NAME.fullmatch(name):
            raise ValueError("Invalid operator name")
        if not isinstance(password, str) or not 12 <= len(password) <= 128:
            raise ValueError("Expected a password between 12 and 128 characters")
        salt = secrets.token_bytes(16)
        verifier = self.derive(password, salt)
        with closing(self.store.connect()) as database, database:
            database.execute(
                """INSERT INTO operators (name, salt, verifier) VALUES (?, ?, ?)
                   ON CONFLICT(name) DO UPDATE SET salt = excluded.salt, verifier = excluded.verifier""",
                (name, salt, verifier),
            )
            if role is not None:
                database.execute("INSERT OR REPLACE INTO operator_roles VALUES(?,?)", (name, role))
                if database.execute("SELECT 1 FROM sqlite_master WHERE type='table' AND name='operator_rules'").fetchone():
                    database.execute("DELETE FROM operator_rules WHERE name=?", (name,))
            else:
                database.execute("INSERT OR IGNORE INTO operator_roles VALUES(?,?)", (name, "admin"))
            database.execute("DELETE FROM operator_sessions WHERE name = ?", (name,))

    # ROCLIC
    def login(self, address, name, password, previous=""):
        if not isinstance(name, str) or not OPERATOR_NAME.fullmatch(name):
            return None
        if not isinstance(password, str) or not 12 <= len(password) <= 128:
            return None
        if not self.throttle.allow(address) or not self.throttle.slots.acquire(blocking=False):
            raise PermissionError("Login rate limit")
        try:
            with closing(self.store.connect()) as database:
                operator = database.execute(
                    "SELECT salt, verifier FROM operators WHERE name = ?", (name,)
                ).fetchone()
            salt = operator["salt"] if operator else self.dummy_salt
            expected = operator["verifier"] if operator else b"\0" * 32
            valid = hmac.compare_digest(self.derive(password, salt), expected)
        finally:
            self.throttle.slots.release()
        if not operator or not valid:
            return None
        return self.start_session(name, salt, previous)

    def start_session(self, name, salt, previous=""):
        token, csrf = secrets.token_urlsafe(32), secrets.token_urlsafe(32)
        current = int(time.time())
        with closing(self.store.connect()) as database, database:
            database.execute("BEGIN IMMEDIATE")
            operator = database.execute("SELECT salt FROM operators WHERE name = ?", (name,)).fetchone()
            if not operator or operator["salt"] != salt:
                return None
            if SERVER_TOKEN.fullmatch(previous):
                database.execute("DELETE FROM operator_sessions WHERE name = ? AND digest = ?",
                                 (name, DirectoryStore.digest(previous)))
            database.execute("DELETE FROM operator_sessions WHERE expires <= ?", (current,))
            database.execute(
                """DELETE FROM operator_sessions WHERE digest IN
                   (SELECT digest FROM operator_sessions WHERE name = ?
                    ORDER BY expires DESC, rowid DESC LIMIT -1 OFFSET 7)""",
                (name,),
            )
            database.execute(
                "INSERT INTO operator_sessions VALUES (?, ?, ?, ?)",
                (DirectoryStore.digest(token), name, csrf, current + SESSION_SECONDS),
            )
        return token, csrf

    def session(self, token):
        if not SERVER_TOKEN.fullmatch(token):
            return None
        with closing(self.store.connect()) as database:
            return database.execute(
                "SELECT name, csrf FROM operator_sessions WHERE digest = ? AND expires > ?",
                (DirectoryStore.digest(token), int(time.time())),
            ).fetchone()

    def logout(self, token):
        if not SERVER_TOKEN.fullmatch(token):
            return
        with closing(self.store.connect()) as database, database:
            database.execute("DELETE FROM operator_sessions WHERE digest = ?", (DirectoryStore.digest(token),))

    @staticmethod
    def derive(password, salt):
        return hashlib.scrypt(password.encode("utf-8"), salt=salt, n=32768, r=8, p=3,
                              maxmem=48 * 1024 * 1024, dklen=32)
# ROCLIC
