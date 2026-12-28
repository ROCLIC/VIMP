# ROCLIC
"""End-to-end ScriptGuard checks. All credentials and network endpoints are ephemeral."""
import argparse
from contextlib import contextmanager
import errno
import json
import ssl
from unittest.mock import patch
import os
from pathlib import Path
import socket
import subprocess
import sys
import tempfile
import threading

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "sdk"))
import scriptguard as sdk
import guard_core as g
import guard_authority as authority


def invoke(*command, ok=True, env=None):
    result = subprocess.run(command, capture_output=True, text=True, errors="replace",
                            timeout=30, env=env)
    output = result.stdout + result.stderr
    if (result.returncode == 0) != ok:
        raise AssertionError((command[0:6], result.returncode, output[-1500:]))
    return output.strip()


def rejected(function, *args):
    try:
        function(*args)
    except sdk.ERRORS:
        return
    raise AssertionError(f"Unexpected acceptance by {function.__name__}")


@contextmanager
def local(home, rate=120, clock=None):
    with authority.Authority(home, 0, rate) as http:
        if clock is not None:
            http.clock = clock
        thread = threading.Thread(target=http.serve_forever, daemon=True)
        thread.start()
        try:
            yield f"http://127.0.0.1:{http.server_port}"
        finally:
            http.shutdown()
            thread.join()


def cli(home, *args, ok=True):
    return invoke(sys.executable, "-B", ROOT / "sdk/scriptguard.py", "--home", home, *args, ok=ok)


