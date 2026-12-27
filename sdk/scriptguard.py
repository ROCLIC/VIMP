# ROCLIC
"""VIMP ScriptGuard SDK, local license administration and managed runtime."""
import argparse
import http.client
import json
import os
from pathlib import Path
import sqlite3
import subprocess
import sys
import tempfile
import ssl
import urllib.parse

from cryptography.exceptions import InvalidSignature, InvalidTag

import guard_authority as authority
import guard_core as g
import repository as repo

ERRORS = (OSError, ValueError, InvalidSignature, InvalidTag, KeyError, TypeError, OverflowError,
          http.client.HTTPException, sqlite3.Error, subprocess.SubprocessError, RecursionError)
SIDES = ("server", "client")


class AuthorityUnavailable(ConnectionError):
    """Transport outage. A cached grant still needs full verification."""


def exchange(origin, data):
    url = urllib.parse.urlsplit(origin)
    g.require(url.hostname and not url.username and not url.password and
              not url.query and not url.fragment and url.path in ("", "/"))
    if url.scheme == "https":
        connection = http.client.HTTPSConnection(url.hostname, url.port, timeout=5)
    else:
        g.require(url.scheme == "http" and url.hostname == "127.0.0.1", "HTTPS required")
        connection = http.client.HTTPConnection(url.hostname, url.port, timeout=5)
    try:
        connection.request("POST", "/v1/activate", repo.encode(data),
                           {"Content-Type": "application/json"})
        response = connection.getresponse()
        if response.status >= 500 or response.status == 429:
            raise ConnectionError("Authority unavailable")
        g.require(response.status == 200, "Activation request rejected")
        result = response.read(g.LIMIT + 8197)
        g.require(len(result) <= g.LIMIT + 8196)
        return result
    except ssl.SSLError:
        raise
    except (OSError, http.client.RemoteDisconnected, http.client.IncompleteRead) as error:
        raise AuthorityUnavailable("Cannot reach license authority") from error
    finally:
        connection.close()


def environment(home):
    return dict(os.environ, VIMP_SCRIPTGUARD_HOME=str(home.resolve()))


def cached(home, path):
    raw = g.read(path, g.LIMIT + 8196)
    lease, package = g.split(raw)
    denied = lease[64:].startswith(g.DENIAL)
    grant = g.verified(g.read(home / "issuer.pub"), g.DENIAL if denied else g.LEASE, lease)
    g.require(grant["identity"] == g.digest(g.read(home / "identity.pub")) and
              grant["name"] == path.parent.name)
    return grant, package, denied


def install(home, origin, tool, identifier, name, version, side, refresh=False):
    req = g.request(home, identifier, name, version, side)
    root = home / "resources"
    directory = root / name
    path = directory / "scriptguard.vsg"
    g.require(not root.is_symlink() and not directory.is_symlink() and
              not (directory / "resource.json").exists(), "Conflicting install directory")
    previous = cached(home, path) if path.exists() else None
    if previous:
        grant, package, denied = previous
        g.require(grant["side"] == side and authority.version(version) >=
                  authority.version(grant["version"]), "Downgrade or role change denied")
    result = exchange(origin, req)
    if result[64:].startswith(g.DENIAL):
        fields = g.verified(g.read(home / "issuer.pub"), g.DENIAL, result)
        g.require(all(fields[k] == req[k] for k in ("license", "nonce", "name", "version", "side"))
                  and fields["identity"] == g.digest(bytes.fromhex(req["public"])))
        if previous and identifier == grant["license"] and version == grant["version"] and not denied:
            g.save(path, len(result).to_bytes(4, "big") + result + package, True)
        raise ValueError("License denied")
    current = g.validate(home, result, req)
    if previous:
        g.require(current["issued"] >= grant["issued"], "Older lease denied")
    if refresh:
        g.require(previous and not denied and current["hash"] == g.digest(package))
        g.save(path, result, True)
    else:
        with tempfile.TemporaryDirectory(dir=home) as staging:
            candidate = Path(staging) / name / path.name
            g.save(candidate, result)
            subprocess.run([str(tool.resolve()), "guard-validate", candidate.parent, side],
                           check=True, env=environment(home))
            directory.mkdir(mode=0o700, parents=True, exist_ok=True)
            os.replace(candidate, path)
    return current["until"]


def describe(home, path):
    grant = g.validate(home, g.read(path, g.LIMIT + 8196))
    g.require(path.parent.name == grant["name"])
    return {k: grant[k] for k in ("name", "version", "side", "until", "hash")}


