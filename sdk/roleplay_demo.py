# ROCLIC
"""Open a disposable loopback-only roleplay session from the portable launcher."""
from contextlib import suppress
import json
import os
from pathlib import Path
import secrets
import socket
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
sys.path.extend([str(ROOT / "sdk"), str(ROOT / "services")])
from game_invite import issue
from private_file import create_private
from nui_preview import LauncherClosed, launcher_connection, preview, run_window


def demo(folder, metrics, connected):
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
        probe.bind(("127.0.0.1", 0))
        port = probe.getsockname()[1]
    config = folder / "server.json"
    config.write_text(json.dumps(dict(host="127.0.0.1", port=port, maxPlayers=1,
                                      startResources=["rp"])), encoding="ascii")
    key_path = folder / "join.key"
    key = secrets.token_bytes(32)
    with os.fdopen(create_private(key_path), "w", encoding="ascii") as stream:
        stream.write(key.hex())
    status = folder / "status.json"
    lease = folder / "active"
    lease.touch()
    example = ROOT / "examples/roleplay"
    bins = ROOT / "bin"
    if not connected():
        return
    log = folder / "startup.log"
    with log.open("wb") as output:
        server = subprocess.Popen([bins / "vimp-server.exe", "--config", config, "--world", "empty",
                                   "--resources", example / "resources", "--resource-db", folder / "demo.sqlite",
                                   "--command", "rp:run", "--command-arg", "characters 20 create 1 Luna",
                                   "--join-key", key_path, "--status-file", status, "--supervisor-lease", lease],
                                  cwd=folder, creationflags=subprocess.CREATE_NO_WINDOW,
                                  stdin=subprocess.DEVNULL, stdout=output, stderr=subprocess.DEVNULL)
        # ROCLIC
    try:
        deadline = time.monotonic() + 10
        while not status.exists() or b"[RESOURCE:rp] rp stored 0 Luna - -" not in log.read_bytes():
            if not connected():
                return
            if server.poll() is not None or time.monotonic() >= deadline:
                raise RuntimeError("Local server unavailable")
            time.sleep(0.05)
        name = "Visitante"
        ticket = issue(key, status, name, 30, account_id=20, local_port=port)
        renewed = 0

        def active():
            nonlocal renewed
            if not connected():
                return False
            if server.poll() is not None:
                raise RuntimeError("Local server stopped")
            if time.monotonic() >= renewed:
                lease.touch()
                renewed = time.monotonic() + 3
            return True

        with preview(bins / "vimp-resource.exe", example / "client/rp", bridge=True,
                     live=(bins / "vimp-client.exe", port, name), ticket=ticket,
                     supervised=True, launcher_rtt=metrics, connected=active) as (url, host):
            run_window(ROOT / "sdk/nui/windows-x64/vimp-window.exe", url, host, connected=active)
    finally:
        lease.unlink(missing_ok=True)
        try:
            server.wait(timeout=4)
        except subprocess.TimeoutExpired:
            server.kill()
            server.wait()
            raise
        if server.returncode:
            raise RuntimeError("Local server failed")


if __name__ == "__main__":
    connection = launcher_connection(sys.argv[1])
    if sys.stdin.buffer.readline(2) != b"\n" or sys.stdin.buffer.readline(2) != b"\n":
        raise ValueError("The demo does not accept credentials")
    with tempfile.TemporaryDirectory(prefix="vimp-demo-") as temp, suppress(LauncherClosed):
        demo(Path(temp), sys.argv[1], connection)
# ROCLIC
