# ROCLIC
"""Local administration and transactional issuance for ScriptGuard."""
from collections import deque
from contextlib import contextmanager
from http.server import BaseHTTPRequestHandler, HTTPServer
import re
import secrets
import sqlite3
import time
from typing import Protocol

from cryptography.exceptions import InvalidSignature
from cryptography.hazmat.primitives import hashes

import guard_core as g
import repository as repo

PLANS = ("free", "once", "subscription", "custom", "community")
SCHEMA = """
CREATE TABLE authors(name TEXT PRIMARY KEY, pin BLOB NOT NULL, label TEXT NOT NULL);
CREATE TABLE releases(name TEXT, version TEXT, side TEXT, author TEXT, artifact BLOB,
  retired INTEGER DEFAULT 0, PRIMARY KEY(name,version,side));
CREATE TABLE grants(id TEXT PRIMARY KEY, name TEXT, side TEXT, plan TEXT,
  minimum TEXT, maximum TEXT, expires INTEGER, grace INTEGER, seats INTEGER, revoked INTEGER DEFAULT 0);
CREATE TABLE bindings(id TEXT, identity TEXT, PRIMARY KEY(id,identity));
CREATE TABLE challenges(nonce TEXT PRIMARY KEY, expires INTEGER);
CREATE TABLE events(time INTEGER, action TEXT, subject TEXT, detail TEXT);
CREATE TABLE reports(time INTEGER, name TEXT, version TEXT, description TEXT);
"""


class PaymentProvider(Protocol):
    """Future provider must validate settlement before local grant. No checkout endpoint."""
    def confirm_settlement(self, reference: str, product: str, plan: str) -> bool: ...


def initialize(home):
    g.require(not home.exists(), "Use a new authority directory")
    home.mkdir(mode=0o700, parents=True)
    g.new_key(home, "issuer")
    g.new_key(home, "vault")
    g.save(home / "authority.sqlite", b"")
    with database(home) as db:
        db.executescript(SCHEMA)


@contextmanager
def database(home):
    path = home / "authority.sqlite"
    g.require(path.is_file() and not path.is_symlink())
    db = sqlite3.connect(path)
    db.row_factory = sqlite3.Row
    try:
        with db:
            db.execute("BEGIN IMMEDIATE")
            yield db
    finally:
        db.close()


def log(db, action, subject, detail=""):
    db.execute("INSERT INTO events VALUES(?,?,?,?)", (g.now(), action, subject, detail))


def report_history(db, before):
    # Keep legacy reports and their four-column insert contract intact.
    db.execute("""CREATE TABLE IF NOT EXISTS report_reviews(
        report INTEGER PRIMARY KEY, fingerprint TEXT NOT NULL, disposition TEXT NOT NULL,
        reason TEXT NOT NULL, decided INTEGER NOT NULL)""")
    g.require(0 < before <= 2**63 - 1, "Invalid report cursor")
    rows = db.execute("""SELECT r.rowid AS id,r.time,r.name,r.version,r.description,
                         d.fingerprint,d.disposition,d.reason,d.decided
                         FROM reports AS r LEFT JOIN report_reviews AS d ON d.report=r.rowid
                         WHERE r.rowid<? ORDER BY r.rowid DESC LIMIT 500""", (before,))
    for row in rows:
        report = dict(row)
        fingerprint = report.pop("fingerprint")
        if fingerprint:
            g.require(fingerprint == report_digest(row), "Inconsistent report history")
        else:
            report["disposition"] = "open"
        yield report


def report_digest(row):
    return g.digest(repo.encode([row[key] for key in ("time", "name", "version", "description")]))


def resolve_report(db, number, disposition, reason):
    g.require(disposition in ("confirmed", "dismissed") and 0 < number < 2**63 - 1 and
              1 <= len(reason) <= 512 and reason.strip() and reason.isprintable(),
              "Invalid report decision")
    row = next(report_history(db, number + 1), None)
    g.require(row and row["id"] == number and row["disposition"] == "open", "Unknown or closed report")
    db.execute("INSERT INTO report_reviews VALUES(?,?,?,?,?)",
               (number, report_digest(row), disposition, reason, g.now()))
    log(db, "resolve-report", str(number), disposition)


