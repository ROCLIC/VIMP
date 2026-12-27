# ROCLIC
"""Authenticated player requests against the real directory, dedicated and client."""
import argparse
from contextlib import ExitStack, closing
import json
import os
import re
from pathlib import Path
import secrets
import socket
import sqlite3
import subprocess
import sys
import tempfile
import threading
import time
from urllib.error import HTTPError
from urllib.request import Request, urlopen

from directory_smoke import until
from load_smoke import stop
from roleplay_smoke import REFERENCE, launch

sys.path.insert(0, str(REFERENCE.parents[1] / "services"))
from directory_server import AccountInvitations, DirectoryHTTPServer
from directory_store import DirectoryStore
from game_invite import issue, read_key
from status_file import read_status
from player_auth import PlayerAuth


def check_bindings(root, store, key, status, bindings):
    backup = root / "bindings.backup"
    restored = root / "bindings.restored"
    invalid = root / "bindings.invalid"
    tool = [sys.executable, "-B", REFERENCE.parents[1] / "services/directory_server.py",
            "--database", root / "directory.sqlite"]

    def copy(action, source, target, *options, ok=True):
        result = subprocess.run([*tool, action, "--key", key, source, target, *options],
                                capture_output=True, text=True, timeout=8)
        assert (result.returncode == 0) == ok, (action, result.returncode)
        assert read_key(key).hex() not in result.stdout + result.stderr
        if not ok:
            assert not result.stdout
        return result.stdout.strip()

    tag = copy("bindings-backup", bindings, backup)
    assert re.fullmatch("[0-9a-f]{64}", tag)
    expected = backup.read_bytes()
    assert json.loads(expected) == {"alice": 20, "bob": 21}
    if os.name != "nt":
        assert not backup.stat().st_mode & 0o077
    copy("bindings-backup", bindings, backup, ok=False)
    assert backup.read_bytes() == expected
    copy("bindings-restore", backup, restored, ok=False)
    invalid.write_text('{"bob":20,"alice":21}')
    copy("bindings-restore", invalid, restored, "--tag", tag, ok=False)
    assert not restored.exists()
    other = root / "other.key"
    other.write_text(secrets.token_hex(32), encoding="ascii")
    other.chmod(0o600)
    for secret, source, approval in ((key, invalid, tag), (other, backup, tag), (key, backup, "")):
        try:
            AccountInvitations(store, secret, status, source, expected_tag=approval)
        except ValueError:
            continue
        raise AssertionError("Unapproved mapping accepted")
    assert copy("bindings-restore", backup, restored, "--tag", tag) == tag
    assert restored.read_bytes() == expected
    return AccountInvitations(store, key, status, restored, expected_tag=tag)


