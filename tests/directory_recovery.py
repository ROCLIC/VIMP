# ROCLIC
"""Exercise directory recovery with the installed CLI contract and a live WAL writer."""
from contextlib import closing
import json
import os
from pathlib import Path
import secrets
import subprocess
import sys


def exercise_recovery(root):
    from directory_store import DirectoryStore
    from operator_auth import OperatorAuth
    from panel_roles import Access
    from player_auth import PlayerAuth
    import directory_backup

    services = Path(directory_backup.__file__).parent
    source, image, target = [root / f"puerto á {name}.db" for name in ("live", "image", "new")]

    def invoke(*args, fail=False, tool="directory_backup.py"):
        result = subprocess.run([sys.executable, "-B", services / tool, *args],
                                capture_output=True, timeout=10)
        assert result.returncode == int(fail), result.stderr
        assert b"Traceback" not in result.stderr
        return result.stdout

    def cli(*args, fail=False):
        return invoke("--database", target, *args, fail=fail, tool="directory_server.py")

    store = DirectoryStore(source)
    token = store.enroll("dock", "Puerto", "127.0.0.1", 30120, private=True)
    store.issue_access("dock")
    store.set_language("dock", "es")
    assert store.heartbeat(token, 2, 8, True)
    store.change_allowlist("dock", "allow", name="guest", operator="cli")
    store.change_allowlist("dock", "restrict", operator="cli")
    store.ban("dock", "guest", 600, operator="cli")
    store.threshold("dock", 88)
    auth, rights, players = OperatorAuth(store), Access(store), PlayerAuth(store)
    password = secrets.token_urlsafe(22)
    auth.set_password("owner", password, role="moderator")
    with closing(store.connect()) as db, db:
        db.execute("INSERT INTO operator_rules VALUES('owner','logs',1)")
    session, csrf = auth.login("local", "owner", password)
    players.set_password("tester", password)
    player = players.login("local", "tester", password)["token"]
    profile = players.session(player, profile={"name": "Port", "mode": 2})
    players.issue_grant("tester", "recover", root / "code")
    with closing(store.connect()) as db:
        db.execute("BEGIN IMMEDIATE")
        db.execute("UPDATE servers SET name='pending'")
        report = json.loads(invoke("backup", source, image))
        db.rollback()
    assert auth.session(session) and players.session(player) == profile
    assert store.heartbeat(token, 3, 8, True)
    assert report["rows"]["player_profiles"] == 1
    content = image.read_bytes()
    for secret in (session, csrf, player, password, token):
        assert secret.encode() not in content and store.digest(secret) not in content
    with closing(store.connect()) as db:
        for table in ("player_accounts", "operators"):
            assert db.execute(f"SELECT verifier FROM {table}").fetchone()[0] not in content
    if os.name == "posix":
        assert image.stat().st_mode & 0o077 == 0

    # ROCLIC
    digest = ["--sha256", report["sha256"]]
    assert json.loads(invoke("verify", image, *digest)) == report
    invoke("backup", source, image, fail=True)
    invoke("restore", image, source, *digest, fail=True)
    invoke("restore", image, target, "--sha256", "0" * 64, fail=True)
    assert not target.exists()
    damaged = root / "damaged.db"
    damaged.write_bytes(content[:1024])
    invoke("verify", damaged, "--sha256", directory_backup.checksum(damaged), fail=True)
    (root / "reserved.db-wal").write_bytes(b"reserved")
    invoke("restore", image, root / "reserved.db", *digest, fail=True)
    invoke("--database", image, "list", tool="directory_server.py", fail=True)
    assert image.read_bytes() == content
    assert json.loads(invoke("restore", image, target, *digest))["credentials_reset"]
    restored = DirectoryStore(target)
    assert restored.ready() and not restored.heartbeat(token, 1, 8, True)
    state = json.loads(cli("overview"))
    server, = state["servers"]
    assert server["name"] == "Puerto" and not server["listed"] and not server["online"]
    assert state["activity"][0]["action"] == "restore"
    assert restored.allowlist("dock") == store.allowlist("dock")
    assert restored.blocked("dock", "guest") and restored.threshold("dock") == 88
    restored_auth, restored_players = OperatorAuth(restored), PlayerAuth(restored)
    assert not restored_auth.session(session) and not restored_players.session(player)
    assert not restored_auth.login("local", "owner", password)
    assert not restored_players.login("local", "tester", password)
    new_password = secrets.token_urlsafe(22)
    restored_auth.set_password("owner", new_password)
    restored_players.set_password("tester", new_password)
    assert restored_auth.login("local", "owner", new_password)
    assert Access(restored).rights("owner") == rights.rights("owner")
    login = restored_players.login("local", "tester", new_password)
    assert restored_players.session(login["token"]) == profile
    output = root / "presence"
    revision = str(server["revision"])
    cli("rotate", "dock", revision, image, fail=True)
    assert image.read_bytes() == content
    response = cli("rotate", "dock", revision, output)
    new_token = output.read_text(encoding="ascii")
    assert new_token.encode() not in response and restored.heartbeat(new_token, 1, 8, True)
    cli("rotate", "dock", revision, root / "stale", fail=True)
    assert not (root / "stale").exists() and restored.heartbeat(new_token, 1, 8, True)
    minimal = root / "minimal.db"
    bare = DirectoryStore(minimal)
    assert json.loads(invoke("backup", minimal, root / "minimal-copy.db"))["rows"]["operators"] == 0
    with closing(bare.connect()) as db:
        db.execute("ALTER TABLE servers ADD COLUMN future TEXT")
    invoke("backup", minimal, root / "future-copy.db", fail=True)
    assert not (root / "future-copy.db").exists()
    assert store.heartbeat(token, 1, 8, True)
# ROCLIC