def authorize_author(db, name, public, label):
    g.product(name, "0.0.0", "server")
    g.require(len(public) == 32 and 1 <= len(label) <= 80)
    db.execute("UPDATE releases SET retired=1 WHERE name=? AND author<>?", (name, g.digest(public)))
    db.execute("INSERT OR REPLACE INTO authors VALUES(?,?,?)", (name, public, label))
    log(db, "author", name, g.digest(public))


def publish(home, db, name, package):
    row = db.execute("SELECT pin FROM authors WHERE name=?", (name,)).fetchone()
    g.require(row, "Unknown author")
    fields = g.verified(row["pin"], g.PACKAGE, package)
    g.require(fields["name"] == name)
    key = g.secret(home, "vault").decrypt(bytes.fromhex(fields["sealed"]), g.OAEP)
    g.unpack(fields, key)
    db.execute("INSERT INTO releases VALUES(?,?,?,?,?,0)",
               (name, fields["version"], fields["side"], g.digest(row["pin"]), package))
    log(db, "publish", name, g.digest(package))


def version(value):
    g.require(re.fullmatch(repo.VERSION, value))
    return tuple(map(int, value.split(".")))


def grant(db, name, side, plan, minimum, maximum, expires, grace, seats):
    g.product(name, minimum, side)
    g.require(plan in PLANS and version(minimum) <= version(maximum) and
              (expires > g.now() or (expires == 0 and plan != "subscription")) and
              1 <= grace <= 604800 and 1 <= seats <= 10000)
    g.require(db.execute("SELECT 1 FROM authors WHERE name=?", (name,)).fetchone(), "Unknown product")
    identifier = secrets.token_hex(16)
    db.execute("INSERT INTO grants VALUES(?,?,?,?,?,?,?,?,?,0)",
               (identifier, name, side, plan, minimum, maximum, expires, grace, seats))
    log(db, "grant", identifier, plan)
    return identifier


def change(db, identifier, action, identity=None, previous=None, expires=0):
    row = db.execute("SELECT * FROM grants WHERE id=?", (identifier,)).fetchone()
    g.require(row and not row["revoked"], "Unknown or revoked license")
    if action == "revoke":
        db.execute("UPDATE grants SET revoked=1 WHERE id=?", (identifier,))
    elif action == "unbind":
        g.require(repo.DIGEST.fullmatch(identity))
        changed = db.execute("DELETE FROM bindings WHERE id=? AND identity=?", (identifier, identity))
        g.require(changed.rowcount == 1, "Installation not bound to this license")
    elif action == "renew":
        g.require(row["expires"] != 0, "Perpetual licenses do not require renewal")
        g.require(expires > max(row["expires"], g.now()))
        db.execute("UPDATE grants SET expires=? WHERE id=?", (expires, identifier))
    else:
        g.require(action in ("bind", "transfer") and repo.DIGEST.fullmatch(identity))
        if action == "transfer":
            g.require(previous != identity and db.execute(
                "DELETE FROM bindings WHERE id=? AND identity=?", (identifier, previous)).rowcount == 1)
        used = db.execute("SELECT count(*) FROM bindings WHERE id=?", (identifier,)).fetchone()[0]
        g.require(used < row["seats"], "Seat limit reached")
        db.execute("INSERT INTO bindings VALUES(?,?)", (identifier, identity))
    log(db, action, identifier, f"{previous or ''} {identity or ''} {expires}")


# ROCLIC
def rotate_issuer(home):
    with database(home) as db:
        identifier = secrets.token_hex(16)
        target = home / "issuers" / identifier
        fingerprint = g.new_key(target, "issuer")
        public = g.read(target / "issuer.pub")
        g.save(home / "issuer.pub", public, True)
        log(db, "rotate-issuer", fingerprint)
        return fingerprint


def signing_key(home):
    public = g.read(home / "issuer.pub")
    folder = home / "issuers"
    if folder.exists():
        for candidate in folder.iterdir():
            pin = candidate / "issuer.pub"
            if pin.is_file() and g.read(pin) == public:
                key = g.secret(candidate, "issuer")
                break
        else:
            key = g.secret(home, "issuer")
    else:
        key = g.secret(home, "issuer")
    g.require(key.public_key().public_bytes_raw() == public, "Issuer pin mismatch")
    return key