def synchronize(home, origin, side):
    paths = sorted((home / "resources").glob("*/scriptguard.vsg"))
    g.require(paths, "No protected installation")
    errors = []
    for path in paths:
        try:
            grant, _, denied = cached(home, path)
            g.require(not denied and grant["side"] == side, "Denied license or role mismatch")
            try:
                install(home, origin, None, grant["license"], grant["name"], grant["version"], side, True)
            except AuthorityUnavailable:
                describe(home, path)
                print(f"{grant['name']}: offline within signed grace", file=sys.stderr, flush=True)
        except ERRORS as error:
            errors.append(f"{path.parent.name} ({type(error).__name__})")
    if errors:
        raise ValueError("Refresh failed for " + ", ".join(errors))


def run(home, args):
    side = "server" if args.mode == "server" else "client"
    g.require(1 <= args.interval <= 3600)
    tail = args.arguments
    if tail and tail[0] == "--":
        tail = tail[1:]
    g.require("--resources" not in tail)
    synchronize(home, args.origin, side)
    env = environment(home)
    command = [str(args.executable.resolve()), *tail]
    if args.mode == "launcher":
        env["VIMP_SCRIPTGUARD_CLIENT_RESOURCES"] = str(home / "resources")
    else:
        command.extend(["--resources", str(home / "resources")])
    with subprocess.Popen(command, env=env) as child:
        try:
            while True:
                try:
                    return child.wait(timeout=args.interval)
                except subprocess.TimeoutExpired:
                    try:
                        synchronize(home, args.origin, side)
                    except ERRORS as exc:
                        print("ScriptGuard refresh failed:", type(exc).__name__, file=sys.stderr)
        finally:
            if child.poll() is None:
                child.terminate()


# ROCLIC
def parser():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--home", type=Path, required=True, help="Private directory for this role")
    commands = cli.add_subparsers(dest="action", required=True)

    def command(action, *fields):
        sub = commands.add_parser(action)
        for field in fields:
            if field == "side":
                sub.add_argument(field, choices=SIDES)
            elif field == "plan":
                sub.add_argument(field, choices=authority.PLANS)
            elif field in ("public", "source", "vault", "package", "author", "issuer", "executable"):
                sub.add_argument(field, type=Path)
            else:
                sub.add_argument(field)
        return sub

    command("init-author")
    command("init-authority")
    command("rotate-issuer")
    command("init-device", "author", "issuer")
    command("trust", "name", "public", "label")
    command("pin-author", "name", "public").add_argument("--replace", action="store_true")
    command("protect", "source", "side", "vault", "package").add_argument("--tool", type=Path, required=True)
    command("verify", "package")
    command("publish", "name", "package")
    command("retire", "name", "version", "side")
    grant = command("grant", "name", "side", "plan", "minimum", "maximum")
    grant.add_argument("--seats", type=int, default=1)
    grant.add_argument("--grace", type=int, default=86400, help="Offline seconds")
    grant.add_argument("--expires", type=int, default=0, help="Unix time")
    command("bind", "license", "identity")
    command("unbind", "license", "identity")
    command("transfer", "license", "previous", "identity")
    command("revoke", "license")
    command("renew", "license").add_argument("--expires", type=int, required=True)
    command("history")
    command("catalog")
    command("licenses")
    command("report", "name", "version", "description")
    command("reports").add_argument("--before", type=int, default=2**63 - 1)
    review = command("resolve-report")
    review.add_argument("number", type=int)
    review.add_argument("disposition", choices=("confirmed", "dismissed"))
    review.add_argument("reason")
    server = command("serve")
    server.add_argument("--port", type=int, default=8765)
    server.add_argument("--rate", type=int, default=120)
    command("install", "origin", "license", "name", "version", "side").add_argument(
        "--tool", type=Path, required=True)
    command("status")
    command("sync", "origin", "side")
    start = command("run", "origin", "mode", "executable")
    start.add_argument("--interval", type=int, default=300)
    start.add_argument("arguments", nargs=argparse.REMAINDER)
    return cli


