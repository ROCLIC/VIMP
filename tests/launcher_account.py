# ROCLIC
"""Authenticate the installed Windows launcher against an isolated directory."""
import argparse
from contextlib import closing
from ctypes import cast, create_unicode_buffer, c_void_p
import os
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


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", type=Path, required=True)
    parser.add_argument("--services", type=Path, required=True)
    args = parser.parse_args()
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
                for name, mode in (("Sol", 1), ("Luz", 2), ("Sol", 0)):
                    set_text(control(103), name)
                    send(control(104), 0x014E, mode)
                    send(window, 0x0111, 117, control(117))
                    eventually(lambda: user32.IsWindowEnabled(control(117)))
                    assert "Perfil guardado" in text(control(105))
                assert send(control(116), 0x0146) == 2
                assert not user32.IsWindowEnabled(control(107))
                submit()
                assert sessions() == 0 and text(control(115)) == "Iniciar sesión"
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
    print("Launcher checked login failure, account isolation, verification and logout")


if __name__ == "__main__":
    main()
# ROCLIC
