# ROCLIC
import argparse
from contextlib import ExitStack, nullcontext
import json
import os
import pathlib
import re
import socket
import subprocess
import sys
import tempfile
import time
from urllib.error import HTTPError
from urllib.request import Request, urlopen

from load_smoke import stop


def until(check):
    deadline = time.monotonic() + 5
    while not (result := check()):
        if time.monotonic() > deadline:
            raise AssertionError("Timed out waiting for the directory or dedicated server")
        time.sleep(0.025)
    return result


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin-dir", type=pathlib.Path, required=True)
    parser.add_argument("--services", type=pathlib.Path, required=True)
    parser.add_argument("--config", type=pathlib.Path, required=True)
    args = parser.parse_args()
    suffix = ".exe" if os.name == "nt" else ""
    server = args.bin_dir / ("vimp-server" + suffix)
    client = args.bin_dir / ("vimp-client" + suffix)
    with tempfile.TemporaryDirectory(prefix="vimp-directory-") as temporary, ExitStack() as cleanup:
        root = pathlib.Path(temporary)

        def spawn(command, name):
            path = root / name
            with path.open("w", encoding="utf-8") as output:
                process = subprocess.Popen(command, stdout=output, stderr=subprocess.STDOUT)
            cleanup.callback(stop, process)
            return process, path

        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
            probe.bind(("127.0.0.1", 0))
            port = probe.getsockname()[1]
        registry = [sys.executable, args.services / "directory_server.py", "--database", root / "directory.sqlite"]
        token = subprocess.check_output(
            registry + ["enroll", "local", "Local VIMP", "127.0.0.1", str(port)],
            text=True, timeout=5,
        ).strip()
        _, registry_log = spawn(registry + ["serve", "--port", "0"], "directory.log")
        listener = until(lambda: re.search(r"listening on 127\.0\.0\.1:(\d+)", registry_log.read_text()))
        origin = f"http://127.0.0.1:{listener[1]}"

        def entries(address=origin):
            with urlopen(address + "/v1/servers", timeout=3) as reply:
                return json.load(reply)["servers"]

        # ROCLIC
        assert not entries()
        invalid = Request(origin + "/v1/heartbeat", data=b'{"players":0,"capacity":1,"online":true}',
                          headers={"Content-Type": "application/json", "Authorization": "Bearer " + "a" * 43})
        try:
            with urlopen(invalid, timeout=3):
                raise AssertionError("Invalid directory token was accepted")
        except HTTPError as error:
            assert error.code == 401

        config = json.loads(args.config.read_text(encoding="utf-8"))
        config.update(port=port, maxPlayers=16, logLevel="info")
        config_path, status = root / "server.json", root / "status.json"
        config_path.write_text(json.dumps(config), encoding="utf-8")
        lease = root / "supervisor.lease"
        lease.touch()
        dedicated, dedicated_log = spawn(
            [server, "--config", config_path, "--run-for-ms", "15000", "--status-file", status,
             "--supervisor-lease", lease], "server.log",
        )
        until(status.is_file)
        guest, _ = spawn([client, "--name", "Probe", "--port", str(port), "--run-for-ms", "3500"], "client.log")

        def guest_is_visible():
            try:
                return json.loads(status.read_text(encoding="utf-8"))["players"] == 1
            except (FileNotFoundError, PermissionError):
                # Windows can briefly deny opens during the dedicated server's atomic replacement.
                return False

        until(guest_is_visible)
        agent = [sys.executable, args.services / "presence_agent.py", "--directory", origin,
                 "--status-file", status, "--once"]
        environment = dict(os.environ, VIMP_DIRECTORY_TOKEN=token)
        subprocess.run(agent, env=environment, check=True, timeout=6)
        assert entries() == [{
            "id": "local", "name": "Local VIMP", "host": "127.0.0.1", "port": port,
            "players": 1, "capacity": 16, "online": True,
        }]
        if os.name == "nt":
            # Holding an online snapshot open prevents atomic replacement on Windows.
            with status.open("rb") as held:
                assert json.load(held)["online"] is True
                until(lambda: "[STATUS] Could not publish" in dedicated_log.read_text(encoding="utf-8"))
                observer, observer_log = spawn(
                    [client, "--name", "WhileRead", "--port", str(port), "--run-for-ms", "750"],
                    "reader-contention-client.log",
                )
                assert observer.wait(timeout=5) == 0
                assert "Handshake complete" in observer_log.read_text(encoding="utf-8")
            until(lambda: "[STATUS] Recovered status file" in dedicated_log.read_text(encoding="utf-8"))
        assert guest.wait(timeout=6) == 0
        # On Windows the open status reader temporarily prevents atomic replacement.
        with status.open("rb") if os.name == "nt" else nullcontext():
            lease.unlink()
            if os.name == "nt":
                until(lambda: "[SERVER] Stopped cleanly" in dedicated_log.read_text(encoding="utf-8"))
                time.sleep(0.075)
        assert dedicated.wait(timeout=6) == 0
        assert json.loads(status.read_text(encoding="utf-8"))["online"] is False, dedicated_log.read_text(
            encoding="utf-8"
        )
        subprocess.run(agent, env=environment, check=True, timeout=6)
        assert not entries()
        # Use a standalone fixture after testing actual dedicated shutdown.
        secondary = [*registry[:-1], root / "secondary.sqlite"]
        other_token = subprocess.check_output(
            secondary + ["enroll", "local", "Local VIMP", "127.0.0.1", str(port)],
            text=True, timeout=5,
        ).strip()

        def launch_secondary(log):
            process, path = spawn(secondary + ["serve", "--port", "0"], log)
            result = until(lambda: re.search(r"listening on 127\.0\.0\.1:(\d+)", path.read_text()))
            return process, f"http://127.0.0.1:{result[1]}"

        def report(count, url, expected, credential=other_token):
            status.write_text(json.dumps({"sampled_at": int(time.time()), "capacity": 16,
                                          "players": count, "online": count > 0}), encoding="utf-8")
            result = subprocess.run(agent + ["--secondary-directory", url], capture_output=True,
                                    env=dict(environment, VIMP_SECONDARY_DIRECTORY_TOKEN=credential),
                                    timeout=8, text=True)
            assert result.returncode == expected, result.stderr
            assert all(secret not in result.stdout + result.stderr for secret in (token, other_token))
            return result.stderr

        standby, second_origin = launch_secondary("secondary.log")
        # Equivalent IPv6 spellings must fail validation before sending any request.
        aliases = [*agent]
        aliases[aliases.index(origin)] = "http://[::1]:9000"
        duplicate = subprocess.run(
            aliases + ["--secondary-directory", "http://[0:0:0:0:0:0:0:1]:9000"],
            env=dict(environment, VIMP_SECONDARY_DIRECTORY_TOKEN=other_token),
            capture_output=True, text=True, timeout=5)
        assert duplicate.returncode == 2 and "origins must differ" in duplicate.stderr
        report(1, origin, 2)
        report(1, second_origin, 2, token)
        report(1, second_origin, 2, "")
        report(1, "http://example.invalid", 2)
        report(1, "https://example.invalid:65536", 2)
        assert not entries()
        report(2, second_origin, 0)
        assert entries()[0]["players"] == 2 and entries(second_origin) == entries()
        stop(standby)
        assert "secondary" in report(3, second_origin, 1)
        assert entries()[0]["players"] == 3
        _, second_origin = launch_secondary("recovered.log")
        report(4, second_origin, 0)
        assert entries(second_origin) == entries() and entries()[0]["players"] == 4
        report(0, second_origin, 0)
        assert not entries() and not entries(second_origin)
        subprocess.run(registry + ["remove", "local"], check=True, timeout=5)
        assert subprocess.run(agent, env=environment, timeout=6, capture_output=True).returncode == 1
        assert "primary" in report(5, second_origin, 1)
        assert entries(second_origin)[0]["players"] == 5
    print("Directory enrolled a live dedicated server, listed its player count, and removed its presence on shutdown")


if __name__ == "__main__":
    main()
# ROCLIC
