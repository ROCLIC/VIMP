# ROCLIC
"""Persistent server enrollment and bounded, authenticated presence updates."""
from contextlib import closing
import hashlib
import ipaddress
import json
import pathlib
import os
from private_file import create_private
import re
import secrets
import sqlite3
import time
from threading import Lock


MAX_SERVERS = 500
PRESENCE_TTL = 40
SERVER_ID = re.compile(r"[a-z][a-z0-9_-]{0,31}\Z")
SERVER_TOKEN = re.compile(r"[A-Za-z0-9_-]{43}\Z")


class DirectoryConflict(ValueError):
    pass


class DirectoryStore:
    def __init__(self, database):
        self.cache_lock = Lock()
        self.snapshot = None
        self.hits = self.misses = 0
        self.database = pathlib.Path(database)
        if not self.database.exists() and str(database) != ":memory:":
            try:
                os.close(create_private(self.database))
            except FileExistsError:
                pass
        with closing(self.connect()) as database, database:
            if database.execute("PRAGMA application_id").fetchone()[0]:
                raise ValueError("Expected a live directory, not an image or another application")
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
                CREATE TABLE IF NOT EXISTS catalog_revision (
                    singleton INTEGER PRIMARY KEY CHECK(singleton=1), generation INTEGER NOT NULL
                );
                INSERT OR IGNORE INTO catalog_revision VALUES(1,0);
                CREATE TRIGGER IF NOT EXISTS catalog_enroll AFTER INSERT ON servers
                    BEGIN UPDATE catalog_revision SET generation=generation+1; END;
                CREATE TRIGGER IF NOT EXISTS catalog_change AFTER UPDATE ON servers
                    BEGIN UPDATE catalog_revision SET generation=generation+1; END;
                CREATE TRIGGER IF NOT EXISTS catalog_remove AFTER DELETE ON servers
                    BEGIN UPDATE catalog_revision SET generation=generation+1; END;
                CREATE TABLE IF NOT EXISTS panel_audit (
                    seq INTEGER PRIMARY KEY, recorded_at INTEGER NOT NULL, operator TEXT NOT NULL,
                    action TEXT NOT NULL, scope TEXT NOT NULL, result INTEGER NOT NULL,
                    detail TEXT NOT NULL DEFAULT ''
                );
                CREATE TABLE IF NOT EXISTS panel_reads (
                    minute INTEGER NOT NULL, session_tag BLOB NOT NULL,
                    action TEXT NOT NULL, scope TEXT NOT NULL, occurrences INTEGER NOT NULL,
                    seq INTEGER NOT NULL UNIQUE REFERENCES panel_audit(seq) ON DELETE CASCADE,
                    PRIMARY KEY(minute,session_tag,action,scope)
                );
                CREATE TABLE IF NOT EXISTS panel_thresholds (
                    scope TEXT PRIMARY KEY, percent INTEGER NOT NULL CHECK(percent BETWEEN 1 AND 100)
                );
                CREATE TABLE IF NOT EXISTS restricted_servers (
                    scope TEXT PRIMARY KEY REFERENCES servers(id) ON DELETE CASCADE
                ) WITHOUT ROWID;
                CREATE TABLE IF NOT EXISTS player_allowlist (
                    scope TEXT NOT NULL REFERENCES servers(id) ON DELETE CASCADE,
                    player TEXT NOT NULL, PRIMARY KEY(scope, player)
                ) WITHOUT ROWID;
                CREATE TABLE IF NOT EXISTS player_bans (
                    scope TEXT NOT NULL REFERENCES servers(id) ON DELETE CASCADE,
                    player TEXT NOT NULL, expires INTEGER NOT NULL,
                    PRIMARY KEY(scope, player)
                ) WITHOUT ROWID;
                CREATE TABLE IF NOT EXISTS security_events (
                    minute INTEGER NOT NULL,
                    event TEXT NOT NULL,
                    actor TEXT NOT NULL,
                    last_at INTEGER NOT NULL,
                    occurrences INTEGER NOT NULL,
                    PRIMARY KEY(minute,event,actor)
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
                ("language", "TEXT"),
                ("category", "TEXT"),
                ("tags", "TEXT"),
                ("access_digest", "BLOB"),
                ("region", "TEXT"),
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

    def ready(self):
        """Check write admission without creating a database or committing changes."""
        try:
            uri = self.database.resolve(strict=True).as_uri() + "?mode=rw"
            with closing(sqlite3.connect(uri, uri=True, timeout=0.075)) as db:
                db.execute("BEGIN IMMEDIATE")
                try:
                    if db.execute("PRAGMA application_id").fetchone()[0]:
                        return False
                    db.execute("UPDATE servers SET expires=expires WHERE 0")
                    db.execute("SELECT scope,player,expires FROM player_bans LIMIT 0")
                    return db.execute("SELECT generation FROM catalog_revision WHERE singleton=1").fetchone() is not None
                finally:
                    db.rollback()
        except (OSError, sqlite3.Error):
            return False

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

    @staticmethod
    def validate_catalog(catalog):
        if not isinstance(catalog, dict) or set(catalog) != {"region", "tags", "category", "language"}:
            raise ValueError("Invalid catalog fields")
        language, category = catalog["language"], catalog["category"]
        region, tags = catalog["region"], catalog["tags"]
        if language not in ("", "es", "en", "pt", "fr", "de") or category not in ("", "rp", "racing", "sandbox"):
            raise ValueError("Unsupported language or category")
        if region != "" and (not isinstance(region, str) or not re.fullmatch(r"[A-Z]{2}", region)):
            raise ValueError("Expected a two-letter region")
        if (not isinstance(tags, list) or len(tags) > 8 or
                any(not isinstance(tag, str) or not re.fullmatch(r"[a-z0-9][a-z0-9-]{0,19}", tag)
                    for tag in tags) or len(tags) != len(set(tags))):
            raise ValueError("Expected up to eight unique tags")
        return language or None, category or None, region or None, json.dumps(tags) if tags else None

    def enroll(self, server_id, name, host, port, *, operator="cli", private=False, catalog=None):
        self.validate_id(server_id)
        self.validate_address(name, host, port)
        metadata = self.validate_catalog(catalog) if catalog is not None else (None,) * 4
        token = secrets.token_urlsafe(32)
        with closing(self.connect()) as database, database:
            database.execute("BEGIN IMMEDIATE")
            if database.execute("SELECT count(*) FROM servers").fetchone()[0] >= MAX_SERVERS:
                raise DirectoryConflict("Directory is at capacity")
            try:
                database.execute(
                    """INSERT INTO servers (id, name, host, port, token_digest, listed, language, category, region, tags)
                       VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)""",
                    (server_id, name, host, port, self.digest(token), not private, *metadata),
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
            protected = managed_id if isinstance(managed_id, tuple) else (managed_id or "",)
            marks = ",".join("?" for _ in protected)
            result = database.execute(
                f"""UPDATE servers SET players = ?, capacity = ?, expires = ?, last_seen = ?
                   WHERE token_digest = ? AND id NOT IN ({marks})""",
                (players, capacity, expiry, observed, self.digest(token), *protected),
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

    def set_language(self, server_id, language):
        self.validate_id(server_id)
        if language not in ("es", "en", "pt", "fr", "de"):
            raise ValueError("Unsupported language")
        with closing(self.connect()) as db, db:
            if not db.execute("UPDATE servers SET language=?,revision=revision+1 WHERE id=?", (language, server_id)).rowcount:
                raise ValueError("Unknown entry")
            self._record(db, "cli", "language", server_id)

    def set_category(self, server_id, category):
        self.validate_id(server_id)
        if category not in ("rp", "racing", "sandbox"):
            raise ValueError("Unsupported category")
        with closing(self.connect()) as db, db:
            if not db.execute("UPDATE servers SET category=?,revision=revision+1 WHERE id=?", (category, server_id)).rowcount:
                raise ValueError("Unknown entry")
            self._record(db, "cli", "category", server_id)

    def issue_access(self, server_id):
        self.validate_id(server_id)
        token = secrets.token_urlsafe(32)
        with closing(self.connect()) as db, db:
            if not db.execute("UPDATE servers SET access_digest=? WHERE id=? AND listed=0",
                              (self.digest(token), server_id)).rowcount:
                raise ValueError("Private entry required")
            self._record(db, "cli", "access", server_id)
        return token

    def discover(self, token):
        if not isinstance(token, str) or not SERVER_TOKEN.fullmatch(token):
            return None
        with closing(self.connect()) as db:
            row = db.execute("""SELECT id, name, host, port, players, capacity FROM servers
                              WHERE listed=0 AND access_digest=? AND expires>?""",
                             (self.digest(token), int(time.time()))).fetchone()
            return dict(row, online=True) if row else None

    def set_metadata(self, server_id, region, tags):
        self.validate_id(server_id)
        if not isinstance(region, str) or not re.fullmatch(r"[A-Z]{2}", region):
            raise ValueError("Expected a two-letter region")
        self.validate_catalog(dict(region=region, tags=tags, language="", category=""))
        with closing(self.connect()) as db, db:
            if not db.execute("UPDATE servers SET region=?,tags=?,revision=revision+1 WHERE id=?",
                              (region, json.dumps(tags), server_id)).rowcount:
                raise ValueError("Unknown entry")
            self._record(db, "cli", "metadata", server_id)

    def list_servers(self, *, include_offline=False):
        current = int(time.time())
        with closing(self.connect()) as database:
            return self._entries(database, current, include_offline)

    @staticmethod
    def _entries(database, current, include_offline=False):
        rows = database.execute(
                """SELECT id, name, host, port, players, capacity, language, category, region, tags, expires > ? AS online
                   FROM servers WHERE ? OR (listed = 1 AND expires > ?) ORDER BY id""",
                (current, include_offline, current),
            )
        return [{key: json.loads(value) if key == "tags" else value
                     for key, value in dict(row, online=bool(row["online"])).items()
                     if value is not None} for row in rows]

    def public_snapshot(self):
        """Read-only for HTTP serialization. Never cache private or administrative responses."""
        with closing(self.connect()) as db, self.cache_lock:
            db.execute("BEGIN")
            generation = db.execute("SELECT generation FROM catalog_revision").fetchone()[0]
            now = int(time.time())
            if self.snapshot:
                revision, created, until, entries = self.snapshot
                if generation == revision and created <= now < until:
                    self.hits += 1
                    return entries
            self.misses += 1
            expiry = db.execute("SELECT min(expires) FROM servers WHERE listed=1 AND expires>?",
                                (now,)).fetchone()[0]
            entries = self._entries(db, now)
            self.snapshot = generation, now, min(now + 5, expiry or now + 5), entries
            return entries

    def overview(self):
        current = int(time.time())
        with closing(self.connect()) as database, database:
            database.execute("BEGIN")
            servers = database.execute(
                """SELECT id, name, host, port, players, capacity, expires > ? AS online,
                          listed, last_seen, revision, region, language, category, tags FROM servers ORDER BY id""",
                (current,),
            )
            entries = [dict(row, online=bool(row["online"]), listed=bool(row["listed"])) for row in servers]
            for entry in entries:
                entry["tags"] = json.loads(entry["tags"]) if entry["tags"] else []
            activity = database.execute(
                """SELECT recorded_at, operator, action, target FROM directory_activity
                   ORDER BY seq DESC LIMIT 40"""
            )
            return {"servers": entries, "activity": [dict(row) for row in activity]}

    def change(self, server_id, revision, *, operator, action, name=None, host=None,
               port=None, listed=None, token_file=None, catalog=None):
        self.validate_id(server_id)
        if type(revision) is not int or revision < 0:
            raise ValueError("Invalid revision")
        token = None
        with closing(self.connect()) as database, database:
            database.execute("BEGIN IMMEDIATE")
            existing = database.execute("SELECT revision, host, port FROM servers WHERE id = ?",
                                        (server_id,)).fetchone()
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
                        """UPDATE servers SET name = ?, host = ?, port = ?, listed = ?, access_digest = NULL, revision = revision + 1
                           WHERE id = ?""",
                        (name, host, port, listed, server_id),
                    )
                    if (host, port) != (existing["host"], existing["port"]):
                        # A heartbeat for the old endpoint cannot attest to the new one.
                        token = secrets.token_urlsafe(32)
                        database.execute("""UPDATE servers SET token_digest=?, expires=0, players=0,
                                            capacity=0, last_seen=0 WHERE id=?""",
                                         (self.digest(token), server_id))
                    if catalog is not None:
                        database.execute("UPDATE servers SET language=?, category=?, region=?, tags=? WHERE id=?",
                                         (*self.validate_catalog(catalog), server_id))
                except sqlite3.IntegrityError as error:
                    raise DirectoryConflict("Server address already enrolled") from error
            elif action == "rotate":
                token = secrets.token_urlsafe(32)
                database.execute(
                    """UPDATE servers SET token_digest = ?, access_digest = NULL, expires = 0, players = 0, last_seen = 0, revision = revision + 1
                       WHERE id = ?""",
                    (self.digest(token), server_id),
                )
            elif action == "remove":
                database.execute("DELETE FROM servers WHERE id = ?", (server_id,))
            else:
                raise ValueError("Invalid directory action")
            self._record(database, operator, action, server_id)
            if token_file is not None:
                if action != "rotate":
                    raise ValueError("Token output requires rotation")
                with os.fdopen(create_private(token_file), "wb") as output:
                    output.write(token.encode("ascii"))
                    output.flush()
                    os.fsync(output.fileno())
        return token

    def remove(self, server_id, *, operator="cli"):
        with closing(self.connect()) as database, database:
            removed = database.execute("DELETE FROM servers WHERE id = ?", (server_id,)).rowcount == 1
            if removed:
                self._record(database, operator, "remove", server_id)
            return removed

    @staticmethod
    def player_key(name):
        if not isinstance(name, str) or not re.fullmatch(r"[ -~]{1,32}", name) or not name.strip():
            raise ValueError("Invalid player name")
        return name.strip().lower()

    def begin_audit(self, actor, action, scope):
        with closing(self.connect()) as db, db:
            seq = db.execute("INSERT INTO panel_audit(recorded_at,operator,action,scope,result) "
                             "VALUES (?,?,?,?,0)", (int(time.time()), actor, action, scope)).lastrowid
            db.execute("DELETE FROM panel_audit WHERE seq<=?", (seq - 10000,))
            return seq

    def finish_audit(self, seq, status, detail=""):
        with closing(self.connect()) as db, db:
            db.execute("UPDATE panel_audit SET result=?,detail=? WHERE seq=?", (int(status), detail, seq))

    def audit_reads(self, actor, session_tag, scope, actions):
        """Coalesce successful polling without mixing operators, sessions or instances."""
        with closing(self.connect()) as db, db:
            db.execute("BEGIN IMMEDIATE")
            now = int(time.time())
            for action in actions:
                key = (now // 60, session_tag, action, scope)
                row = db.execute("SELECT seq,occurrences FROM panel_reads WHERE minute=? AND "
                                 "session_tag=? AND action=? AND scope=?", key).fetchone()
                if row:
                    seq, count = row
                    db.execute("UPDATE panel_reads SET occurrences=occurrences+1 WHERE seq=?", (seq,))
                    db.execute("UPDATE panel_audit SET recorded_at=?,detail=? WHERE seq=?",
                               (now, f"x{count + 1}", seq))
                else:
                    seq = db.execute("INSERT INTO panel_audit(recorded_at,operator,action,scope,result,detail) "
                                     "VALUES (?,?,?,?,200,'x1')", (now, actor, action, scope)).lastrowid
                    db.execute("INSERT INTO panel_reads(minute,session_tag,action,scope,occurrences,seq) "
                               "VALUES (?,?,?,?,1,?)", (*key, seq))
                    db.execute("DELETE FROM panel_audit WHERE seq<=?", (seq - 10000,))


    def search_audit(self, filters, current_id):
        fields = ("operator", "scope", "operation", "result", "before")
        if set(filters) - set(fields):
            raise ValueError("Unknown audit filter")
        # The current search has no HTTP status until the response is sent.
        params = [current_id]
        clauses = ["seq<>?"]
        for field in fields[:3]:
            value = filters.get(field, "")
            if not isinstance(value, str) or len(value) > 80 or not value.isprintable():
                raise ValueError("Invalid audit filter")
            if value:
                clauses.append(("action" if field == "operation" else field) + "=?")
                params.append(value)
        if "result" in filters:
            result = filters["result"]
            if type(result) is not int or not (result == 0 or 100 <= result <= 599):
                raise ValueError("Invalid audit result")
            clauses.append("result=?")
            params.append(result)
        if "before" in filters:
            before = filters["before"]
            if type(before) is not int or not 1 <= before < 2**63:
                raise ValueError("Invalid audit cursor")
            clauses.append("seq<?")
            params.append(before)
        where = " WHERE " + " AND ".join(clauses)
        with closing(self.connect()) as db:
            db.row_factory = sqlite3.Row
            rows = db.execute("SELECT seq AS id,recorded_at,operator,action,scope,result,detail "
                              "FROM panel_audit" + where + " ORDER BY seq DESC LIMIT 51", params).fetchall()
            return {"events": [dict(row) for row in rows[:50]],
                    "before": rows[49]["id"] if len(rows) > 50 else None}

    def recent_audit(self):
        with closing(self.connect()) as db:
            return [dict(zip(("id", "recorded_at", "operator", "action", "scope", "result", "detail"), row))
                    for row in db.execute("SELECT seq,recorded_at,operator,action,scope,result,detail "
                                          "FROM panel_audit ORDER BY seq DESC LIMIT 80")]

    def threshold(self, scope, value=None):
        with closing(self.connect()) as db, db:
            if value is not None:
                db.execute("INSERT INTO panel_thresholds VALUES (?,?) ON CONFLICT(scope) "
                           "DO UPDATE SET percent=excluded.percent", (scope, value))
            row = db.execute("SELECT percent FROM panel_thresholds WHERE scope=?", (scope,)).fetchone()
            return row[0] if row else 90

    def active_bans(self, scope):
        self.validate_id(scope)
        with closing(self.connect()) as db:
            return [{"player": player, "expires": expires} for player, expires in db.execute(
                "SELECT player,expires FROM player_bans WHERE scope=? AND expires>? "
                "ORDER BY expires,player LIMIT 1024", (scope, int(time.time())))]

    def allowlist(self, scope):
        self.validate_id(scope)
        with closing(self.connect()) as db, db:
            db.execute("BEGIN")
            enabled = db.execute("SELECT 1 FROM restricted_servers WHERE scope=?", (scope,)).fetchone()
            players = db.execute("SELECT player FROM player_allowlist WHERE scope=? ORDER BY player LIMIT 1024",
                                 (scope,))
            return {"enabled": bool(enabled), "players": [row[0] for row in players]}

    def change_allowlist(self, scope, action, *, operator, name=None):
        self.validate_id(scope)
        member = action in ("allow", "disallow")
        if not member and (action not in ("restrict", "unrestrict") or name is not None):
            raise ValueError("Invalid list operation")
        player = self.player_key(name) if member else None
        with closing(self.connect()) as db, db:
            db.execute("BEGIN IMMEDIATE")
            if not db.execute("SELECT 1 FROM servers WHERE id=?", (scope,)).fetchone():
                raise DirectoryConflict("Unknown moderation scope")
            if action == "restrict":
                change = db.execute("INSERT OR IGNORE INTO restricted_servers VALUES (?)", (scope,))
            elif action == "unrestrict":
                change = db.execute("DELETE FROM restricted_servers WHERE scope=?", (scope,))
            elif action == "allow":
                size = db.execute("SELECT count(*) FROM player_allowlist WHERE scope=?", (scope,)).fetchone()[0]
                if size >= 1024:
                    raise DirectoryConflict("Allowlist limit reached")
                change = db.execute("INSERT OR IGNORE INTO player_allowlist VALUES (?,?)", (scope, player))
            else:
                change = db.execute("DELETE FROM player_allowlist WHERE scope=? AND player=?", (scope, player))
            if not change.rowcount:
                raise DirectoryConflict("Access rule unchanged")
            self._record(db, operator, action, scope + "/" + player if player else scope)

    def blocked(self, scope, name):
        self.validate_id(scope)
        player = self.player_key(name)
        with closing(self.connect()) as db:
            return db.execute(
                "SELECT 1 WHERE EXISTS(SELECT 1 FROM player_bans WHERE scope=?1 AND player=?2 AND expires>?3) "
                "OR (EXISTS(SELECT 1 FROM restricted_servers WHERE scope=?1) AND "
                "NOT EXISTS(SELECT 1 FROM player_allowlist WHERE scope=?1 AND player=?2))",
                (scope, player, int(time.time())),
            ).fetchone() is not None

    def ban(self, scope, name, seconds, *, operator):
        self.validate_id(scope)
        player = self.player_key(name)
        if type(seconds) is not int or not 1 <= seconds <= 31536000:
            raise ValueError("Ban duration must be 1..31536000 seconds")
        with closing(self.connect()) as db, db:
            db.execute("BEGIN IMMEDIATE")
            now = int(time.time())
            if not db.execute("SELECT 1 FROM servers WHERE id=?", (scope,)).fetchone():
                raise DirectoryConflict("Unknown moderation scope")
            db.execute("DELETE FROM player_bans WHERE scope=? AND expires<=?", (scope, now))
            if db.execute("SELECT count(*) FROM player_bans WHERE scope=?", (scope,)).fetchone()[0] >= 1024:
                raise DirectoryConflict("Ban limit reached")
            expires = now + seconds
            if not db.execute("INSERT OR IGNORE INTO player_bans VALUES (?, ?, ?)",
                              (scope, player, expires)).rowcount:
                raise DirectoryConflict("Already banned")
            self._record(db, operator, "ban", scope + "/" + player)
            return expires

    def unban(self, scope, name, *, operator):
        self.validate_id(scope)
        player = self.player_key(name)
        with closing(self.connect()) as db, db:
            count = db.execute("DELETE FROM player_bans WHERE scope=? AND player=? AND expires>?",
                               (scope, player, int(time.time()))).rowcount
            if count != 1:
                raise DirectoryConflict("No active ban")
            self._record(db, operator, "unban", scope + "/" + player)

    def security_event(self, event, actor="anonymous"):
        if event not in {"login_failed", "login_ok", "logout", "csrf_denied", "login_limited"}:
            raise ValueError("Unknown security event")
        now = int(time.time())
        with closing(self.connect()) as db, db:
            db.execute("""INSERT INTO security_events VALUES(?,?,?,?,1)
                       ON CONFLICT(minute,event,actor) DO UPDATE SET
                       last_at=excluded.last_at, occurrences=occurrences+1""",
                       (now // 60, event, actor, now))
            db.execute("""DELETE FROM security_events WHERE rowid IN
                       (SELECT rowid FROM security_events ORDER BY last_at DESC, rowid DESC
                        LIMIT -1 OFFSET 512)""")

    def security_history(self):
        with closing(self.connect()) as db:
            return [dict(row) for row in db.execute(
                """SELECT last_at,event,actor,occurrences FROM security_events
                   ORDER BY last_at DESC,rowid DESC LIMIT 100""")]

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