def issue(home, data):
    req = repo.decode(data)
    g.require(isinstance(req, dict) and set(req) == {
        "public", "proof", "nonce", "time", "license", "name", "version", "side"})
    signature = bytes.fromhex(req.pop("proof"))
    public = bytes.fromhex(req["public"])
    key = g.rsa_key(public)
    key.verify(signature, g.REQUEST + repo.encode(req), g.PSS, hashes.SHA256())
    name, release, side = req["name"], req["version"], req["side"]
    g.product(name, release, side)
    stamp, identifier, nonce = g.now(), req["license"], req["nonce"]
    g.require(type(req["time"]) is int and abs(req["time"] - stamp) <= 60 and
              all(re.fullmatch("[0-9a-f]{32}", item) for item in (identifier, nonce)))
    identity = g.digest(public)
    with database(home) as db:
        issuer = signing_key(home)
        db.execute("DELETE FROM challenges WHERE expires<?", (stamp,))
        g.require(db.execute("INSERT OR IGNORE INTO challenges VALUES(?,?)",
                             (nonce, stamp + 121)).rowcount, "Repeated activation")
        row = db.execute("""SELECT grants.* FROM grants JOIN bindings USING(id)
                          WHERE id=? AND identity=? AND name=? AND side=?""",
                         (identifier, identity, name, side)).fetchone()
        artifact = db.execute("""SELECT artifact FROM releases WHERE
                              name=? AND version=? AND side=? AND retired=0""",
                              (name, release, side)).fetchone()
        fields = dict(name=name, version=release, side=side, license=identifier,
                      identity=identity, issued=stamp, nonce=nonce)
        if (not row or row["revoked"] or not artifact or
                (row["expires"] and row["expires"] <= stamp) or
                not version(row["minimum"]) <= version(release) <= version(row["maximum"])):
            log(db, "denied", identifier, identity)
            return g.signed(issuer, g.DENIAL, fields)
        package = artifact["artifact"]
        pin = db.execute("SELECT pin FROM authors WHERE name=?", (name,)).fetchone()["pin"]
        metadata = g.verified(pin, g.PACKAGE, package)
        g.require(all(metadata[k] == fields[k] for k in ("name", "version", "side")))
        content = g.secret(home, "vault").decrypt(bytes.fromhex(metadata["sealed"]), g.OAEP)
        until = min(stamp + row["grace"], row["expires"] or stamp + row["grace"])
        lease = g.signed(issuer, g.LEASE, dict(fields, until=until, hash=g.digest(package),
                         wrapped=key.encrypt(content, g.OAEP).hex()))
        log(db, "activation", identifier, f"{identity} {release} {until}")
        return len(lease).to_bytes(4, "big") + lease + package


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass  # Never log URLs, tokens or request bodies.

    def do_POST(self):
        server = self.server
        if not server.admit(self.client_address[0]):
            self.send_error(429)
            return
        try:
            size = int(self.headers["Content-Length"])
            g.require(self.path == "/v1/activate" and 0 < size <= 4096 and
                      not self.headers.get("Transfer-Encoding") and
                      len(self.headers.get_all("Content-Length")) == 1)
            body = self.rfile.read(size)
            g.require(len(body) == size)
            result = issue(server.home, body)
        except (ValueError, TypeError, KeyError, OverflowError, RecursionError, InvalidSignature):
            with database(server.home) as db:
                log(db, "invalid-request", "")
            self.send_error(400)
            return
        except (OSError, sqlite3.Error):
            self.send_error(503)
            return
        self.send_response(200)
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Type", "application/octet-stream")
        self.send_header("Content-Length", str(len(result)))
        self.end_headers()
        self.wfile.write(result)


class Authority(HTTPServer):
    def __init__(self, home, port, rate=120):
        g.require(1 <= rate <= 10000)
        self.clock = time.monotonic
        self.home, self.rate = home, rate
        self.attempts = {}
        self.recent = deque()
        super().__init__(("127.0.0.1", port), Handler)

    def admit(self, address):
        """Count admitted attempts in (now - 60, now] on the single HTTPServer thread."""
        now = self.clock()
        while self.recent and self.recent[0][0] <= now - 60:
            _, previous = self.recent.popleft()
            self.attempts[previous] -= 1
            if not self.attempts[previous]:
                del self.attempts[previous]
        count = self.attempts.get(address, 0)
        if count >= self.rate or len(self.recent) >= 65536 or (not count and len(self.attempts) >= 4096):
            return False
        self.recent.append((now, address))
        self.attempts[address] = count + 1
        return True

    def get_request(self):
        sock, address = super().get_request()
        sock.settimeout(5)
        return sock, address
# ROCLIC
