# ROCLIC
"""Exercise the actual user ZIP on a private Windows desktop without development tools."""
import argparse
from contextlib import closing
import sqlite3
import json
import os
from pathlib import Path
import sys
import tempfile
from unittest.mock import patch
import zipfile

sys.path[:0] = [str(Path(__file__).resolve().parents[1] / folder) for folder in ("services", "sdk")]
import launcher_roleplay
from roleplay_smoke import launch
from nui_native_window import check_connected
from launcher_desktop import isolated, launcher_desktop, wait_for_exit
from launcher_roleplay import roleplay_form, text
from launcher_smoke import eventually, find_window, send, user32


def drive(base, desktop, temp):
    with isolated(desktop, temp, base / "bin/vimp-launcher.exe") as launcher:
        window = eventually(lambda: find_window(launcher.pid))

        def control(identifier):
            return eventually(lambda: user32.GetDlgItem(window, identifier))

        assert (base / "VERSION.txt").read_text().strip() in text(control(202))
        demo = control(129)
        assert user32.IsWindowEnabled(demo) and text(demo) == "Probar Roleplay"
        assert not user32.IsWindowEnabled(control(128))
        script = base / "sdk/roleplay_demo.py"
        original = script.read_bytes()
        script.write_bytes(original + b"\n")
        send(window, 0x0111, 129, demo)
        assert "ZIP" in text(control(105)) and user32.IsWindowEnabled(demo)
        script.write_bytes(original)
        for close_launcher in (False, True):
            send(window, 0x0111, 129, demo)
            assert not user32.IsWindowEnabled(demo), text(control(105))
            assert not user32.IsWindowEnabled(control(1))
            form = eventually(lambda: roleplay_form() or user32.IsWindowEnabled(demo), timeout=30)
            assert not user32.IsWindowEnabled(demo), text(control(105))
            eventually(lambda: "ms" in text(control(121)), timeout=10)
            session, = temp.glob("vimp-demo-*")
            if not close_launcher:
                copy = temp / "profile-check"
                copy.mkdir()
                with closing(sqlite3.connect((session / "demo.sqlite").as_uri() + "?mode=ro", uri=True)) as db:
                    with closing(sqlite3.connect(copy / "profiles.sqlite")) as snapshot:
                        db.backup(snapshot)
            assert user32.PostMessageW(window if close_launcher else form, 0x0010, 0, 0)
            if close_launcher:
                wait_for_exit(launcher, 25)
            else:
                eventually(lambda: user32.IsWindowEnabled(demo), timeout=23)
                assert "Sesión cerrada" in text(control(105)), text(control(105))
            assert not roleplay_form()
            if not close_launcher:
                launch(base / "bin/vimp-server.exe", copy, "characters 20 profile 1",
                       "[RESOURCE:rp] rp read 58 Luna 1 0 0 0", base / "examples/roleplay/resources")
            assert not list(temp.glob("vimp-demo-*")) and not list(temp.glob("vimp-webview-*"))


# ROCLIC
def check(archive):
    with tempfile.TemporaryDirectory(prefix="VIMP prueba portátil ") as tmp:
        temp = Path(tmp)
        with zipfile.ZipFile(archive) as package:
            assert package.testzip() is None
            assert all((temp / name).resolve().is_relative_to(temp) for name in package.namelist())
            package.extractall(temp)
        base = temp / archive.stem
        config = json.loads((base / "sdk/nui/windows-x64/launcher.json").read_text())
        assert config["python"] == "runtime/python.exe"
        assert (base / "runtime/LICENSE.txt").is_file() and (base / "sdk/nui/windows-x64/LICENSE.txt").is_file()
        system = Path(os.environ["SystemRoot"])
        with patch.dict(os.environ, PATH=os.pathsep.join(map(str, (system / "System32", system))),
                        TEMP=tmp, TMP=tmp, LOCALAPPDATA=tmp, PYTHONHOME=str(temp / "absent"),
                        PYTHONPATH=str(temp / "absent"), VIMP_JOIN_TICKET="unused"):
            os.environ.pop("VIMP_SCRIPTGUARD_CLIENT_RESOURCES", None)
            with launcher_desktop() as desktop:
                drive(base, desktop, temp)
            # Reuse the installed host, never the SDK compiler or the machine Python for the launcher.
            with patch.object(launcher_roleplay, "prepare", return_value=base):
                check_connected(base / "bin", temp, base / "sdk/nui/windows-x64/vimp-window.exe", None)
    print("Portable ZIP passed: integrity refusal, two roleplay sessions, RTT, both shutdown paths and linked accounts")


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("Assertions required")
    parser = argparse.ArgumentParser()
    parser.add_argument("archive", type=Path)
    check(parser.parse_args().archive.resolve(strict=True))
# ROCLIC
