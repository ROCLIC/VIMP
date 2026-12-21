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
                set_text(control(114), password + "x")
                submit()
                assert sessions() == 0 and "No se pudo" in text(control(105))
                set_text(control(114), password)
                submit()
                assert sessions() == 1 and text(control(115)) == "Cerrar sesión"
                assert not user32.IsWindowEnabled(control(107))
                submit()
                assert sessions() == 0 and text(control(115)) == "Iniciar sesión"
                assert user32.IsWindowEnabled(control(107))
                assert user32.PostMessageW(window, 0x0010, 0, 0)
                assert process.wait(timeout=5) == 0
            finally:
                stop(process)
                service.shutdown()
    print("Launcher checked login failure, account isolation, verification and logout")


if __name__ == "__main__":
    main()
# ROCLIC
