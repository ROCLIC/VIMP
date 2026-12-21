# ROCLIC
"""Validated edits of a supervisor-owned configuration."""
import hashlib
import json
import os
import re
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
def replace_config(managed, revision, data, *, original=None):
    raw = original if original is not None else (json.dumps(data, ensure_ascii=False, allow_nan=False, separators=(",", ":")) + "\n").encode()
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


def backup_directory(managed):
    root = managed.config.with_name(managed.config.name + ".backups")
    if root.is_symlink() or (os.name == "nt" and root.is_junction()):
        raise DirectoryConflict("Invalid backup directory")
    return root


def backups(managed):
    root = backup_directory(managed)
    if not root.exists():
        return []
    result = []
    for path in root.iterdir():
        if len(result) >= 64:
            raise DirectoryConflict("Backup limit exceeded")
        if re.fullmatch("[a-f0-9]{64}", path.name) and not path.is_symlink() and path.is_file():
            result.append({"id": path.name, "time": int(path.stat().st_mtime)})
    return sorted(result, key=lambda b: b["time"], reverse=True)


def recover(managed, body):
    with managed.lock:
        if managed.process or managed.closing:
            raise DirectoryConflict("Stop before changing backups")
        current, data = load_config(managed.config)
        if current != body.get("revision"):
            raise DirectoryConflict("Configuration changed")
        root = backup_directory(managed)
        if set(body) == {"revision", "action"} and body["action"] == "create":
            root.mkdir(mode=0o700, exist_ok=True)
            with managed.config.open("rb") as stream:
                raw = stream.read(16385)
            key = hashlib.sha256(raw).hexdigest()
            if key != current:
                raise DirectoryConflict("Configuration changed")
            path = root / key
            if not path.exists():
                if len(backups(managed)) >= 64:
                    raise DirectoryConflict("Backup capacity reached")
                with os.fdopen(create_private(path), "wb") as stream:
                    stream.write(raw)
                    stream.flush()
                    os.fsync(stream.fileno())
            if load_config(path)[0] != key:
                raise ValueError("Damaged backup")
        elif (set(body) == {"revision", "action", "id"} and body["action"] == "restore"
              and isinstance(body["id"], str) and re.fullmatch("[a-f0-9]{64}", body["id"])):
            key = body["id"]
            digest, saved = load_config(root / key)
            if digest != key:
                raise ValueError("Damaged backup")
            with (root / key).open("rb") as stream:
                original = stream.read(16385)
            if hashlib.sha256(original).hexdigest() != key:
                raise DirectoryConflict("Backup changed")
            replace_config(managed, current, saved, original=original)
        else:
            raise ValueError("Invalid backup request")
        return key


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