def administer(home, a):
    with authority.database(home) as db:
        if a.action == "trust":
            authority.authorize_author(db, a.name, g.read(a.public), a.label)
        elif a.action == "publish":
            authority.publish(home, db, a.name, g.read(a.package, g.LIMIT))
        elif a.action == "retire":
            g.require(db.execute("UPDATE releases SET retired=1 WHERE name=? AND version=? AND side=?",
                                 (a.name, a.version, a.side)).rowcount == 1)
            authority.log(db, "retire", a.name, a.version + " " + a.side)
        elif a.action == "grant":
            print(authority.grant(db, a.name, a.side, a.plan, a.minimum, a.maximum,
                                  a.expires, a.grace, a.seats))
        elif a.action in ("bind", "unbind", "transfer", "revoke", "renew"):
            authority.change(db, a.license, a.action, getattr(a, "identity", None),
                             getattr(a, "previous", None), getattr(a, "expires", 0))
        elif a.action == "reports":
            for report in authority.report_history(db, a.before):
                print(json.dumps(report))
        elif a.action == "resolve-report":
            authority.resolve_report(db, a.number, a.disposition, a.reason)
        elif a.action == "report":
            g.require(1 <= len(a.description) <= 2048 and a.description.strip() and db.execute(
                "SELECT 1 FROM releases WHERE name=? AND version=?", (a.name, a.version)).fetchone())
            db.execute("INSERT INTO reports VALUES(?,?,?,?)", (g.now(), a.name, a.version, a.description))
            authority.log(db, "report", a.name, a.version)
        else:
            query = {
                "catalog": """SELECT name,version,side,label,author FROM releases
                              JOIN authors USING(name) WHERE retired=0 ORDER BY name,version""",
                "history": "SELECT * FROM events ORDER BY rowid DESC LIMIT 500",
                "licenses": "SELECT * FROM grants LEFT JOIN bindings USING(id)"
            }[a.action]
            for row in db.execute(query):
                print(json.dumps(dict(row)))


def main():
    a = parser().parse_args()
    home = a.home.resolve()
    if a.action == "init-author":
        print(g.new_key(home, "author"))
    elif a.action == "init-authority":
        authority.initialize(home)
    elif a.action == "rotate-issuer":
        print(authority.rotate_issuer(home))
    elif a.action == "init-device":
        g.require(not home.exists(), "Use a new device directory")
        for role in ("author", "issuer"):
            data = g.read(getattr(a, role))
            g.require(len(data) == 32)
            g.save(home / (role + ".pub"), data)
        print(g.new_key(home, "identity"))
    elif a.action == "pin-author":
        g.product(a.name, "0.0.0", "server")
        pin = g.read(a.public)
        g.require(len(pin) == 32)
        path = home / "authors" / (a.name + ".pub")
        if a.replace:
            g.require(path.is_file() and not path.is_symlink(), "Missing existing author pin")
        else:
            g.require(not path.exists(), "Verify the new pin and use --replace to rotate")
        g.save(path, pin, a.replace)
        print(g.digest(pin))
    elif a.action == "protect":
        print(g.protect(home, a.source, a.tool, a.vault, a.side, a.package))
    elif a.action == "verify":
        package = g.read(a.package, g.LIMIT)
        fields = g.verified(g.read(home / "author.pub"), g.PACKAGE, package)
        g.product(fields["name"], fields["version"], fields["side"])
        print(fields["name"], fields["version"], fields["side"], g.digest(package))
    elif a.action == "serve":
        with authority.Authority(home, a.port, a.rate) as server:
            print("ScriptGuard loopback port", server.server_port, flush=True)
            server.serve_forever()
    elif a.action == "install":
        print("Verified until", install(home, a.origin, a.tool, a.license, a.name, a.version, a.side))
    elif a.action == "status":
        status = 0
        paths = sorted((home / "resources").glob("*/scriptguard.vsg"))
        if not paths:
            print(json.dumps(dict(state="empty")))
        for path in paths:
            try:
                grant, _, denied = cached(home, path)
                if denied or g.now() >= grant["until"]:
                    state = "denied" if denied else "expired"
                    print(json.dumps(dict(name=grant["name"], state=state)))
                    status = 1
                else:
                    print(json.dumps(dict(describe(home, path), state="valid")))
            except ERRORS:
                print(json.dumps(dict(name=path.parent.name, state="invalid")))
                status = 1
        return status
    elif a.action == "sync":
        synchronize(home, a.origin, a.side)
    elif a.action == "run":
        g.require(a.mode in (*SIDES, "launcher"))
        return run(home, a)
    else:
        administer(home, a)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except ERRORS as error:
        message = str(error) if type(error) is ValueError else type(error).__name__
        sys.exit("ScriptGuard: " + message[:160])
# ROCLIC
