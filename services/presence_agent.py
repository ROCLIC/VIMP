# ROCLIC
"""Publish a dedicated server's local status file to the directory."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from http.client import HTTPException
import ipaddress
import json
import os
import pathlib
import sys
import time
from urllib.error import URLError
from urllib.parse import urlsplit
from urllib.request import HTTPRedirectHandler, Request, build_opener

from directory_store import SERVER_TOKEN
from status_file import read_status


class NoRedirect(HTTPRedirectHandler):
    def redirect_request(self, request, fp, code, message, headers, newurl):
        return None


def endpoint(origin):
    if any(ord(char) <= 32 or ord(char) == 127 for char in origin) or "\\" in origin:
        raise ValueError("Invalid directory origin")
    url = urlsplit(origin)
    if (url.scheme not in {"http", "https"} or not url.hostname or url.username is not None
            or url.port == 0 or url.password is not None or url.path not in {"", "/"} or url.query or url.fragment):
        raise ValueError("Expected a directory origin")
    if url.scheme == "http" and (not url.hostname.isascii() or not ipaddress.ip_address(url.hostname).is_loopback):
        raise ValueError("HTTP is supported only for a literal loopback address")
    return origin.rstrip("/") + "/v1/heartbeat"


def origin_key(address):
    url = urlsplit(address)
    host = url.hostname.rstrip(".")
    try:
        host = ipaddress.ip_address(host)
    except ValueError:
        host = host.encode("idna").lower()
    return url.scheme, host, url.port or (443 if url.scheme == "https" else 80)


def sample(path):
    status = json.loads(read_status(path))
    if isinstance(status, dict):
        status.pop("invite_epoch", None)
        status.pop("local_join_port", None)
    if not isinstance(status, dict) or set(status) != {"sampled_at", "players", "capacity", "online"}:
        raise ValueError("Invalid status file")
    timestamp = status.pop("sampled_at")
    if type(timestamp) is not int or not -3 <= time.time() - timestamp <= 20:
        raise ValueError("Status file is stale")
    players, capacity = status["players"], status["capacity"]
    if (type(players) is not int or type(capacity) is not int or not 0 <= players <= capacity <= 1024
            or not capacity or type(status["online"]) is not bool):
        raise ValueError("Invalid status values")
    return status


def publish_sample(target, status):
    label, url, token = target
    data = json.dumps(status).encode("ascii")
    request = Request(url, data=data, headers={
        "Authorization": f"Bearer {token}", "Content-Type": "application/json",
    }, method="POST")
    try:
        with build_opener(NoRedirect()).open(request, timeout=5) as reply:
            if reply.status != 204:
                raise ValueError("Unexpected heartbeat response")
    except (OSError, URLError, HTTPException, ValueError) as error:
        print(f"VIMP presence ({label}): {type(error).__name__}", file=sys.stderr)
        return False
    return True


# ROCLIC
def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--directory", required=True)
    parser.add_argument("--secondary-directory")
    parser.add_argument("--status-file", type=pathlib.Path, required=True)
    parser.add_argument("--once", action="store_true")
    args = parser.parse_args()
    token = os.environ.get("VIMP_DIRECTORY_TOKEN", "")
    if not SERVER_TOKEN.fullmatch(token):
        parser.error("Set VIMP_DIRECTORY_TOKEN to the enrollment token")
    try:
        targets = [("primary", endpoint(args.directory), token)]
        if args.secondary_directory is not None:
            secondary = endpoint(args.secondary_directory)
            credential = os.environ.get("VIMP_SECONDARY_DIRECTORY_TOKEN", "")
            if origin_key(secondary) == origin_key(targets[0][1]):
                parser.error("The two directory origins must differ")
            if not SERVER_TOKEN.fullmatch(credential) or credential == token:
                parser.error("Set a separate VIMP_SECONDARY_DIRECTORY_TOKEN")
            targets.append(("secondary", secondary, credential))
    except ValueError as error:
        parser.error(str(error))
    with ThreadPoolExecutor(max_workers=len(targets)) as workers:
        while True:
            try:
                status = sample(args.status_file)
                sends = [workers.submit(publish_sample, target, status) for target in targets]
                outcomes = [job.result() for job in sends]
                complete = all(outcomes)
                if args.once or not status["online"]:
                    return 0 if complete else 1
            except (OSError, ValueError, RecursionError) as error:
                print(f"VIMP presence: {type(error).__name__}", file=sys.stderr)
                if args.once:
                    return 1
            try:
                time.sleep(10)
            except KeyboardInterrupt:
                return 0


if __name__ == "__main__":
    raise SystemExit(main())
# ROCLIC