def live_ui(tool, client, port, ticket, lease, browser_path):
    from playwright.sync_api import expect, sync_playwright
    from nui_bridge_smoke import preview, fragmented_rejection

    with ExitStack() as stack:
        done = threading.Event()

        def renew():
            while not done.wait(2):
                os.utime(lease)

        renewal = threading.Thread(target=renew, daemon=True)
        renewal.start()
        stack.callback(renewal.join, 3)
        stack.callback(done.set)
        runtime = stack.enter_context(sync_playwright())
        browser = runtime.chromium.launch(executable_path=browser_path, headless=True)
        stack.callback(browser.close)
        errors = []

        def open_client(name, width):
            os.utime(lease)
            credential = ticket(name)
            url = stack.enter_context(preview(tool, REFERENCE / "client/rp", bridge=True,
                                              live=(client, port, name), ticket=credential))
            fragmented_rejection(url)
            page = browser.new_page(viewport={"width": width, "height": 900})
            page.on("pageerror", lambda error: errors.append(str(error)))
            page.goto(url, wait_until="domcontentloaded")
            expect(page.locator("#session")).to_have_text(re.compile(r"Sesión [1-9]\d*"))
            assert credential not in page.content() and credential not in url
            assert page.evaluate("document.documentElement.scrollWidth <= innerWidth")
            return page, page.locator("#session").inner_text().split()[1]

        seller, first = open_client("alice", 1100)
        buyer, second = open_client("bob", 390)
        seller.reload(wait_until="domcontentloaded")
        expect(seller.locator("#session")).to_have_text("Sesión " + first)
        seller.click("#characters")
        expect(seller.locator("#notice")).to_contain_text("Luna")
        for page, peer, button in ((seller, second, "offer"), (buyer, first, "accept")):
            os.utime(lease)
            page.fill("#peer", peer)
            page.fill("#seq", "1")
            page.fill("#price", "175")
            page.click("#" + button)
            expect(page.locator("#terms")).to_contain_text("175")
            page.fill("#price", "176")
            expect(page.locator("#review")).to_be_hidden()
            page.fill("#price", "175")
            page.click("#" + button)
            page.click("#confirm")
            expected = "Oferta" if button == "offer" else "Compra confirmada"
            for viewer in (seller, buyer):
                expect(viewer.locator("#notice")).to_contain_text(expected)
        for page, balance in ((seller, "175"), (buyer, "325")):
            page.click("#balance")
            expect(page.locator("#notice")).to_contain_text("Efectivo " + balance)
        for page, action, label in ((buyer, "purchases", "Compras"), (seller, "sales", "Ventas")):
            page.click("#" + action)
            expect(page.locator("#notice")).to_have_text(label + " · #1 · Agua · 175 créditos")
            assert page.evaluate("document.documentElement.scrollWidth <= innerWidth")
        assert not errors, errors


