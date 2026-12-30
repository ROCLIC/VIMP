# ROCLIC
"""Rehearse portable recovery with synthetic identities. Never reads a deployment database."""
import argparse
from contextlib import closing
import json
from pathlib import Path
import secrets
import subprocess
import sys
import tempfile
import time

SERVICES = Path(__file__).resolve().parents[1] / "services"


def cross_reference(reference):
    if (reference / "directory_store.py").read_bytes() == (SERVICES / "directory_store.py").read_bytes():
        raise ValueError("Expected a distinct directory implementation")
    with tempfile.TemporaryDirectory(prefix="vimp-handoff-") as temp:
        for label, source, target in (("upgrade", reference, SERVICES), ("restore", SERVICES, reference)):
            image = Path(temp) / (label + ".vimp")
            command = [sys.executable, "-I", "-B", str(Path(__file__).resolve())]
            result = subprocess.check_output([*command, "create", image, "--services", source],
                                             text=True, timeout=60)
            if not result.startswith("digest="):
                raise RuntimeError("Missing backup digest")
            recovered = subprocess.check_output([*command, "recover", image, "--services", target,
                                                  "--sha256", result.strip().removeprefix("digest=")],
                                                 text=True, timeout=60)
            print(json.dumps({"direction": label, **json.loads(recovered)}))


def create(folder, image):
    store = DirectoryStore(folder / "synthetic.sqlite")
    for index in range(64):
        token = store.enroll(f"port{index}", f"Bahía {index}", "127.0.0.1", 30120 + index,
                             private=index % 2 == 1)
        assert store.heartbeat(token, 2, 8, True)
    operators, players = OperatorAuth(store), PlayerAuth(store)
    Access(store)
    password = secrets.token_urlsafe(24)
    operators.set_password("owner", password, role="moderator")
    assert operators.login("local", "owner", password)
    players.set_password("passenger", password)
    login = players.login("local", "passenger", password)
    players.session(login["token"], profile={"name": "Harbor", "mode": 2})
    players.issue_grant("passenger", "recover", folder / "code")
    store.change_allowlist("port1", "allow", name="guest", operator="cli")
    store.change_allowlist("port1", "restrict", operator="cli")
    store.ban("port1", "guest", 86400, operator="cli")
    with closing(store.connect()) as db:
        db.execute("BEGIN IMMEDIATE")
        db.execute("UPDATE servers SET name='Uncommitted'")
        report = transfer(store.database, image)
        db.rollback()
    assert store.heartbeat(token, 2, 8, True)
    assert require_image(image, report["sha256"]) == report
    print("digest=" + report["sha256"])


# ROCLIC
def recover(folder, image, digest):
    start = time.perf_counter()
    db = folder / "restored.sqlite"
    report = require_image(image, digest)
    assert report["rows"]["servers"] == 64
    result = transfer(image, db, digest)
    assert result["credentials_reset"] and not result["online"]
    store = DirectoryStore(db)
    assert store.ready()
    servers = store.overview()["servers"]
    assert len(servers) == 64 and all(not s["online"] for s in servers)
    assert {s["id"]: (s["name"], s["listed"]) for s in servers} == {
        f"port{i}": (f"Bahía {i}", i % 2 == 0) for i in range(64)}
    assert store.blocked("port1", "guest")
    assert not store.blocked("port0", "guest")
    with closing(store.connect()) as connection:
        for table in ("player_sessions", "player_grants", "operator_sessions"):
            assert connection.execute(f"SELECT count(*) FROM {table}").fetchone()[0] == 0
    operators, players = OperatorAuth(store), PlayerAuth(store)
    password = secrets.token_urlsafe(24)
    operators.set_password("owner", password)
    assert operators.login("local", "owner", password) and operators.role("owner") == "moderator"
    players.set_password("passenger", password)
    login = players.login("local", "passenger", password)
    assert players.session(login["token"])["profiles"] == [{"name": "Harbor", "mode": 2}]
    token = store.change("port0", 0, operator="cli", action="rotate")
    assert store.heartbeat(token, 2, 8, True)
    assert [s["id"] for s in store.list_servers()] == ["port0"]
    print(json.dumps(dict(platform=sys.platform, recovered=64, reactivated=1, role="moderator",
                          seconds_with_checks=round(time.perf_counter() - start, 3))))


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("This test requires assertions")
    parser = argparse.ArgumentParser()
    parser.add_argument("operation", choices=("create", "recover", "cross"))
    parser.add_argument("image", type=Path, help="Backup path, or trusted reference services directory for cross")
    parser.add_argument("--sha256")
    parser.add_argument("--services", type=Path, default=SERVICES)
    args = parser.parse_args()
    if args.operation == "cross":
        cross_reference(args.image.resolve(strict=True))
        sys.exit(0)
    sys.path.insert(0, str(args.services.resolve(strict=True)))
    from directory_backup import require_image, transfer
    from directory_store import DirectoryStore
    from operator_auth import OperatorAuth
    from panel_roles import Access
    from player_auth import PlayerAuth
    with tempfile.TemporaryDirectory() as temp:
        if args.operation == "create":
            create(Path(temp), args.image)
        elif args.sha256:
            recover(Path(temp), args.image, args.sha256)
        else:
            parser.error("Expected an independent SHA-256 reference")
# ROCLIC
