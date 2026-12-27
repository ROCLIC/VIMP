# ROCLIC
import argparse
from contextlib import ExitStack
import json
import os
import pathlib
import select
import socket
import subprocess
import sys
import tempfile
import threading
import time

from directory_smoke import until
from load_smoke import stop


def issue_during_windows_status_replacement(snapshot, key):
    from ctypes import WinDLL, c_void_p, wintypes

    from game_invite import issue, read_key

    kernel32 = WinDLL("kernel32", use_last_error=True)
    create_file = kernel32.CreateFileW
    create_file.argtypes = (wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD, c_void_p,
                            wintypes.DWORD, wintypes.DWORD, wintypes.HANDLE)
    create_file.restype = wintypes.HANDLE
    close_handle = kernel32.CloseHandle
    close_handle.argtypes = (wintypes.HANDLE,)
    close_handle.restype = wintypes.BOOL
    handle = create_file(str(snapshot), 0x80000000, 0, None, 3, 0x80, None)
    assert handle != c_void_p(-1).value, "Could not lock the test status file"

    class StatusDuringReplacement:
        def open(self, mode):
            nonlocal handle
            try:
                return snapshot.open(mode)
            except PermissionError:
                assert handle is not None and close_handle(handle)
                handle = None
                raise

    try:
        ticket = issue(read_key(key), StatusDuringReplacement(), "Invited", 60)
        assert handle is None, "The Windows test did not exercise a real sharing violation"
        return ticket
    finally:
        if handle is not None:
            close_handle(handle)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", type=pathlib.Path, required=True)
    parser.add_argument("--services", type=pathlib.Path, required=True)
    parser.add_argument("--config", type=pathlib.Path, required=True)
    args = parser.parse_args()
    sys.path.insert(0, str(args.services.resolve()))
    from status_file import read_status

    suffix = ".exe" if os.name == "nt" else ""
    server = args.bin_dir / ("vimp-server" + suffix)
    client = args.bin_dir / ("vimp-client" + suffix)
    tool = [sys.executable, args.services / "game_invite.py"]
    with tempfile.TemporaryDirectory(prefix="vimp-invite-") as temporary, ExitStack() as cleanup:
        root = pathlib.Path(temporary)
        key = root / "test.join-key"
        subprocess.run(tool + ["keygen", key], check=True, timeout=5)
        assert subprocess.run(tool + ["keygen", key], capture_output=True, timeout=5).returncode == 1
        if os.name == "nt":
            descriptor = subprocess.check_output([
                "powershell.exe", "-NoProfile", "-NonInteractive", "-Command",
                "[System.IO.File]::GetAccessControl($env:VIMP_TEST_FILE)."
                "GetSecurityDescriptorSddlForm([System.Security.AccessControl.AccessControlSections]::Access)"
            ], env=dict(os.environ, VIMP_TEST_FILE=str(key)), text=True, timeout=10)
            assert descriptor.strip().endswith("D:P(A;;FA;;;OW)")
        else:
            assert key.stat().st_mode & 0o077 == 0
        linked = root / "linked.key"
        os.link(key, linked)
        from game_invite import read_key
        try:
            read_key(linked)
        except ValueError:
            pass
        else:
            raise AssertionError("Multiple links accepted for private key")
        linked.unlink()
        config = json.loads(args.config.read_text(encoding="utf-8"))

        def launch(tag, *, heartbeat=1000, timeout=10000):
            with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
                probe.bind(("127.0.0.1", 0))
                port = probe.getsockname()[1]
            config_path = root / f"{tag}.json"
            config_path.write_text(json.dumps(dict(config, port=port, logLevel="info",
                heartbeatIntervalMs=heartbeat, clientTimeoutMs=timeout)), encoding="utf-8")
            status = root / f"{tag}-status.json"
            log = root / f"{tag}.log"
            with log.open("w", encoding="utf-8") as output:
                process = subprocess.Popen(
                    [server, "--config", config_path, "--run-for-ms", "6500",
                     "--status-file", status, "--join-key", key], stdout=output, stderr=subprocess.STDOUT,
                )
            cleanup.callback(stop, process)
            until(status.is_file)
            return process, port, status, log

        first, first_port, status, log = launch("first")
        second, second_port, other_status, _ = launch("second")
        record = json.loads(read_status(status))
        assert record["invite_epoch"] != json.loads(read_status(other_status))["invite_epoch"]

        # ROCLIC
        def issue(seconds, status_file=status):
            command = tool + ["issue", "--key", key, "--status-file", status_file, "--name",
                              "Invited", "--seconds", str(seconds)]
            return subprocess.check_output(command, text=True, timeout=5).strip()

        def connect(port, name, ticket="", success=False):
            environment = dict(os.environ, VIMP_JOIN_TICKET=ticket)
            result = subprocess.run([client, "--port", str(port), "--name", name, "--run-for-ms", "250"],
                                    env=environment, capture_output=True, text=True, timeout=5)
            assert (result.returncode == 0) == success, result.stdout + result.stderr
            assert ("Handshake complete" in result.stdout) == success, result.stdout + result.stderr
            if success:
                assert "Disconnected cleanly" in result.stdout
            else:
                assert "invitation is required" in result.stdout + result.stderr, result.stdout + result.stderr

        expired = issue(1)
        if os.name == "nt":
            snapshot = root / "locked-status.json"
            snapshot.write_text(json.dumps(record), encoding="utf-8")
            ticket = issue_during_windows_status_replacement(snapshot, key)
        else:
            ticket = issue(60)
        connect(first_port, "Invited")
        connect(first_port, "Other", ticket)
        connect(second_port, "Invited", ticket)
        until(lambda: time.time() >= int(expired[:16], 16))
        connect(first_port, "Invited", expired)
        connect(first_port, "Invited", ticket, success=True)
        connect(first_port, "Invited", ticket)
        assert ticket not in log.read_text(encoding="utf-8")
        assert key.read_text(encoding="ascii").strip() not in log.read_text(encoding="utf-8")
        assert "[AUTH] Session 1 verified for Invited" in log.read_text(encoding="utf-8")
        assert first.wait(timeout=8) == second.wait(timeout=8) == 0

        private, private_port, private_status, private_log = launch("resume", heartbeat=100, timeout=600)
        from game_invite import issue as account_issue

        def bound_ticket():
            return account_issue(read_key(key), private_status, "Invited", 60, account_id=20)

        ticket = bound_ticket()
        proxy = cleanup.enter_context(socket.socket(socket.AF_INET, socket.SOCK_DGRAM))
        proxy.bind(("127.0.0.1", 0))
        backends = [cleanup.enter_context(socket.socket(socket.AF_INET, socket.SOCK_DGRAM))
                    for _ in range(2)]
        for backend in backends:
            backend.bind(("127.0.0.1", 0))
        dedicated = ("127.0.0.1", private_port)
        cut, done, switched = threading.Event(), threading.Event(), threading.Event()

        def forward():
            player = None
            while not done.is_set():
                backend = backends[int(switched.is_set())]
                ready, _, _ = select.select([proxy, backend], [], [], 0.05)
                for source_socket in ready:
                    packet, source = source_socket.recvfrom(65535)
                    if cut.is_set():
                        continue
                    if source_socket is proxy:
                        player = source
                        backend.sendto(packet, dedicated)
                    elif player and source == dedicated:
                        proxy.sendto(packet, player)

        relay = threading.Thread(target=forward)
        relay.start()

        def stop_relay():
            done.set()
            relay.join(timeout=1)

        cleanup.callback(stop_relay)
        client_log = root / "resuming-client.log"
        with client_log.open("w", encoding="utf-8") as output:
            reconnecting = subprocess.Popen([client, "--port", str(proxy.getsockname()[1]),
                "--name", "Invited", "--reconnect-attempts", "2", "--run-for-ms", "2800"],
                env=dict(os.environ, VIMP_JOIN_TICKET=ticket), stdout=output, stderr=subprocess.STDOUT)
        cleanup.callback(stop, reconnecting)
        until(lambda: "Handshake complete; session 1" in client_log.read_text(encoding="utf-8"))
        connect(private_port, "Invited", bound_ticket())
        cut.set()
        until(lambda: "Session 1 waiting for reconnect" in private_log.read_text(encoding="utf-8"))
        connect(private_port, "Invited", bound_ticket())
        switched.set()
        cut.clear()
        try:
            until(lambda: "Session 1 resumed" in private_log.read_text(encoding="utf-8"))
        except AssertionError as error:
            raise AssertionError(private_log.read_text(encoding="utf-8") +
                                 client_log.read_text(encoding="utf-8")) from error
        assert reconnecting.wait(timeout=6) == 0, client_log.read_text(encoding="utf-8")
        assert "Disconnected cleanly" in client_log.read_text(encoding="utf-8")
        assert private_log.read_text(encoding="utf-8").count("[AUTH] Session 1 verified for Invited") == 1
        connect(private_port, "Invited", ticket)
        assert private.wait(timeout=8) == 0
    print("Join invitations verified name, expiry, runtime identity and single use over actual UDP")


if __name__ == "__main__":
    main()
# ROCLIC
