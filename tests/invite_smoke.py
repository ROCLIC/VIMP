# ROCLIC
import argparse
from contextlib import ExitStack
import json
import os
import pathlib
import socket
import subprocess
import sys
import tempfile
import time

from directory_smoke import until
from load_smoke import stop


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", type=pathlib.Path, required=True)
    parser.add_argument("--services", type=pathlib.Path, required=True)
    parser.add_argument("--config", type=pathlib.Path, required=True)
    args = parser.parse_args()
    suffix = ".exe" if os.name == "nt" else ""
    server = args.bin_dir / ("vimp-server" + suffix)
    client = args.bin_dir / ("vimp-client" + suffix)
    tool = [sys.executable, args.services / "game_invite.py"]
    with tempfile.TemporaryDirectory(prefix="vimp-invite-") as temporary, ExitStack() as cleanup:
        root = pathlib.Path(temporary)
        key = root / "test.join-key"
        subprocess.run(tool + ["keygen", key], check=True, timeout=5)
        assert subprocess.run(tool + ["keygen", key], capture_output=True, timeout=5).returncode == 1
        config = json.loads(args.config.read_text(encoding="utf-8"))

        def launch(tag):
            with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
                probe.bind(("127.0.0.1", 0))
                port = probe.getsockname()[1]
            config_path = root / f"{tag}.json"
            config_path.write_text(json.dumps(dict(config, port=port, logLevel="info")), encoding="utf-8")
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
        assert json.loads(status.read_text())["invite_epoch"] != json.loads(other_status.read_text())["invite_epoch"]

        # ROCLIC
        def issue(seconds):
            command = tool + ["issue", "--key", key, "--status-file", status, "--name",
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
        ticket = issue(60)
        connect(first_port, "Invited")
        connect(first_port, "Other", ticket)
        connect(second_port, "Invited", ticket)
        until(lambda: time.time() >= int(expired[:16], 16))
        connect(first_port, "Invited", expired)
        connect(first_port, "Invited", ticket, success=True)
        connect(first_port, "Invited", ticket)
        assert "[AUTH] Session 1 verified for Invited" in log.read_text(encoding="utf-8")
        assert first.wait(timeout=8) == second.wait(timeout=8) == 0
    print("Join invitations verified name, expiry, runtime identity and single use over actual UDP")


if __name__ == "__main__":
    main()
# ROCLIC
