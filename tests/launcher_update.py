# ROCLIC
"""Signed Windows releases, real launcher and client, isolated loopback feed."""
import argparse
from http.server import BaseHTTPRequestHandler, HTTPServer
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import threading


class Feed(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_GET(self):
        assert self.path in ("/release.vimp", "/vimp-client.exe", "/vimp-launcher.exe")
        name = self.path[1:]
        data = (self.server.channel / name).read_bytes()
        header = self.headers.get("Range")
        offset = int(header.removeprefix("bytes=").removesuffix("-")) if header else 0
        self.send_response(206 if header else 200)
        if offset:
            self.send_header("Content-Range", f"bytes {offset}-{len(data)-1}/{len(data)}")
        self.send_header("Content-Length", str(len(data) - offset))
        self.end_headers()
        chunk = data[offset:]
        if name == self.server.interrupt:
            self.server.interrupt = ""
            chunk = chunk[:262144]
        self.server.requests.append((name, offset, len(chunk)))
        self.wfile.write(chunk)


def protected_release(binary, temp):
    tool = binary / "vimp-release.exe"
    vault = temp / "signing profile"
    pin = temp / "trusted.pub"
    channel = temp / "protected release"

    def invoke(*args, success=True):
        result = subprocess.run([tool, *args], capture_output=True, timeout=15)
        assert result.returncode == (0 if success else 1), result.stderr
        assert not result.stdout

    invoke("--init-protected", vault)
    invoke("--init-protected", vault, success=False)
    assert {f.name for f in vault.iterdir()} == {"update.pub", "release.dpapi"}
    assert (vault / "release.dpapi").stat().st_size > 32
    shutil.copyfile(vault / "update.pub", pin)
    invoke("--sign-protected", "42", binary, vault, channel)
    invoke("--verify", "42", channel, pin)
    invoke("--verify", "41", channel, pin, success=False)
    invoke("--verify", "42", channel, channel / "update.pub", success=False)
    invoke("--sign-protected", "42", binary, vault, channel, success=False)
    other = temp / "second identity"
    invoke("--init-protected", other)
    invoke("--verify", "42", channel, other / "update.pub", success=False)
    with (channel / "vimp-client.exe").open("ab") as stream:
        stream.write(b"changed")
    invoke("--verify", "42", channel, pin, success=False)
    shutil.copyfile(binary / "vimp-client.exe", channel / "vimp-client.exe")
    invoke("--verify", "42", channel, pin)
    (channel / "unexpected.txt").write_bytes(b"unexpected")
    invoke("--verify", "42", channel, pin, success=False)
    shutil.copyfile(other / "update.pub", vault / "update.pub")
    invoke("--sign-protected", "43", binary, vault, temp / "wrong", success=False)
    assert not (temp / "wrong").exists()
    (vault / "release.dpapi").write_bytes(b"corrupt")
    invoke("--sign-protected", "43", binary, vault, temp / "bad", success=False)
    assert not (temp / "bad").exists()


def exercise(binary, temp, server):
    protected_release(binary, temp)
    launcher, client = "vimp-launcher.exe", "vimp-client.exe"
    root = temp / "bin"
    root.mkdir()
    program = root / launcher
    for name in (client, launcher):
        shutil.copyfile(binary / name, root / name)
    seed = temp / "seed"
    seed.write_bytes(os.urandom(32))
    cache = root / ".vimp-updates"
    profile = temp / "profile" / "VIMP" / "launcher-servers.json"
    profile.parent.mkdir(parents=True)
    saved = json.dumps({"favorites": ["127.0.0.1:30120"], "history": ["127.0.0.1:30120"]}).encode()
    profile.write_bytes(saved)
    environment = dict(os.environ, LOCALAPPDATA=str(profile.parent.parent))
    origin = f"http://127.0.0.1:{server.server_port}"
    server.requests = []
    server.interrupt = ""

    def policy(enabled):
        (root / "updates.json").write_text(json.dumps({"automatic": enabled, "origin": origin}))

    def publish(serial, source=binary):
        channel = temp / str(serial)
        subprocess.run([binary / "vimp-release.exe", str(serial), source, seed, channel],
                       check=True, timeout=15)
        server.channel = channel
        return channel

    def check(expected=0, flag="--update-only"):
        server.requests.clear()
        result = subprocess.run([program, flag], timeout=20, env=environment)
        assert profile.read_bytes() == saved, "Update modified user profile"
        assert result.returncode == expected, (flag, result.returncode, expected, server.requests)
        return [row for row in server.requests if row[0] != "release.vimp"]

    def state():
        return json.loads((cache / "state.json").read_text())

    first = publish(1)
    key = root / "update.pub"
    shutil.copyfile(first / "update.pub", key)
    policy(True)
    key.write_bytes(os.urandom(32))
    assert check(4) == [] and not (cache / "state.json").exists()
    shutil.copyfile(first / "update.pub", key)
    policy(False)
    assert check() == [] and not server.requests
    policy(True)
    assert check() == [] and state()["active"] == 1
    assert check(flag="--verify-only") == [] and not server.requests
    assert check() == [] and len(server.requests) == 1
    second = publish(2)
    check()
    assert state() == {"previous": 1, "active": 2, "highest": 2}
    state_file = cache / "state.json"
    original = state_file.read_bytes()
    for changes in ({"active": 2.75}, {"previous": 2}, {"highest": -1}, {"highest": True},
                    {"previous": 0.25}, {"highest": 18446744073709551616}):
        malformed = json.dumps({**json.loads(original), **changes}).encode()
        state_file.write_bytes(malformed)
        for flag in ("--verify-only", "--update-only"):
            check(8, flag)
            assert not server.requests and state_file.read_bytes() == malformed
    state_file.write_bytes(original)
    check(flag="--verify-only")
    (cache / "2" / client).rename(cache / "2" / "missing")
    check(31, "--verify-only")
    (cache / "2" / "missing").rename(cache / "2" / client)
    with (cache / "2" / launcher).open("r+b") as changed:
        changed.write(b"XX")
    check(32, "--verify-only")
    # ROCLIC
    check(3)
    assert state()["active"] == 1 and state()["highest"] == 2
    check(flag="--verify-only")
    check(8)
    assert state()["active"] == 1
    source = temp / "new"
    source.mkdir()
    for name in (client, launcher):
        shutil.copyfile(binary / name, source / name)
    with (source / client).open("ab") as out:
        out.write(b"VIMP fixture")
    third = publish(3, source)
    server.interrupt = client
    assert check(5) == [(client, 0, 262144)]
    part = cache / (client + ".part")
    start = part.stat().st_size
    assert 0 < start <= 262144 and state()["active"] == 1
    size = (source / client).stat().st_size
    resumed = check()
    assert resumed == [(client, start, size - start)]
    assert state()["active"] == 3 and (cache / "3" / client).read_bytes() == (source / client).read_bytes()
    assert not part.exists() and not (cache / (client + ".tag")).read_bytes()
    print(f"resume={start} resumed={resumed} unchanged_launcher=0 manifest={server.requests[0][2]}")
    (source / client).write_bytes(b"invalid executable")
    bad = publish(4, source)
    check(7)
    assert state()["active"] == 3
    check(flag="--verify-only")
    with (bad / "release.vimp").open("ab") as out:
        out.write(b"altered")
    assert check(4) == []
    (bad / "release.vimp").write_bytes(b"unsigned")
    assert check(4) == []
    server.channel = third
    key.write_bytes(os.urandom(32))
    check(3, "--verify-only")
    shutil.copyfile(first / "update.pub", key)
    with (source / client).open("wb") as out:
        out.write((binary / client).read_bytes() + b"VIMP release 5")
    fifth = publish(5, source)
    with (fifth / client).open("r+b") as damaged:
        damaged.write(b"XX")
    check(6)
    assert state()["active"] == 3
    with (source / client).open("ab") as out:
        out.write(b"new")
    sixth = publish(6, source)
    downloads = check()
    assert downloads == [(client, 0, (sixth / client).stat().st_size)]
    assert state()["active"] == 6 and not part.exists()
    assert check() == [] and len(server.requests) == 1
    print(f"partial={downloads} unchanged_launcher=0 repeated_payload=0")
    with (source / launcher).open("ab") as out:
        out.write(b"VIMP launcher fixture")
    seventh = publish(7, source)
    downloads = check()
    assert downloads == [(launcher, 0, (seventh / launcher).stat().st_size)]
    assert state()["active"] == 7 and check(flag="--verify-only") == []
    print(f"partial={downloads} unchanged_client=0")
    assert all((root / name).read_bytes() == (binary / name).read_bytes() for name in (client, launcher))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", type=Path, required=True)
    with tempfile.TemporaryDirectory() as folder, HTTPServer(("127.0.0.1", 0), Feed) as http:
        thread = threading.Thread(target=http.serve_forever, daemon=True)
        thread.start()
        try:
            exercise(parser.parse_args().bin_dir.resolve(), Path(folder), http)
        finally:
            http.shutdown()
            thread.join()
# ROCLIC
