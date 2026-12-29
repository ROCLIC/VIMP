# ROCLIC
"""Compare full catalog reads, snapshots and filtered HTTP responses locally."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from contextlib import closing
import json
from math import ceil
from pathlib import Path
import secrets
import sys
import tempfile
from threading import Thread
from time import perf_counter, time

from directory_contract import Client


def measure(operation, samples, clients):
    def sample(index):
        start = perf_counter()
        size = operation(index)
        return (perf_counter() - start) * 1000, size

    with ThreadPoolExecutor(max_workers=clients) as pool:
        start = perf_counter()
        results = list(pool.map(sample, range(samples)))
        elapsed = perf_counter() - start
    delays = sorted(row[0] for row in results)
    return {"requests": samples, "workers": clients, "p50_ms": round(delays[samples // 2], 3),
            "p95_ms": round(delays[ceil(samples * 0.95) - 1], 3), "max_ms": round(max(delays), 3),
            "requests_per_second": round(samples / elapsed, 2)}


def account_profile(api):
    # Provision test accounts outside the timed session-validation window.
    players = api.service.players
    sessions = []
    for index in range(4):
        name = f"capacity_{index}"
        password = secrets.token_urlsafe(22)
        players.set_password(name, password)
        login = api.call("/v1/player/login", body=dict(name=name, password=password))
        sessions.append((name, login["token"]))

    def read(index):
        name, token = sessions[index % len(sessions)]
        if api.call("/v1/player/session", body={}, token=token)["name"] != name:
            raise AssertionError("Unexpected session owner")

    timing = measure(read, 80, 4)
    players.set_password(sessions[0][0], secrets.token_urlsafe(22))
    api.call("/v1/player/session", 401, {}, sessions[0][1])
    for index in range(1, len(sessions)):
        read(index)
    return timing


def profile(store, api):
    from directory_store import MAX_SERVERS, PRESENCE_TTL
    tokens = [secrets.token_urlsafe(32) for _ in range(MAX_SERVERS)]
    with closing(store.connect()) as db, db:
        db.executemany("""INSERT INTO servers(id,name,host,port,token_digest,players,capacity,
                          expires,region,tags) VALUES(?,?,?,?,?,?,?,?,?,?)""",
                       [(f"server{i:03}", f"Puerto {i}", "127.0.0.1", 30000 + i,
                         store.digest(token), i % 16, 16, int(time()) + PRESENCE_TTL,
                         "ES", '["puerto","urbano"]') for i, token in enumerate(tokens)])
    assert len(api.public()) == MAX_SERVERS

    def local(method):
        def read(_):
            assert len(method()) == MAX_SERVERS
        return measure(read, 80, 1)

    # ROCLIC
    def mixed(index):
        if index % 5 == 0:
            api.beat(tokens[index], players=1)
        else:
            result = api.call("/v1/servers?region=ES&tag=puerto&limit=25")
            assert len(result["servers"]) == 25 and result["total"] == MAX_SERVERS

    results = {"platform": sys.platform, "servers": MAX_SERVERS,
               "uncached_sql": local(store.list_servers), "snapshot": local(store.public_snapshot),
               "http_80_pages_20_heartbeats": measure(mixed, 100, 4)}
    results["health"] = api.call("/v1/health")["metrics"]
    assert not results["health"]["errors"] and not results["health"]["saturated"]
    results["session_checks"] = account_profile(api)
    return results


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("Directory checks require assertions")
    parser = argparse.ArgumentParser()
    parser.add_argument("--services", type=Path, required=True)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    sys.path.insert(0, str(args.services.resolve()))
    from directory_server import DirectoryHTTPServer
    from directory_store import DirectoryStore
    with tempfile.TemporaryDirectory() as folder:
        store = DirectoryStore(Path(folder) / "catalog.sqlite")
        with DirectoryHTTPServer(("127.0.0.1", 0), store) as server:
            thread = Thread(target=server.serve_forever)
            thread.start()
            try:
                data = json.dumps(profile(store, Client(server)), indent=2)
                print(data)
                if args.output:
                    args.output.write_text(data + "\n", encoding="utf-8")
            finally:
                server.shutdown()
                thread.join()
# ROCLIC
