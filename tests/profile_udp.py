# ROCLIC
"""Measure VIMP's UDP payload with four stationary clients in separate processes."""
import argparse
from contextlib import ExitStack
import heapq
import json
import os
from pathlib import Path
import selectors
import socket
import subprocess
import sys
import tempfile
import time

from load_dedicated import read_output
from load_smoke import stop

CLIENTS = 4
SAMPLE_START, SAMPLE_END = 1.25, 5.25
OUTAGE_START, OUTAGE_END = 2.75, 2.90


def bind_udp():
    connection = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    connection.bind(("127.0.0.1", 0))
    return connection


def capture(selector, server, delay):
    started = time.perf_counter()
    client_addresses = {}
    queued = []
    serial = 0
    counters = {
        direction: {"datagrams": 0, "bytes": 0, "dropped": 0} for direction in ("up", "down")
    }
    while (now := time.perf_counter()) - started < 7.8:
        while queued and queued[0][0] <= now:
            _, _, relay, payload, target = heapq.heappop(queued)
            relay.sendto(payload, target)
        wait = max(0, min(0.01, queued[0][0] - now)) if queued else 0.01
        for selected, _ in selector.select(wait):
            relay = selected.fileobj
            try:
                payload, source = relay.recvfrom(65536)
            except ConnectionResetError:
                if time.perf_counter() - started < SAMPLE_END:
                    raise
                continue
            now = time.perf_counter()
            elapsed = now - started
            if source == server:
                direction, target = "down", client_addresses.get(relay)
                if target is None:
                    continue
            else:
                client_addresses[relay] = source
                direction, target = "up", server
            dropped = bool(delay and OUTAGE_START <= elapsed < OUTAGE_END)
            if SAMPLE_START <= elapsed < SAMPLE_END:
                counts = counters[direction]
                counts["datagrams"] += 1
                counts["bytes"] += len(payload)
                counts["dropped"] += dropped
            if not dropped:
                serial += 1
                heapq.heappush(queued, (now + delay, serial, relay, payload, target))
    return counters


# ROCLIC
def run_profile(bin_dir, delay, folder):
    server_path = folder / "server.log"
    client_paths = [folder / f"client-{index}.log" for index in range(CLIENTS)]
    with bind_udp() as reservation:
        port = reservation.getsockname()[1]
    config = folder / "server.json"
    config.write_text(json.dumps(dict(port=port, maxPlayers=16, snapshotRateHz=20, tickRate=100)),
                      encoding="utf-8")

    extension = ".exe" if os.name == "nt" else ""
    processes = []
    try:
        with ExitStack() as cleanup, selectors.DefaultSelector() as selector:
            def launch(name, options, path, input_mode):
                log = cleanup.enter_context(path.open("wb"))
                process = subprocess.Popen([bin_dir / (name + extension), *options],
                                           stdin=input_mode, stdout=log, stderr=subprocess.STDOUT,
                                           cwd=folder)
                cleanup.callback(stop, process)
                if process.stdin:
                    cleanup.callback(process.stdin.close)
                processes.append(process)
                return process

            server = launch("vimp-server", ["--config", config, "--world", "empty",
                                           "--run-for-ms", "9000"], server_path,
                            subprocess.DEVNULL)
            deadline = time.monotonic() + 5
            while "Waiting for connections" not in read_output(server_path):
                if server.poll() is not None or time.monotonic() > deadline:
                    raise RuntimeError("Dedicated server did not become ready")
                time.sleep(0.02)
            for index, path in enumerate(client_paths):
                relay = cleanup.enter_context(bind_udp())
                selector.register(relay, selectors.EVENT_READ)
                launch("vimp-client", ["--port", str(relay.getsockname()[1]), "--name", f"Audit{index}",
                                       "--interactive", "walk", "--run-for-ms", "6700",
                                       "--network-stats-ms", "1000"], path, subprocess.PIPE)
            counters = capture(selector, ("127.0.0.1", port), delay)
            for client, path in zip(processes[1:], client_paths):
                status = client.wait(timeout=2)
                output = read_output(path)
                if (status != 0 or output.count("Handshake complete; session") != 1
                        or "Disconnected cleanly" not in output):
                    raise RuntimeError(f"Client did not complete its session ({path.name})")
            if read_output(server_path).count("Client requested disconnect") != CLIENTS:
                raise RuntimeError("Dedicated server did not confirm all disconnects")
    except Exception:
        for path in (server_path, *client_paths):
            if path.exists():
                print(f"{path.name}\n{read_output(path)}", file=sys.stderr)
        raise
    return counters


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bin-dir", type=Path, required=True)
    parser.add_argument("--runs", type=int, default=3)
    args = parser.parse_args()
    if args.runs < 1:
        parser.error("--runs must be positive")
    for run in range(1, args.runs + 1):
        for delay in (0, 0.035):
            with tempfile.TemporaryDirectory(prefix="vimp-udp-profile-") as directory:
                counters = run_profile(args.bin_dir.resolve(), delay, Path(directory))
            print(json.dumps(dict(run=run, clients=CLIENTS, delay_ms=round(delay * 1000),
                                  outage_ms=round((OUTAGE_END - OUTAGE_START) * 1000) if delay else 0,
                                  seconds=SAMPLE_END - SAMPLE_START, **counters)), flush=True)
# ROCLIC
