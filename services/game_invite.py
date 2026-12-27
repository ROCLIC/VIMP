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

from status_file import read_status
from private_file import create_private


def read_key(path):
    if path.is_symlink() or not path.is_file() or path.stat().st_nlink != 1:
        raise ValueError("Expected an unlinked regular key file")
    if os.name != "nt" and path.stat().st_mode & 0o077:
        raise ValueError("Join key must be private to the owner")
    with path.open("rb") as stream:
        encoded = stream.read(67)
    if not re.fullmatch(rb"[0-9a-fA-F]{64}(?:\r?\n)?", encoded):
        raise ValueError("Expected a 32-byte hexadecimal signing key")
    return bytes.fromhex(encoded.decode("ascii"))


def issue(key, status, name, lifetime, *, account_id=None, local_port=None):
    if type(lifetime) is not int or not 1 <= lifetime <= 300:
        raise ValueError("Invalid invitation lifetime")
    if account_id is not None and (type(account_id) is not int or not 1 <= account_id <= 2147483647):
        raise ValueError("Invalid account binding")
    if not re.fullmatch(r"[ -~]{1,32}", name):
        raise ValueError("Expected a player name with 1..32 printable ASCII characters")
    record = json.loads(read_status(status))
    epoch = record.get("invite_epoch") if isinstance(record, dict) else None
    if not isinstance(epoch, str) or not re.fullmatch(r"[0-9a-f]{32}", epoch):
        raise ValueError("Status file lacks a secure server identity")
    if local_port is not None and (type(local_port) is not int or not 1 <= local_port <= 65535 or
                                   type(record.get("local_join_port")) is not int or
                                   record["local_join_port"] != local_port):
        raise ValueError("Private server does not match the local destination")
    timestamp = record.get("sampled_at")
    if record.get("online") is not True or type(timestamp) is not int or not -3 <= time.time() - timestamp <= 20:
        raise ValueError("Server status is stale or offline")
    domain = "VIMP-JOIN-1" if account_id is None else "VIMP-ACCOUNT-1"
    nonce = secrets.token_hex(16) if account_id is None else f"{account_id:08x}" + secrets.token_hex(12)
    payload = f"{int(time.time()) + lifetime:016x}" + nonce
    message = f"{domain}\n{epoch}\n{name}\n{payload}".encode("ascii")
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
            descriptor = create_private(args.file)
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
