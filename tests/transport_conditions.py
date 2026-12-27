# ROCLIC
"""Exercise two disposable VIMP processes through a loopback-only packet queue."""
import argparse
import collections
import json
from pathlib import Path
import re
import select
import socket
import statistics
import subprocess
import sys
import tempfile
import time

from session_metrics import summarize


def observe(binary, lag_ms, loss_percent):
    suffix = ".exe" if sys.platform == "win32" else ""
    host = "127.0.0.1"
    with tempfile.TemporaryDirectory() as tmp, socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as channel:
        channel.bind((host, 0))
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
            probe.bind((host, 0))
            address = probe.getsockname()
        config = Path(tmp) / "host.json"
        config.write_text(json.dumps(dict(host=host, port=address[1], maxPlayers=1, snapshotRateHz=20)))
        log = Path(tmp) / "server.log"
        with log.open("wb") as out, subprocess.Popen([binary / ("vimp-server" + suffix), "--config", config,
                                                       "--run-for-ms", "13000"], stdout=out, stderr=out) as server:
            try:
                deadline = time.monotonic() + 5
                while "Waiting for connections" not in log.read_text(encoding="utf8"):
                    if server.poll() is not None or time.monotonic() > deadline:
                        raise RuntimeError(log.read_text(encoding="utf8"))
                    time.sleep(.025)
                command = [binary / ("vimp-client" + suffix), "--host", host,
                           "--port", str(channel.getsockname()[1]), "--name", "Test",
                           "--move", "east", "--network-stats-ms", "500", "--run-for-ms", "4000"]
                output = Path(tmp) / "client.log"
                with output.open("wb") as stream, subprocess.Popen(command, stdout=stream, stderr=stream) as client:
                    try:
                        peer = None
                        queued = collections.deque()
                        observed = []
                        received = dropped = 0
                        deadline = time.monotonic() + 9
                        # ROCLIC
                        while client.poll() is None:
                            now = time.monotonic()
                            if now >= deadline or len(queued) > 256:
                                raise RuntimeError("Loopback budget exceeded")
                            while queued and now >= queued[0][0] + lag_ms / 1000:
                                arrived, packet, target = queued.popleft()
                                channel.sendto(packet, target)
                                observed.append(1000 * (time.monotonic() - arrived))
                            if not select.select([channel], [], [], .002)[0]:
                                continue
                            packet, source = channel.recvfrom(65535)
                            if source[0] != host:
                                continue
                            if source != address and peer is None:
                                peer = source
                            if not peer or source not in (peer, address):
                                continue
                            received += 1
                            if received * loss_percent // 100 > dropped:
                                dropped += 1
                                continue
                            queued.append((time.monotonic(), packet, address if source == peer else peer))
                    finally:
                        if client.poll() is None:
                            client.terminate()
                data = output.read_text(encoding="utf8")
                rtt = [float(value) for value in re.findall(r"RTT ([\d.]+) ms", data)]
                assert client.returncode == 0 and "Disconnected cleanly" in data and rtt, data
                assert received > 40 and len(observed) + len(queued) + dropped == received
                assert min(observed) >= lag_ms and statistics.median(rtt) >= 2 * lag_ms
                assert dropped == received * loss_percent // 100 and (not loss_percent or dropped)
                return {"client": summarize(output, 3), "lag_ms": lag_ms, "queue_median_ms": statistics.median(observed),
                        "rtt_median_ms": statistics.median(rtt), "received": received, "dropped": dropped,
                        "pending_at_exit": len(queued), "loss_target_pct": loss_percent,
                        "loss_observed_pct": 100 * dropped / received}
            finally:
                if server.poll() is None:
                    server.terminate()


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("binary", type=Path)
    parser.add_argument("--lag-ms", type=int, default=35, choices=range(0, 101))
    parser.add_argument("--loss", type=int, default=5, choices=range(0, 11))
    args = parser.parse_args()
    print(json.dumps(observe(args.binary, args.lag_ms, args.loss)))
# ROCLIC
