# ROCLIC
"""Launcher accounts are independent of administrative credentials."""
from contextlib import closing
import hmac
import secrets
import time

from directory_store import SERVER_TOKEN
from operator_auth import LoginThrottle, OPERATOR_NAME, OperatorAuth, SESSION_SECONDS


class PlayerAuth:
    def __init__(self, store):
        self.store = store
        self.throttle = LoginThrottle()
        self.dummy = secrets.token_bytes(16)
        with closing(store.connect()) as db, db:
            db.executescript("""
                CREATE TABLE IF NOT EXISTS player_accounts (
                    name TEXT PRIMARY KEY, salt BLOB NOT NULL, verifier BLOB NOT NULL
                );
                CREATE TABLE IF NOT EXISTS player_sessions (
                    digest BLOB PRIMARY KEY,
                    name TEXT NOT NULL REFERENCES player_accounts(name) ON DELETE CASCADE,
                    expires INTEGER NOT NULL
                );
                CREATE TABLE IF NOT EXISTS player_profiles (
                    account TEXT NOT NULL REFERENCES player_accounts(name) ON DELETE CASCADE,
                    name TEXT NOT NULL, mode INTEGER NOT NULL CHECK(mode BETWEEN 0 AND 2),
                    PRIMARY KEY(account,name)
                );
                CREATE INDEX IF NOT EXISTS player_expiry ON player_sessions(expires);
                CREATE INDEX IF NOT EXISTS player_tokens ON player_sessions(name, expires);
            """)

    @staticmethod
    def validate(name, password):
        if (not isinstance(name, str) or not OPERATOR_NAME.fullmatch(name) or
                not isinstance(password, str) or not 12 <= len(password) <= 128):
            raise ValueError("Expected account name and password of 12..128 characters")

    def set_password(self, name, password):
        self.validate(name, password)
        salt = secrets.token_bytes(16)
        verifier = OperatorAuth.derive(password, salt)
        with closing(self.store.connect()) as db, db:
            db.execute("""INSERT INTO player_accounts VALUES (?,?,?) ON CONFLICT(name)
                          DO UPDATE SET salt=excluded.salt,verifier=excluded.verifier""",
                       (name, salt, verifier))
            db.execute("DELETE FROM player_sessions WHERE name=?", (name,))

    # ROCLIC
    def login(self, address, name, password):
        self.validate(name, password)
        if not self.throttle.allow(address) or not self.throttle.slots.acquire(blocking=False):
            raise PermissionError("Login limit")
        try:
            with closing(self.store.connect()) as db:
                row = db.execute("SELECT salt,verifier FROM player_accounts WHERE name=?",
                                 (name,)).fetchone()
            salt, expected = row if row else (self.dummy, bytes(32))
            if not hmac.compare_digest(OperatorAuth.derive(password, salt), expected) or not row:
                return None
        finally:
            self.throttle.slots.release()
        token = secrets.token_urlsafe(32)
        with closing(self.store.connect()) as db, db:
            db.execute("BEGIN IMMEDIATE")
            if not db.execute("SELECT 1 FROM player_accounts WHERE name=? AND salt=?",
                              (name, salt)).fetchone():
                return None
            now = int(time.time())
            db.execute("DELETE FROM player_sessions WHERE expires<=?", (now,))
            db.execute("""DELETE FROM player_sessions WHERE digest IN
                       (SELECT digest FROM player_sessions WHERE name=?
                        ORDER BY expires DESC,rowid DESC LIMIT -1 OFFSET 7)""", (name,))
            db.execute("INSERT INTO player_sessions VALUES (?,?,?)",
                       (self.store.digest(token), name, now + SESSION_SECONDS))
        return {"token": token, "name": name, "seconds": SESSION_SECONDS}

    def session(self, token, *, logout=False, profile=None):
        if not SERVER_TOKEN.fullmatch(token):
            return None
        with closing(self.store.connect()) as db, db:
            digest = self.store.digest(token)
            if logout or profile is not None:
                db.execute("BEGIN IMMEDIATE")
            row = db.execute("SELECT name FROM player_sessions WHERE digest=? AND expires>?",
                             (digest, int(time.time()))).fetchone()
            if not row:
                return None
            account = row[0]
            if logout:
                db.execute("DELETE FROM player_sessions WHERE digest=?", (digest,))
                return {"name": account}
            if profile is not None:
                name, mode = profile["name"], profile["mode"]
                if (not isinstance(name, str) or not name.strip() or not name.isascii()
                        or not name.isprintable() or len(name) > 32 or type(mode) is not int
                        or not 0 <= mode <= 2):
                    raise ValueError("Invalid player profile")
                others = db.execute("SELECT count(*) FROM player_profiles WHERE account=? AND name<>?",
                                    (account, name)).fetchone()[0]
                if others >= 12:
                    raise ValueError("Profile limit reached")
                db.execute("""INSERT INTO player_profiles VALUES (?,?,?)
                              ON CONFLICT(account,name) DO UPDATE SET mode=excluded.mode""",
                           (account, name, mode))
            profiles = db.execute("SELECT name,mode FROM player_profiles WHERE account=? ORDER BY name",
                                  (account,))
            return {"name": account, "profiles": [dict(item) for item in profiles]}
# ROCLIC