def exercise(root, binary):
    suffix = ".exe" if os.name == "nt" else ""
    tool = binary / ("vimp-resource" + suffix)
    server = binary / ("vimp-server" + suffix)
    author, vault, device, other = (root / name for name in ("author", "vault", "device", "other"))
    source = root / "source" / "harbor"
    source.mkdir(parents=True)
    manifest = dict(name="harbor", script="server.lua", clientScript="client.lua",
                    sharedScript="shared.lua", files=["notice.txt"], version="1.0.0")
    (source / "shared.lua").write_text("function title() return 'ok' end")
    (source / "server.lua").write_text('function on_start() console.info("protected-server-" .. title()) end')
    (source / "client.lua").write_text('function on_start() console.info("protected-client-" .. title()) end')
    (source / "notice.txt").write_text("private-asset")
    (source / "resource.json").write_text(json.dumps(manifest))
    assert "Passed harbor" in invoke(tool, "check", source.parent)
    print("PASS traditional Lua", flush=True)
    cli(author, "init-author")
    cli(vault, "init-authority")
    cli(vault, "trust", "harbor", author / "author.pub", "ROCLIC")
    fingerprint, second = (cli(d, "init-device", author / "author.pub", vault / "issuer.pub")
                           for d in (device, other))
    assert fingerprint != second and len(second) == 64
    assert "empty" in cli(device, "status")
    for private in (author / "author.der", device / "identity.der", vault / "vault.der",
                    vault / "issuer.der", vault / "authority.sqlite"):
        if os.name != "nt":
            assert not private.stat().st_mode & 0o077
        else:
            acl = invoke("icacls.exe", private)
            assert "(I)" not in acl and "(F)" in acl, acl
    print("PASS private files and distinct identities", flush=True)

    def release(side, version):
        manifest["version"] = version
        (source / "resource.json").write_text(json.dumps(manifest))
        package = root / f"{side}-{version}.vsgp"
        cli(author, "protect", source, side, vault / "vault.pub", package, "--tool", tool)
        cli(author, "verify", package)
        cli(vault, "publish", "harbor", package)
        cli(vault, "publish", "harbor", package, ok=False)
        raw = g.read(package, g.LIMIT)
        assert all(item not in raw for item in (b"protected-server", b"private-asset",
                   g.read(author / "author.der"), g.read(vault / "issuer.der")))
        fields = g.verified(g.read(author / "author.pub"), g.PACKAGE, raw)
        key = g.secret(vault, "vault").decrypt(bytes.fromhex(fields["sealed"]), g.OAEP)
        payload = g.unpack(fields, key)
        assert set(payload["files"]) == {side + ".lua", "shared.lua", "notice.txt"}
        assert bytes.fromhex(payload["files"][side + ".lua"]) == (source / (side + ".lua")).read_bytes()
        rejected(g.unpack, fields, os.urandom(32))
        return key

    keys = {release("server", "1.0.0"), release("client", "1.0.0"), release("server", "1.1.0")}
    assert len(keys) == 3
    print("PASS immutable versions, AES-GCM, role separation and unique keys", flush=True)
    assert "1.1.0" in cli(vault, "catalog")
    cli(vault, "report", "harbor", "1.0.0", "lab report")
    first = json.loads(cli(vault, "reports"))
    assert first["description"] == "lab report" and first["disposition"] == "open"
    cli(vault, "report", "harbor", "1.0.0", "second report")
    rows = [json.loads(line) for line in cli(vault, "reports").splitlines()]
    assert json.loads(cli(vault, "reports", "--before", str(rows[0]["id"]))) == first
    case = str(first["id"])
    cli(vault, "resolve-report", case, "confirmed", " ", ok=False)
    cli(vault, "resolve-report", "999", "dismissed", "not present", ok=False)
    cli(vault, "resolve-report", case, "confirmed", "checked locally")
    cli(vault, "resolve-report", case, "dismissed", "changed mind", ok=False)
    rows = [json.loads(line) for line in cli(vault, "reports").splitlines()]
    assert [r["disposition"] for r in rows] == ["open", "confirmed"]
    assert rows[1]["reason"] == "checked locally" and rows[1]["decided"] > 0
    history = cli(vault, "history")
    assert history.count("resolve-report") == 1 and "checked locally" not in history
    assert "1.0.0" in cli(vault, "catalog")
    print("PASS report review, pagination, independent release state and private reasons", flush=True)
    free = cli(vault, "grant", "harbor", "server", "free", "1.0.0", "1.1.0")
    paid = cli(vault, "grant", "harbor", "client", "once", "1.0.0", "1.0.0")
    for identifier, identity in ((free, fingerprint), (paid, second)):
        cli(vault, "bind", identifier, identity)
    cli(vault, "bind", free, second, ok=False)
    cli(vault, "renew", paid, "--expires", str(g.now() + 3600), ok=False)
    with authority.database(vault) as db:
        assert db.execute("SELECT expires FROM grants WHERE id=?", (paid,)).fetchone()[0] == 0
    community = cli(vault, "grant", "harbor", "server", "community", "1.0.0", "1.0.0", "--seats", "2")
    for identity in (fingerprint, second):
        cli(vault, "bind", community, identity)
    cli(vault, "grant", "harbor", "server", "subscription", "1.0.0", "1.0.0", ok=False)
    env = sdk.environment(device)
    path = device / "resources/harbor/scriptguard.vsg"
    check = (tool, "check", device / "resources")
    with local(vault) as origin:
        def install(home, identifier, side="server", version="1.0.0", ok=True):
            return cli(home, "install", origin, identifier, "harbor", version, side,
                       "--tool", tool, ok=ok)
        install(device, community)
        cli(vault, "unbind", community, fingerprint)
        cli(vault, "unbind", community, fingerprint, ok=False)
        cli(vault, "unbind", community, "bad", ok=False)
        # An offline installation keeps its already issued lease until the next check.
        invoke(*check, env=env)
        cli(device, "sync", origin, "server", ok=False)
        invoke(*check, env=env, ok=False)
        with authority.database(vault) as db:
            seats = db.execute("SELECT identity FROM bindings WHERE id=?", (community,)).fetchall()
            assert [row[0] for row in seats] == [second]
            actions = db.execute("SELECT detail FROM events WHERE action='unbind' AND subject=?",
                                 (community,)).fetchall()
            assert len(actions) == 1 and fingerprint in actions[0][0]
            assert db.execute("SELECT revoked FROM grants WHERE id=?", (community,)).fetchone()[0] == 0
        cli(vault, "bind", community, fingerprint)
        install(device, community)
        invoke(*check, env=env)
        print("PASS individual seat release, signed denial, audit and seat reuse", flush=True)
        install(other, free, ok=False)
        install(device, free)
        install(other, paid, "client")
        assert "Passed harbor@1.0.0" in invoke(*check, env=env)
        assert "Passed harbor@1.0.0" in invoke(tool, "check-client", other / "resources",
                                               env=sdk.environment(other))
        invoke(tool, "check-client", device / "resources", env=env, ok=False)
        invoke(*check, env=sdk.environment(other), ok=False)
        assert "1.0.0" in cli(device, "status")
        print("PASS free, paid, multiple seats, ResourceManager, server/client ScriptRuntime", flush=True)
        if os.name == "nt":
            launcher_env = dict(sdk.environment(other), VIMP_SCRIPTGUARD_CLIENT_RESOURCES=str(other / "resources"))
            invoke(sys.executable, "-B", ROOT / "tests/launcher_connect.py", "--bin-dir",
                   binary, "--quick-only", env=launcher_env)
            print("PASS Windows launcher with protected client root", flush=True)
        req = g.request(device, free, "harbor", "1.0.0", "server")
        response = sdk.exchange(origin, req)
        g.validate(device, response, req)
        rejected(sdk.exchange, origin, req)
        rejected(sdk.exchange, origin, dict(req, nonce="0" * 32))
        rejected(sdk.exchange, "http://invalid.example", req)
        instant = 59.75
        with local(vault, 1, lambda: instant) as limited:
            sdk.exchange(limited, g.request(device, free, "harbor", "1.0.0", "server"))
            for instant in (60.0, 119.5):
                rejected(sdk.exchange, limited, g.request(device, free, "harbor", "1.0.0", "server"))
            instant = 119.75
            sdk.exchange(limited, g.request(device, free, "harbor", "1.0.0", "server"))
        print("PASS replay, forged requests, plaintext remote transport and rate limit rejection", flush=True)
        original = path.read_bytes()
        lease, package = g.split(original)
        # ROCLIC
        for offset in (4, len(lease) + 4, len(original) - 1):
            tampered = bytearray(original)
            tampered[offset] ^= 1
            g.save(path, tampered, True)
            invoke(*check, env=env, ok=False)
            cli(device, "status", ok=False)
        g.save(path, original, True)
        fields = g.verified(g.read(vault / "issuer.pub"), g.LEASE, lease)
        fields.update(issued=g.now() - 20, until=g.now() - 1)
        expired = g.signed(g.secret(vault, "issuer"), g.LEASE, fields)
        g.save(path, len(expired).to_bytes(4, "big") + expired + package, True)
        invoke(*check, env=env, ok=False)
        cli(device, "sync", origin, "server")
        assert "1.0.0" in invoke(*check, env=env)
        print("PASS altered bytes, invalid signatures, expired lease and renewal", flush=True)
        before = path.read_bytes()
        install(device, free, version="1.2.0", ok=False)
        assert path.read_bytes() == before
        install(device, free, version="1.1.0")
        install(device, free, ok=False)
        assert "1.1.0" in invoke(*check, env=env)
        assert not list(device.rglob("*.lua"))
        print("PASS authorized update, denied update preservation and downgrade prevention", flush=True)
    snapshot = path.read_bytes()
    assert "offline" in cli(device, "sync", origin, "server")
    for code in (errno.ENETUNREACH, errno.EHOSTUNREACH):
        with patch("http.client.HTTPConnection.request", side_effect=OSError(code, "offline")):
            sdk.synchronize(device, origin, "server")
    with patch("http.client.HTTPSConnection.request", side_effect=ssl.SSLError("TLS failure")):
        rejected(sdk.synchronize, device, "https://127.0.0.1", "server")
    with patch.object(sdk, "install", side_effect=OSError(errno.EIO, "storage failure")):
        rejected(sdk.synchronize, device, origin, "server")
    assert path.read_bytes() == snapshot
    print("PASS offline routing, TLS and storage failure isolation, perpetual license preservation", flush=True)
    config = json.loads((ROOT / "configs/server.json").read_text())
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", 0))
        config["port"] = sock.getsockname()[1]
    settings = root / "test.json"
    settings.write_text(json.dumps(config))
    options = ("--config", settings, "--run-for-ms", "700")
    output = cli(device, "run", origin, "server", server, "--", *options)
    assert "protected-server-ok" in output, output
    print("PASS offline managed dedicated server with real Lua output", flush=True)
    with local(vault) as origin:
        cli(vault, "transfer", free, fingerprint, second)
        cli(device, "sync", origin, "server", ok=False)
        invoke(*check, env=env, ok=False)
        cli(vault, "transfer", free, second, fingerprint)
        install(device, free, version="1.1.0")
        cli(vault, "revoke", free)
        cli(vault, "unbind", free, fingerprint, ok=False)
        cli(device, "sync", origin, "server", ok=False)
        invoke(*check, env=env, ok=False)
        assert g.split(path.read_bytes())[1] == g.split(snapshot)[1]
        log = cli(vault, "history")
        assert all(event in log for event in ("activation", "denied", "transfer", "revoke"))
        print("PASS transfer, revocation, signed denial and retained ciphertext", flush=True)
        subscription = cli(vault, "grant", "harbor", "server", "subscription", "1.1.0", "1.1.0",
                           "--expires", str(g.now() + 3600), "--grace", "3")
        cli(vault, "bind", subscription, fingerprint)
        cli(vault, "renew", subscription, "--expires", str(g.now() + 7200))
        install(device, subscription, version="1.1.0")
        out = invoke(server, "--config", settings, "--run-for-ms", "4200", "--resources",
                     device / "resources", env=env)
        assert "protected-server-ok" in out and "ScriptGuard" in out, out
        invoke(*check, env=env, ok=False)
        cli(device, "sync", origin, "server")
        cli(vault, "retire", "harbor", "1.1.0", "server")
        cli(device, "sync", origin, "server", ok=False)
        invoke(*check, env=env, ok=False)
        print("PASS subscription renewal, live expiry and version retirement", flush=True)
        backup = root / "legacy"
        backup.mkdir()
        (backup / "resource.json").write_text(json.dumps({"name": "legacy", "script": "main.lua",
                                                           "version": "1.0.0"}))
        (backup / "main.lua").write_text("function on_start() console.info('legacy-ready') end")
        artifact = root / "legacy.vsgp"
        partner = root / "partner"
        cli(partner, "init-author")
        cli(vault, "trust", "legacy", partner / "author.pub", "ROCLIC")
        cli(device, "pin-author", "legacy", partner / "author.pub")
        cli(partner, "protect", backup, "server", vault / "vault.pub", artifact, "--tool", tool)
        cli(vault, "publish", "legacy", artifact)
        custom = cli(vault, "grant", "legacy", "server", "custom", "1.0.0", "1.1.0")
        cli(vault, "bind", custom, fingerprint)
        cli(device, "install", origin, custom, "legacy", "1.0.0", "server", "--tool", tool)
        installed = device / "resources/legacy/scriptguard.vsg"
        before = installed.read_bytes()
        cli(device, "sync", origin, "server", ok=False)
        assert installed.read_bytes() != before
        assert "denied" in cli(device, "status", ok=False)
        assert "Passed legacy" in invoke(*check, "--entry", "legacy", env=env)
        old = g.read(vault / "issuer.pub")
        cli(vault, "rotate-issuer")
        assert old != g.read(vault / "issuer.pub")
        rejected(sdk.install, device, origin, tool, custom, "legacy", "1.0.0", "server")
        replacement = root / "replacement"
        new_id = cli(replacement, "init-device", partner / "author.pub", vault / "issuer.pub")
        cli(replacement, "pin-author", "legacy", partner / "author.pub")
        cli(vault, "transfer", custom, fingerprint, new_id)
        cli(replacement, "install", origin, custom, "legacy", "1.0.0", "server", "--tool", tool)
        assert "Passed legacy" in invoke(tool, "check", replacement / "resources",
                                         env=sdk.environment(replacement))
        rotated = root / "new-author"
        cli(rotated, "init-author")
        cli(vault, "trust", "legacy", rotated / "author.pub", "ROCLIC")
        cli(replacement, "sync", origin, "server", ok=False)
        invoke(tool, "check", replacement / "resources", env=sdk.environment(replacement), ok=False)
        (backup / "resource.json").write_text(json.dumps({"name": "legacy", "script": "main.lua",
                                                          "version": "1.1.0"}))
        updated = root / "legacy-next.vsgp"
        cli(rotated, "protect", backup, "server", vault / "vault.pub", updated, "--tool", tool)
        cli(vault, "publish", "legacy", updated)
        cli(replacement, "install", origin, custom, "legacy", "1.1.0", "server", "--tool", tool, ok=False)
        cli(replacement, "pin-author", "legacy", rotated / "author.pub", ok=False)
        cli(replacement, "pin-author", "legacy", rotated / "author.pub", "--replace")
        cli(replacement, "install", origin, custom, "legacy", "1.1.0", "server", "--tool", tool)
        assert "Passed legacy@1.1.0" in invoke(tool, "check", replacement / "resources",
                                               env=sdk.environment(replacement))
        assert g.digest(g.read(replacement / "identity.pub")) == new_id
        print("PASS refresh isolation, custom grant, issuer and author rotation", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", required=True, type=Path)
    with tempfile.TemporaryDirectory() as temporary:
        exercise(Path(temporary), parser.parse_args().bin_dir.resolve())
# ROCLIC
