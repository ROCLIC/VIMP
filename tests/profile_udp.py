# ROCLIC
"""Measure UDP on four local clients, stationary for legacy profiles and moving in sustained trials."""
import argparse
from contextlib import ExitStack
import heapq
import json
import os
import re
from pathlib import Path
import selectors
import socket
import subprocess
import sys
import tempfile
import time

from compatibility import fragment_counts
from dedicated_soak import cpu_delta, usage
from load_dedicated import read_output
from load_smoke import stop
from session_metrics import summarize

CLIENTS = 4
SAMPLE_START, SAMPLE_END = 1.25, 5.25
OUTAGE_START, OUTAGE_END = 2.75, 2.90


def bind_udp():
    connection = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    connection.bind(("127.0.0.1", 0))
    return connection


def capture(selector, server, delay, sustained=0, walkers=()):
    started = time.perf_counter()
    client_addresses = {}
    queued = []
    serial = 0
    counters = {
        direction: {"datagrams": 0, "bytes": 0, "dropped": 0} for direction in ("up", "down")
    }
    sample_end = sustained - 1 if sustained else SAMPLE_END
    finish = sustained + 1.1 if sustained else 7.8
    # Idle clients can send nothing during a fixed 150 ms interval. Anchor each
    # sustained interruption to the first uplink packet after its scheduled time.
    next_cut = OUTAGE_START
    cut_end = 0.0
    cuts = []
    recovery = {}
    if walkers:
        for flow in counters.values():
            flow["drops_by_client"] = [0] * CLIENTS
    actions = [(2.0, b"DWAS"), (3.6, b"XXXX")] if walkers else []
    while (now := time.perf_counter()) - started < finish:
        if actions and now - started >= actions[0][0]:
            _, keys = actions.pop(0)
            for client, key in zip(walkers, keys, strict=True):
                client.stdin.write(bytes([key]))
                client.stdin.flush()
        if len(queued) > 4096:
            raise RuntimeError("Local UDP relay queue exhausted")
        while queued and queued[0][0] <= now:
            _, _, relay, payload, target = heapq.heappop(queued)
            relay.sendto(payload, target)
        wait = max(0, min(0.01, queued[0][0] - now)) if queued else 0.01
        for selected, _ in selector.select(wait):
            relay = selected.fileobj
            try:
                payload, source = relay.recvfrom(65536)
            except ConnectionResetError:
                if time.perf_counter() - started < sample_end:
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
            if sustained:
                if direction == "up" and elapsed >= next_cut and next_cut + 1 < sample_end:
                    if recovery:
                        raise RuntimeError("A participant did not resume traffic before the next interruption")
                    recovery = {(key.fileobj, way): key.data for key in selector.get_map().values()
                                for way in ("up", "down")}
                    cuts.append({"start_s": round(elapsed, 4), "up": 0, "down": 0,
                                 "first_after_ms": {"up": [None] * CLIENTS, "down": [None] * CLIENTS}})
                    cut_end = elapsed + (OUTAGE_END - OUTAGE_START)
                    next_cut += 60
                dropped = elapsed < cut_end
                if dropped:
                    cuts[-1][direction] += 1
                elif elapsed < sample_end and (relay, direction) in recovery:
                    client = recovery.pop((relay, direction))
                    cuts[-1]["first_after_ms"][direction][client] = round((elapsed - cut_end) * 1000, 3)
            else:
                dropped = bool(delay and OUTAGE_START <= elapsed < OUTAGE_END)
            if SAMPLE_START <= elapsed < sample_end:
                counts = counters[direction]
                counts["datagrams"] += 1
                counts["bytes"] += len(payload)
                counts["dropped"] += dropped
                if walkers and dropped:
                    counts["drops_by_client"][selected.data] += 1
            if not dropped:
                serial += 1
                heapq.heappush(queued, (now + delay, serial, relay, payload, target))
    if sustained:
        if next_cut + 1 < sample_end or not cuts or not all(cut["up"] and cut["down"] for cut in cuts):
            raise RuntimeError("Missing directional traffic during a scheduled interruption")
        if recovery:
            raise RuntimeError("Missing traffic after a scheduled interruption")
        counters["interruptions"] = cuts
    return counters


# ROCLIC
def check_convergence(outputs):
    views = []
    for output in outputs:
        frames = []
        for block in output.split("[WORLD] Snapshot ")[1:]:
            header = re.match(r"(\d+) \((\d+) entities\)", block)
            rows = re.findall(r"\[WORLD\] Entity (\d+) position ([-\d.]+), ([-\d.]+), ([-\d.]+) \((\w+)\)", block)
            if header and int(header[2]) == len(rows) == CLIENTS:
                frames.append((int(header[1]), sorted(rows)))
        # At most one view per second is logged. Six complete views put the
        # last pair after the stop command at 3.6 s, before peer teardown.
        if len(frames) < 6 or frames[-2][0] >= frames[-1][0] or frames[-2][1] != frames[-1][1]:
            raise RuntimeError("No stable final pair of complete views")
        first, last = frames[0][1], frames[-1][1]
        if len({row[0] for row in last}) != CLIENTS or any(
                a[0] != b[0] or a[1:4] == b[1:4] or b[4] != "player"
                for a, b in zip(first, last, strict=True)):
            raise RuntimeError("Expected four distinct moving entities")
        views.append(last)
    if len(views) != CLIENTS or any(view != views[0] for view in views):
        raise RuntimeError("Clients disagree on the final world")
    return views[0]