def check(bins, root, stack, live=False, browser_path=None):
    suffix = ".exe" if os.name == "nt" else ""
    server = bins / ("vimp-server" + suffix)
    client = bins / ("vimp-client" + suffix)
    launch(server, root, "inventory 20 add water 2", "[RESOURCE:rp] rp stored 0 0 2 0 0 0 0")
    launch(server, root, "economy 21 credit 500", "[RESOURCE:rp] rp stored 500 0 0 0 0 1 500")
    store = DirectoryStore(root / "directory.sqlite")
    auth = PlayerAuth(store)
    password = secrets.token_urlsafe(24)
    for name in ("alice", "bob", "guest"):
        auth.set_password(name, password)
    status = root / "status.json"
    key = root / "join.key"
    subprocess.run([sys.executable, REFERENCE.parents[1] / "services/game_invite.py", "keygen", key],
                   check=True, timeout=5)
    bindings = root / "accounts.json"
    for invalid in ('{"alice":1,"alice":2}', '{"alice":1,"bob":1}', '{"unknown":1}', '{"bob":true}'):
        bindings.write_text(invalid)
        try:
            AccountInvitations(store, key, status, bindings)
        except ValueError:
            continue
        raise AssertionError("Accepted invalid account bindings")
    bindings.write_text('{"alice":20,"bob":21}')
    game = AccountInvitations(store, key, status, bindings)
    if not live:
        game = check_bindings(root, store, key, status, bindings)
    http = stack.enter_context(DirectoryHTTPServer(("127.0.0.1", 0), store, game=game))
    thread = threading.Thread(target=http.serve_forever, daemon=True)
    thread.start()
    stack.callback(thread.join, 3)
    stack.callback(http.shutdown)

    def post(action, token=None, expected=200, **body):
        headers = {"Content-Type": "application/json"}
        if token:
            headers["Authorization"] = "Bearer " + token
        url = f"http://127.0.0.1:{http.server_port}/v1/player/{action}"
        try:
            response = urlopen(Request(url, json.dumps(body).encode(), headers), timeout=5)
        except HTTPError as exc:
            response = exc
        with response:
            assert response.code == expected, (action, response.code, expected)
            assert response.headers["Cache-Control"] == "no-store"
            return json.load(response)

    tokens = {name: post("login", name=name, password=password)["token"]
              for name in ("alice", "bob", "guest")}
    post("invite", expected=401)
    post("invite", tokens["guest"], expected=403)
    post("invite", tokens["bob"], expected=400, account=20)
    post("invite", tokens["alice"], expected=503)
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", 0))
        port = sock.getsockname()[1]
    config = json.loads((REFERENCE / "server.json").read_text(encoding="utf8"))
    config.update(port=port)
    path = root / "dedicated.json"
    path.write_text(json.dumps(config))
    lease, log = root / "lease", root / "dedicated.log"

    def start_private():
        lease.touch()
        with log.open("wb") as output:
            proc = subprocess.Popen([server, "--config", path, "--world", "empty", "--resources",
                                     REFERENCE / "resources", "--resource-db", root / "profiles.sqlite",
                                     "--status-file", status, "--join-key", key, "--supervisor-lease", lease],
                                    stdout=output, stderr=subprocess.STDOUT)
        stack.callback(stop, proc)
        until(lambda: proc.poll() is not None or
              (status.exists() and json.loads(read_status(status)).get("online") is True))
        assert proc.poll() is None, log.read_text()
        return proc

    proc = start_private()

    # ROCLIC
    def ticket(name):
        result = post("invite", tokens[name])
        assert result["name"] == name and len(result["ticket"]) == 112
        return result["ticket"]

    def command(name, text, marker, *, grant=None, topic="character", resources=None):
        os.utime(lease)
        credential = grant or ticket(name)
        execution = subprocess.run(
            [client, "--port", str(port), "--name", name, "--run-for-ms", "1100",
             "--resources", resources or REFERENCE / "client", "--command", "rp:" + topic,
             "--command-arg", text], env=dict(os.environ, VIMP_JOIN_TICKET=credential),
            capture_output=True, text=True, timeout=7)
        output = execution.stdout + execution.stderr
        assert credential not in output and tokens[name] not in output
        if marker is None:
            assert execution.returncode and "invitation is required" in output, output
        else:
            assert execution.returncode == 0 and "Disconnected cleanly" in output, output
            assert any(line.endswith("[RESOURCE:rp] rp " + marker) for line in output.splitlines()), (
                name, text, output, log.read_text()[-1600:])

    if live:
        command("alice", "create 1 Luna", "stored 0 Luna - -")
        live_ui(bins / ("vimp-resource" + suffix), client, port, ticket, lease, browser_path)
        until(lambda: log.read_text().count("Client requested disconnect") == 3)
        lease.unlink()
        assert proc.wait(timeout=5) == 0 and "Disabled " not in log.read_text()
        launch(server, root, "inventory 20 get", "[RESOURCE:rp] rp read 175 0 1 0 0 1 175")
        launch(server, root, "inventory 21 get", "[RESOURCE:rp] rp read 325 0 1 0 0 2 -175")
        print("Two authenticated Chromium clients settled one durable trade")
        return

    post("local-invite", expected=401, port=port)
    post("local-invite", tokens["guest"], expected=403, port=port)
    for invalid in (True, 0, 65536, str(port), None):
        post("local-invite", tokens["alice"], expected=400, port=invalid)
    post("local-invite", tokens["alice"], expected=400, account=21, port=port)
    post("local-invite", tokens["alice"], expected=503, port=port % 65535 + 1)
    local = post("local-invite", tokens["alice"], port=port)
    assert local["port"] == port and local["name"] == "alice" and len(local["ticket"]) == 112
    invite = local["ticket"]
    command("bob", "get", None, grant=invite)
    command("alice", "create 1 Luna", "stored 0 Luna - -", grant=invite)
    command("alice", "get", None, grant=invite)
    command("bob", "get", "read 0 - - -")
    command("bob", "20 select 1", "invalid")
    command("bob", "select 1", "denied")
    command("alice", "select 1", "stored 1 Luna - -")
    command("alice", "profile 1", "read 58 Luna 1 0 0 0")
    guest = issue(read_key(key), status, "alice", 30)
    command("alice", "get", "unbound", grant=guest)
    def connect(name):
        os.utime(lease)
        path = root / (name + ".log")
        with path.open("wb") as output:
            player = subprocess.Popen(
                [client, "--port", str(port), "--name", name, "--resources", REFERENCE / "client",
                 "--resource-console", "1", "--run-for-ms", "55000"],
                stdin=subprocess.PIPE, stdout=output, stderr=subprocess.STDOUT,
                env=dict(os.environ, VIMP_JOIN_TICKET=ticket(name)))
        stack.callback(stop, player)
        session = until(lambda: re.search(r"Handshake complete; session (\d+)", path.read_text()))
        return player, path, session[1]

    def send(player, text, marker):
        os.utime(lease)
        handle, path, _ = player
        before = path.stat().st_size
        handle.stdin.write((text + "\n").encode())
        handle.stdin.flush()
        try:
            until(lambda: marker.encode() in path.read_bytes()[before:])
        except AssertionError as exc:
            raise AssertionError((text, marker, path.read_text()[-1200:], log.read_text()[-1600:])) from exc

    alice = connect("alice")
    bob = connect("bob")
    seller, buyer = alice[2], bob[2]
    send(alice, "rp:trade status\nrp:trade session", f"rp session {seller}")
    until(lambda: "rp status 0 none" in alice[1].read_text())
    send(alice, "rp:trade " + "x" * 200, "Rejected input line")
    send(alice, f"rp:trade offer {buyer} 1 water 1\u20ac75", "Rejected input line")
    send(alice, f"rp:trade offer {seller} 1 water 175", "rp denied")
    send(alice, f"rp:trade offer {buyer} 1 water 501", "rp denied")
    send(alice, f"rp:trade offer {buyer} 1 water 175", f"rp offered {seller} 1 water 175")
    until(lambda: f"rp offered {seller} 1 water 175" in bob[1].read_text())
    send(bob, "rp:trade balance", "rp read 500 0 0 0 0 1 500")
    send(bob, f"rp:trade accept {seller} 1 water 1", "rp denied")
    send(alice, "rp:trade cancel 1", "rp cancelled 1")
    send(alice, "rp:trade sales", "rp sales none")
    send(bob, "rp:trade purchases", "rp purchases none")
    send(bob, f"rp:trade accept {seller} 1 water 175", "rp expired")
    send(alice, f"rp:trade offer {buyer} 2 water 175", f"rp offered {seller} 2 water 175")
    # A new purchase record is the last write. Exhaust the test resource quota to force rollback.
    with closing(sqlite3.connect(root / "profiles.sqlite")) as db:
        count = db.execute("SELECT count(*) FROM resource_values WHERE resource='rp'").fetchone()[0]
        with db:
            db.executemany("INSERT INTO resource_values(resource,key,value) VALUES('rp',?,?)",
                           [(f"fixture_{i}", b"x") for i in range(count, 128)])
        send(bob, f"rp:trade accept {seller} 2 water 175", "rp quota")
        send(alice, "rp:trade status", "rp status 2 pending")
        send(alice, "rp:trade sales", "rp sales none")
        send(bob, "rp:trade purchases", "rp purchases none")
        send(alice, "rp:trade balance", "rp read 0 0 2 0 0 0 0")
        send(bob, "rp:trade balance", "rp read 500 0 0 0 0 1 500")
        with db:
            db.execute("DELETE FROM resource_values WHERE resource='rp' AND key GLOB 'fixture_*'")
    send(bob, f"rp:trade accept {seller} 2 water 175", "rp paid 2")
    send(bob, f"rp:trade accept {seller} 2 water 175", "rp already_paid 2")
    send(alice, f"rp:trade offer {buyer} 2 water 175", "rp conflict")
    send(alice, "rp:trade balance", "rp read 175 0 1 0 0 1 175")
    send(bob, "rp:trade balance", "rp read 325 0 1 0 0 2 -175")
    send(alice, "rp:trade status", "rp status 2 paid")
    send(bob, "rp:trade purchases 20", "rp invalid")
    send(alice, "rp:trade purchases", "rp purchases none")
    send(bob, "rp:trade sales", "rp sales none")

    def disconnect(player):
        handle, path, _ = player
        handle.stdin.write(b"/quit\n")
        handle.stdin.close()
        assert handle.wait(timeout=6) == 0 and "Disconnected cleanly" in path.read_text(), path.read_text()

    send(alice, f"rp:trade offer {buyer} 3 water 175", f"rp offered {seller} 3 water 175")
    disconnect(bob)
    until(lambda: f"Client {buyer} disconnected" in log.read_text())
    bob = connect("bob")
    assert bob[2] != buyer
    send(bob, f"rp:trade accept {seller} 3 water 175", "rp expired")
    send(alice, "rp:trade status", "rp status 3 expired")
    disconnect(alice)
    disconnect(bob)
    lease.unlink()
    assert proc.wait(timeout=5) == 0
    assert "Disabled " not in log.read_text()
    launch(server, root, "characters 20 get", "[RESOURCE:rp] rp read 1 Luna - -")
    launch(server, root, "inventory 20 get", "[RESOURCE:rp] rp read 175 0 1 0 0 1 175")
    launch(server, root, "inventory 21 get", "[RESOURCE:rp] rp read 325 0 1 0 0 2 -175")
    launch(server, root, "admin 20 suspend 900 policy", "[RESOURCE:rp] rp stored suspended policy")
    proc = start_private()
    alice = connect("alice")
    for query in ("balance", "sales", "purchases"):
        send(alice, "rp:trade " + query, "rp denied")
    disconnect(alice)
    lease.unlink()
    assert proc.wait(timeout=5) == 0 and "Disabled " not in log.read_text()
    launch(server, root, "admin 20 restore 900", "[RESOURCE:rp] rp stored active -")
    # Restart with the same storage and fresh sessions. An expired proposal cannot replace a sale.
    proc = start_private()
    alice, bob = connect("alice"), connect("bob")
    send(alice, "rp:trade sales", "rp sales 2 water 175")
    send(bob, "rp:trade purchases", "rp purchases 2 water 175")

    def pay(vendor, customer, seq, price):
        terms = f"{seq} water {price}"
        send(vendor, f"rp:trade offer {customer[2]} {terms}", f"rp offered {vendor[2]} {terms}")
        send(customer, f"rp:trade accept {vendor[2]} {terms}", f"rp paid {seq}")

    pay(alice, bob, 4, 50)
    send(bob, "rp:trade purchases", "rp purchases 4 water 50 2 water 175")
    pay(bob, alice, 1, 10)
    pay(alice, bob, 5, 25)
    send(alice, "rp:trade sales", "rp sales 5 water 25 4 water 50")
    send(bob, "rp:trade purchases", "rp purchases 5 water 25 4 water 50")
    send(alice, "rp:trade purchases", "rp purchases 1 water 10")
    send(bob, "rp:trade sales", "rp sales 1 water 10")
    # Project the last sale back to the original five-field format.
    with closing(sqlite3.connect(root / "profiles.sqlite")) as db:
        sale = db.execute("SELECT value FROM resource_values WHERE resource='rp' AND key='trade_21'").fetchone()[0]
        end = 1
        for _ in range(5):
            end += 2 + sale[end + 1]
        assert 1 < end < len(sale)
        update = "UPDATE resource_values SET value=? WHERE resource='rp' AND key='trade_21'"
        with db:
            db.execute(update, (sale[:end + 1],))
        send(bob, "rp:trade sales", "rp invalid")
        with db:
            db.execute(update, (sale[:end],))
    send(bob, "rp:trade sales", "rp sales 1 water 10")
    send(bob, f"rp:trade offer {alice[2]} 2 water 10", f"rp offered {bob[2]} 2 water 10")
    send(bob, "rp:trade cancel 2", "rp cancelled 2")
    send(bob, "rp:trade sales", "rp sales 1 water 10")
    disconnect(alice)
    disconnect(bob)
    post("logout", tokens["alice"])
    post("invite", tokens["alice"], expected=401)
    lease.unlink()
    assert proc.wait(timeout=5) == 0 and "Disabled " not in log.read_text()
    print("Authenticated character ownership, two-party sales and durable balances passed")


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("Assertions required")
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", required=True, type=Path)
    parser.add_argument("--live-ui", action="store_true")
    parser.add_argument("--browser", type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="vimp-accounts-") as tmp, ExitStack() as cleanup:
        check(args.bin_dir.resolve(), Path(tmp), cleanup, args.live_ui, args.browser)
# ROCLIC
