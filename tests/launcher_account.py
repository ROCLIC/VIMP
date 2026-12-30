# ROCLIC
"""Authenticate the installed Windows launcher against an isolated directory."""
import argparse
from contextlib import closing
from ctypes import cast, create_unicode_buffer, c_void_p
import json
import os
import socket
from pathlib import Path
import secrets
import subprocess
import sys
import tempfile
import threading

from launcher_catalog import check_catalog
from launcher_smoke import eventually, find_window, send, set_text, stop, user32


def text(control):
    value = create_unicode_buffer(512)
    send(control, 0x000D, len(value), cast(value, c_void_p).value)
    return value.value


def check_private_join(binary, root, window, control, service, store):
    from directory_server import AccountInvitations
    from presence_agent import sample

    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", 0))
        port = probe.getsockname()[1]
    key, status, bindings = root / "join.key", root / "status.json", root / "bindings.json"
    key.write_text(secrets.token_hex(32), encoding="ascii")
    bindings.write_text('{"visitor":20}', encoding="ascii")
    config = root / "local.json"
    config.write_text(json.dumps({"port": port, "host": "127.0.0.1", "logLevel": "info"}))
    resource = root / "resources" / "check"
    resource.mkdir(parents=True)
    (resource / "resource.json").write_text(json.dumps({
        "name": "check", "script": "main.lua", "serverPermissions": ["accounts"]
    }))
    (resource / "main.lua").write_text("""
function on_player_joined(id, name)
    if name == "visitor" and players.account(id) == 20 then console.info("account matched") end
end
""")
    lease, log = root / "lease", root / "server.log"
    lease.touch()
    with log.open("wb") as output:
        server = subprocess.Popen([binary / "vimp-server.exe", "--config", config, "--world", "empty",
                                   "--resources", resource.parent, "--status-file", status,
                                   "--join-key", key, "--supervisor-lease", lease], stdout=output,
                                  stderr=subprocess.STDOUT, cwd=root, creationflags=subprocess.CREATE_NO_WINDOW)
    pending, release = threading.Event(), threading.Event()
    try:
        eventually(lambda: status.exists() or server.poll() is not None)
        assert server.poll() is None, log.read_text()
        assert set(sample(status)) == {"players", "capacity", "online"}
        service.game = AccountInvitations(store, key, status, bindings)
        issue = service.game.invite
        issued = []

        def delayed(*args, **kwargs):
            response = issue(*args, **kwargs)
            issued.append(response["ticket"])
            pending.set()
            if not release.wait(4):
                raise ValueError("Test request stalled")
            return response

        def request():
            assert user32.IsWindowEnabled(control(127))
            send(window, 0x0111, 127, control(127))

        set_text(control(101), "127.0.0.2")
        set_text(control(102), str(port))
        request()
        assert "127.0.0.1" in text(control(105))
        set_text(control(101), "127.0.0.1")
        set_text(control(109), "manual")
        request()
        assert "manual" in text(control(105)) and send(control(109), 0x000E) == 6
        set_text(control(109), "")
        other = str(port % 65535 + 1)
        set_text(control(102), other)
        request()
        eventually(lambda: "fallido" in text(control(105)))
        set_text(control(102), str(port))
        for invalid in ({"name": "other"}, {"port": int(other)}, {"ticket": ""}, {"account": 20}):
            service.game.invite = lambda *a, **kw: dict(issue(*a, **kw), **invalid)
            request()
            eventually(lambda: user32.IsWindowEnabled(control(127)))
            assert "fallido" in text(control(105)) and user32.IsWindowEnabled(control(1))
        lease.touch()
        service.game.invite = delayed
        request()
        assert pending.wait(3) and not user32.IsWindowEnabled(control(1))
        set_text(control(102), other)
        set_text(control(102), str(port))
        release.set()
        eventually(lambda: user32.IsWindowEnabled(control(127)))
        assert "cancelada" in text(control(105)), text(control(105))
        assert user32.IsWindowEnabled(control(1))
        lease.touch()
        request()
        eventually(lambda: "account matched" in log.read_text(encoding="utf-8"))
        assert not user32.IsWindowEnabled(control(127))
        assert send(control(109), 0x000E) == 0 and text(control(103)) == "Sol"
        lease.unlink()
        assert server.wait(timeout=5) == 0
        eventually(lambda: user32.IsWindowEnabled(control(127)))
        output = log.read_text(encoding="utf-8")
        assert output.count("[AUTH] Session") == 1 and "verified for visitor" in output
        assert len(set(issued)) == 2 and all(ticket not in output for ticket in issued)
    finally:
        release.set()
        service.game = None
        stop(server)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", type=Path, required=True)
    parser.add_argument("--services", type=Path, required=True)
    parser.add_argument("--installed-sdk", action="store_true",
                        help="Require the local roleplay control of a complete installed distribution")
    args = parser.parse_args()
    if not __debug__:
        parser.error("Assertions required")
    sys.path.insert(0, str(args.services.resolve()))
    from directory_server import DirectoryHTTPServer
    from directory_store import DirectoryStore
    from operator_auth import OperatorAuth

    with tempfile.TemporaryDirectory(prefix="vimp-accounts-") as directory:
        root = Path(directory)
        store = DirectoryStore(root / "directory.sqlite")
        with DirectoryHTTPServer(("127.0.0.1", 0), store) as service:
            password = secrets.token_urlsafe(24)
            service.players.set_password("visitor", password)
            assert OperatorAuth(store).login("127.0.0.1", "visitor", password) is None
            origin = f"http://127.0.0.1:{service.server_port}"
            threading.Thread(target=service.serve_forever, daemon=True).start()
            info = subprocess.STARTUPINFO()
            info.dwFlags = subprocess.STARTF_USESHOWWINDOW
            # ROCLIC
            process = subprocess.Popen([args.bin_dir.resolve() / "vimp-launcher.exe"], cwd=root,
                                       env=dict(os.environ, LOCALAPPDATA=directory), startupinfo=info)
            try:
                window = eventually(lambda: find_window(process.pid))

                def control(identifier):
                    return eventually(lambda: user32.GetDlgItem(window, identifier))

                def submit():
                    send(window, 0x0111, 115, control(115))
                    eventually(lambda: user32.IsWindowEnabled(control(115)))
                    assert send(control(114), 0x000E) == 0

                def sessions():
                    with closing(store.connect()) as db:
                        return db.execute("SELECT count(*) FROM player_sessions").fetchone()[0]

                assert not user32.IsWindowEnabled(control(127))
                if args.installed_sdk:
                    assert not user32.IsWindowEnabled(control(128))
                else:
                    assert not user32.GetDlgItem(window, 128)
                set_text(control(107), origin)
                set_text(control(113), "visitor")
                for field, value in ((107, "http://127.0.0.1:1"), (113, "other")):
                    set_text(control(114), password)
                    set_text(control(field), value)
                    assert send(control(114), 0x000E) == 0 and sessions() == 0
                set_text(control(107), origin)
                set_text(control(113), "visitor")
                set_text(control(114), password + "x")
                submit()
                assert sessions() == 0 and "No se pudo" in text(control(105))
                set_text(control(114), password)
                submit()
                assert sessions() == 1 and text(control(115)) == "Cerrar sesión"
                if args.installed_sdk:
                    eventually(lambda: user32.IsWindowEnabled(control(128)))
                for name, mode in (("Sol", 1), ("Luz", 2), ("Sol", 0)):
                    set_text(control(103), name)
                    send(control(104), 0x014E, mode)
                    send(window, 0x0111, 117, control(117))
                    eventually(lambda: user32.IsWindowEnabled(control(117)))
                    assert "Perfil guardado" in text(control(105))
                assert send(control(116), 0x0146) == 2
                assert not user32.IsWindowEnabled(control(107))
                check_private_join(args.bin_dir.resolve(), root, window, control, service, store)
                submit()
                assert not user32.IsWindowEnabled(control(127))
                assert sessions() == 0 and text(control(115)) == "Iniciar sesión"
                if args.installed_sdk:
                    assert not user32.IsWindowEnabled(control(128))
                assert user32.IsWindowEnabled(control(107))
                assert text(control(103)) == "Player"
                assert send(control(116), 0x0146) == 0
                service.players.set_password("other", password)
                set_text(control(113), "other")
                set_text(control(114), password)
                submit()
                assert sessions() == 1 and send(control(116), 0x0146) == 0
                submit()
                set_text(control(113), "visitor")
                set_text(control(114), password)
                submit()
                assert send(control(116), 0x0146) == 2
                for row, name, mode in ((0, "Luz", 2), (1, "Sol", 0)):
                    send(control(116), 0x014E, row)
                    send(window, 0x0111, (1 << 16) | 116, control(116))
                    assert text(control(103)) == name
                    assert send(control(104), 0x0147) == mode
                submit()
                assert sessions() == 0
                def apply_code(action, new_password):
                    output = root / (action + ".code")
                    service.players.issue_grant("guest", action, output)
                    set_text(control(113), "guest")
                    set_text(control(114), new_password)
                    set_text(control(125), output.read_text(encoding="ascii"))
                    send(window, 0x0111, 126, control(126))
                    eventually(lambda: user32.IsWindowEnabled(control(126)))
                    assert "Cuenta actualizada" in text(control(105))
                    assert send(control(125), 0x000E) == send(control(114), 0x000E) == 0
                    assert sessions() == 0
                    set_text(control(114), new_password)
                    submit()
                    assert sessions() == 1 and not user32.IsWindowEnabled(control(126))
                    submit()

                set_text(control(125), secrets.token_urlsafe(32))
                assert send(control(125), 0x000E) == 43
                set_text(control(113), "guest")
                assert send(control(125), 0x000E) == 0
                apply_code("register", secrets.token_urlsafe(24))
                apply_code("recover", secrets.token_urlsafe(24))
                check_catalog(window, control, text, store)
                assert user32.PostMessageW(window, 0x0010, 0, 0)
                assert process.wait(timeout=5) == 0
            finally:
                stop(process)
                service.shutdown()
    print("Launcher checked account isolation, local private admission, cancellation and logout")


if __name__ == "__main__":
    main()
# ROCLIC