def run_profile(bin_dir, delay, folder, sustained=0, stationary=False, require_compression=False,
                convergence=False):
    server_path = folder / "server.log"
    client_paths = [folder / f"client-{index}.log" for index in range(CLIENTS)]
    with bind_udp() as reservation:
        port = reservation.getsockname()[1]
    config = folder / "server.json"
    config.write_text(json.dumps(dict(port=port, maxPlayers=16, snapshotRateHz=20, tickRate=30 if sustained else 100)),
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
                                           "--run-for-ms", str((sustained + 9) * 1000)], server_path,
                            subprocess.DEVNULL)
            deadline = time.monotonic() + 5
            while "Waiting for connections" not in read_output(server_path):
                if server.poll() is not None or time.monotonic() > deadline:
                    raise RuntimeError("Dedicated server did not become ready")
                time.sleep(0.02)
            for index, path in enumerate(client_paths):
                relay = cleanup.enter_context(bind_udp())
                selector.register(relay, selectors.EVENT_READ, index)
                control = ["--move", ("east", "north", "west", "south")[index]] if sustained and not stationary else [
                    "--interactive", "walk"]
                launch("vimp-client", ["--port", str(relay.getsockname()[1]), "--name", f"Audit{index}",
                                       *control, "--run-for-ms", str(sustained * 1000) if sustained else "6700",
                                       "--network-stats-ms", "1000"], path, subprocess.PIPE)
            if sustained:
                initial = usage(server)
                start = time.perf_counter()
            counters = capture(selector, ("127.0.0.1", port), delay, sustained,
                               processes[1:] if convergence else ())
            if sustained:
                final = usage(server)
                seconds = sustained - 1 - SAMPLE_START
                counters["dedicated"] = dict(**cpu_delta(initial, final, 4),
                                             elapsed_s=round(time.perf_counter() - start, 4),
                                             rss_start_bytes=initial[0], rss_end_bytes=final[0])
                for direction in ("up", "down"):
                    flow = counters[direction]
                    flow["datagrams_per_s"] = round(flow["datagrams"] / seconds, 3)
                    flow["bytes_per_s"] = round(flow["bytes"] / seconds, 3)
                    flow["dropped_percent"] = round(100 * flow["dropped"] / flow["datagrams"], 4)
            for client, path in zip(processes[1:], client_paths):
                status = client.wait(timeout=2)
                output = read_output(path)
                if (status != 0 or output.count("Handshake complete; session") != 1
                        or "Disconnected cleanly" not in output):
                    raise RuntimeError(f"Client did not complete its session ({path.name})")
            if convergence:
                if not all(all(counters[way]["drops_by_client"]) for way in ("up", "down")):
                    raise RuntimeError("Expected loss in both directions")
                counters["final_view"] = check_convergence(read_output(path) for path in client_paths)
            if read_output(server_path).count("Client requested disconnect") != CLIENTS:
                raise RuntimeError("Dedicated server did not confirm all disconnects")
            if sustained:
                counters["sessions"] = [summarize(path, int(sustained * .9)) for path in client_paths]
                if require_compression:
                    for session, path in zip(counters["sessions"], client_paths, strict=True):
                        fragments = fragment_counts(read_output(path), "Received")
                        if not fragments or not fragments["compressed"]:
                            raise RuntimeError(f"No compressed fragment decoded by {path.name}")
                        session["fragments"] = fragments
                if not all(counters[key]["dropped"] > 0 for key in ("up", "down")):
                    raise RuntimeError("Expected a bidirectional outage")
    except Exception:
        for path in (server_path, *client_paths):
            if path.exists():
                print(f"{path.name}\n{read_output(path)[-1600:]}", file=sys.stderr)
        raise
    return counters


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bin-dir", type=Path, required=True)
    parser.add_argument("--runs", type=int, default=3)
    parser.add_argument("--sustained-seconds", type=int, help="One delayed trial, 60..3600 seconds")
    parser.add_argument("--stationary", action="store_true", help="Keep the sustained clients stationary")
    parser.add_argument("--require-compression", action="store_true",
                        help="Require each sustained client to decode a compressed world fragment")
    parser.add_argument("--convergence", action="store_true", help="Compare four views after a moving outage")
    args = parser.parse_args()
    if args.convergence:
        if args.sustained_seconds is not None or args.stationary or args.require_compression:
            parser.error("Convergence uses a separate short profile")
        with tempfile.TemporaryDirectory(prefix="vimp-convergence-") as directory:
            result = run_profile(args.bin_dir.resolve(), .035, Path(directory), convergence=True)
        print(json.dumps(dict(scope="loopback_convergence", clients=CLIENTS, delay_ms=35, outage_ms=150, **result)))
        sys.exit(0)
    if args.require_compression and args.sustained_seconds is None:
        parser.error("--require-compression requires --sustained-seconds")
    if args.stationary and args.sustained_seconds is None:
        parser.error("--stationary requires --sustained-seconds")
    if args.sustained_seconds is not None:
        duration = args.sustained_seconds
        if not 60 <= duration <= 3600:
            parser.error("Expected 60..3600 seconds")
        with tempfile.TemporaryDirectory(prefix="vimp-udp-long-") as directory:
            result = run_profile(args.bin_dir.resolve(), .035, Path(directory), duration, args.stationary,
                                 args.require_compression)
        scope = "loopback_clients" if args.stationary else "moving_loopback_clients"
        print(json.dumps(dict(scope=scope, clients=CLIENTS, delay_ms=35,
                              periodic_outage_ms=150, outage_period_s=60, tick_hz=30,
                              duration_s=duration, sample_seconds=duration - 1 - SAMPLE_START, **result)))
        sys.exit(0)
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
