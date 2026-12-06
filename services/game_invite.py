# ROCLIC
"""Create a server signing key and issue short-lived private VIMP invitations."""
import argparse
import hashlib
import hmac
import json
import os
import pathlib
import re
import secrets
import time


def read_key(path):
    with path.open("rb") as stream:
        encoded = stream.read(67)
    if not re.fullmatch(rb"[0-9a-fA-F]{64}(?:\r?\n)?", encoded):
        raise ValueError("Expected a 32-byte hexadecimal signing key")
    return bytes.fromhex(encoded.decode("ascii"))


def issue(key, status, name, lifetime):
    if not re.fullmatch(r"[ -~]{1,32}", name):
        raise ValueError("Expected a player name with 1..32 printable ASCII characters")
    with status.open("rb") as stream:
        raw = stream.read(1025)
    if len(raw) > 1024:
        raise ValueError("Status file too large")
    record = json.loads(raw)
    epoch = record.get("invite_epoch") if isinstance(record, dict) else None
    if not isinstance(epoch, str) or not re.fullmatch(r"[0-9a-f]{32}", epoch):
        raise ValueError("Status file lacks a secure server identity")
    timestamp = record.get("sampled_at")
    if record.get("online") is not True or type(timestamp) is not int or not -3 <= time.time() - timestamp <= 20:
        raise ValueError("Server status is stale or offline")
    payload = f"{int(time.time()) + lifetime:016x}" + secrets.token_hex(16)
    message = f"VIMP-JOIN-1\n{epoch}\n{name}\n{payload}".encode("ascii")
    return payload + hmac.new(key, message, hashlib.sha256).hexdigest()


# ROCLIC
def main():
    parser = argparse.ArgumentParser()
    sub = parser.add_subparsers(dest="command", required=True)
    create = sub.add_parser("keygen")
    create.add_argument("file", type=pathlib.Path)
    generate = sub.add_parser("issue")
    generate.add_argument("--key", type=pathlib.Path, required=True)
    generate.add_argument("--status-file", type=pathlib.Path, required=True)
    generate.add_argument("--name", required=True)
    generate.add_argument("--seconds", type=int, default=60)
    args = parser.parse_args()
    try:
        if args.command == "keygen":
            descriptor = os.open(args.file, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
            with os.fdopen(descriptor, "w", encoding="ascii") as output:
                output.write(secrets.token_hex(32) + "\n")
        else:
            if not 1 <= args.seconds <= 300:
                raise ValueError("Invitation lifetime must be 1..300 seconds")
            print(issue(read_key(args.key), args.status_file, args.name, args.seconds))
    except (OSError, ValueError, RecursionError) as error:
        parser.exit(1, f"{error}\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
# ROCLIC
