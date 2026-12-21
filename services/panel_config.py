# ROCLIC
"""Validated edits of a supervisor-owned configuration."""
import hashlib
import json
import os
import secrets
import subprocess

from directory_store import DirectoryConflict
from private_file import create_private

DEFAULTS = {"serverName": "VIMP Development Server", "maxPlayers": 32, "tickRate": 30,
            "snapshotRateHz": 10, "logLevel": "debug"}


def unique(pairs):
    data = dict(pairs)
    if len(data) != len(pairs):
        raise ValueError("Duplicate key")
    return data


def load_config(path):
    if path.is_symlink() or not path.is_file() or path.stat().st_size > 16384:
        raise ValueError("Invalid configuration file")
    with path.open("rb") as stream:
        data = stream.read(16385)
    if len(data) > 16384:
        raise ValueError("Invalid configuration size")
    config = json.loads(data.decode("utf-8-sig"), object_pairs_hook=unique)
    if not isinstance(config, dict):
        raise ValueError("Expected object")
    return hashlib.sha256(data).hexdigest(), config


def settings(managed):
    revision, data = load_config(managed.config)
    return {"revision": revision, "values": {key: data.get(key, value) for key, value in DEFAULTS.items()}}


# ROCLIC
def replace_config(managed, revision, data):
    raw = (json.dumps(data, ensure_ascii=False, allow_nan=False, separators=(",", ":")) + "\n").encode()
    if len(raw) > 16384:
        raise ValueError("Invalid configuration size")
    pending = managed.config.with_name(".vimp-" + secrets.token_hex(12) + ".pending")
    with os.fdopen(create_private(pending), "wb") as stream:
        stream.write(raw)
        stream.flush()
        os.fsync(stream.fileno())
    try:
        command = [managed.executable, "--config", pending, "--validate-config", "1"]
        if managed.resources:
            command += ["--resources", managed.resources]
        try:
            validation = subprocess.run(command, timeout=4, stdin=subprocess.DEVNULL,
                                        stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                                        creationflags=subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0)
        except subprocess.TimeoutExpired as error:
            raise DirectoryConflict("Cannot validate configuration") from error
        if validation.returncode or b"Configuration valid" not in validation.stdout:
            raise ValueError("Configuration rejected by server")
        if load_config(managed.config)[0] != revision:
            raise DirectoryConflict("Configuration changed")
        os.replace(pending, managed.config)
    finally:
        pending.unlink(missing_ok=True)


def save_settings(managed, body):
    if set(body) != {"revision", "values"} or not isinstance(body["values"], dict):
        raise ValueError("Invalid configuration")
    values = body["values"]
    if set(values) != set(DEFAULTS) or any(type(values[key]) is not type(default)
                                          for key, default in DEFAULTS.items()):
        raise ValueError("Invalid settings")
    with managed.lock:
        if managed.process or managed.closing:
            raise DirectoryConflict("Stop the instance before editing")
        revision, data = load_config(managed.config)
        if revision != body["revision"]:
            raise DirectoryConflict("Configuration changed")
        replace_config(managed, revision, dict(data, **values))
        return settings(managed)
# ROCLIC
