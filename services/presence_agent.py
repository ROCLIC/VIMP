# ROCLIC
"""Publish a dedicated server's local status file to the directory."""
import argparse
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


class NoRedirect(HTTPRedirectHandler):
    def redirect_request(self, request, fp, code, message, headers, newurl):
        return None


def endpoint(origin):
    url = urlsplit(origin)
    if (url.scheme not in {"http", "https"} or not url.hostname or url.username is not None
            or url.password is not None or url.path not in {"", "/"} or url.query or url.fragment):
        raise ValueError("Expected a directory origin")
    if url.scheme == "http" and (not url.hostname.isascii() or not ipaddress.ip_address(url.hostname).is_loopback):
        raise ValueError("HTTP is supported only for a literal loopback address")
    return origin.rstrip("/") + "/v1/heartbeat"


def publish(url, token, path, opener):
    with path.open("rb") as source:
        raw = source.read(1025)
    if len(raw) > 1024:
        raise ValueError("Status file too large")
    status = json.loads(raw)
    if isinstance(status, dict):
        status.pop("invite_epoch", None)
    if not isinstance(status, dict) or set(status) != {"sampled_at", "players", "capacity", "online"}:
        raise ValueError("Invalid status file")
    timestamp = status.pop("sampled_at")
    if type(timestamp) is not int or not -3 <= time.time() - timestamp <= 20:
        raise ValueError("Status file is stale")
    data = json.dumps(status).encode("ascii")
    request = Request(url, data=data, headers={
        "Authorization": f"Bearer {token}", "Content-Type": "application/json",
    }, method="POST")
    with opener.open(request, timeout=5) as reply:
        if reply.status != 204:
            raise ValueError(f"Unexpected heartbeat response {reply.status}")
    return status["online"]


# ROCLIC
def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--directory", required=True)
    parser.add_argument("--status-file", type=pathlib.Path, required=True)
    parser.add_argument("--once", action="store_true")
    args = parser.parse_args()
    token = os.environ.get("VIMP_DIRECTORY_TOKEN", "")
    if not SERVER_TOKEN.fullmatch(token):
        parser.error("Set VIMP_DIRECTORY_TOKEN to the enrollment token")
    try:
        url = endpoint(args.directory)
    except ValueError as error:
        parser.error(str(error))
    opener = build_opener(NoRedirect())
    while True:
        try:
            online = publish(url, token, args.status_file, opener)
            if args.once or not online:
                return 0
        except (OSError, URLError, ValueError, RecursionError) as error:
            print(f"VIMP presence: {error}", file=sys.stderr)
            if args.once:
                return 1
        try:
            time.sleep(10)
        except KeyboardInterrupt:
            return 0


if __name__ == "__main__":
    raise SystemExit(main())
# ROCLIC
