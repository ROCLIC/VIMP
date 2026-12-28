# ROCLIC
"""VIMP community repository with immutable artifacts and signed resource validation."""
from contextlib import contextmanager
import hashlib
from http.server import BaseHTTPRequestHandler, HTTPServer
import json
import os
from pathlib import Path
import re
import secrets
import sys
import tempfile
import urllib.parse
import urllib.request

import bundle

VERSION = r"(?:0|[1-9][0-9]{0,5})(?:\.(?:0|[1-9][0-9]{0,5})){2}"
RANGE = re.compile(r"(?:>=|\^)?" + VERSION)
DIGEST = re.compile("[0-9a-f]{64}")
INDEX = "index.json"
MAX_INDEX = 1048576


def encode(data):
    return (json.dumps(data, sort_keys=True, separators=(",", ":")) + "\n").encode()


def decode(data):
    def unique(items):
        result = dict(items)
        if len(result) != len(items):
            raise ValueError("Duplicate field")
        return result
    if len(data) > MAX_INDEX:
        raise ValueError("Index too large")
    return json.loads(data.decode("utf8"), object_pairs_hook=unique)


def atomic(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    pending = path.with_name(".pending-" + secrets.token_hex(16))
    out = pending.open("xb")
    try:
        with out:
            out.write(data)
            out.flush()
            os.fsync(out.fileno())
        os.replace(pending, path)
    except OSError:
        # Only discard the uncommitted temporary file that this call created.
        pending.unlink(missing_ok=True)
        raise


@contextmanager
def writer(folder):
    folder.mkdir(parents=True, exist_ok=True)
    with (folder / ".writer").open("a+b") as lock:
        lock.seek(0)
        if os.name == "nt":
            import msvcrt
            msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
        else:
            import fcntl
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        yield


class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *args, **kwargs):
        raise ValueError("Repository redirects are disabled")


def fetch(source, name):
    if name != INDEX and not re.fullmatch(r"[0-9a-f]{64}\.vimp", name):
        raise ValueError("Unknown artifact")
    if "://" not in source:
        path = Path(source) / name
        if path.is_symlink() or not path.is_file():
            raise ValueError("Missing repository file")
        return bundle.read(path)
    url = urllib.parse.urlsplit(source)
    local = url.scheme == "http" and url.hostname in ("127.0.0.1", "::1")
    if ((url.scheme != "https" and not local) or not url.hostname or url.username is not None
            or url.query or url.fragment):
        raise ValueError("Expected HTTPS or loopback")
    opener = urllib.request.build_opener(NoRedirect(), urllib.request.ProxyHandler({}))
    with opener.open(source.rstrip("/") + "/" + name, timeout=10) as response:
        if response.status != 200:
            raise ValueError("Repository unavailable")
        data = response.read(bundle.LIMIT + 1)
    if len(data) > bundle.LIMIT:
        raise ValueError("Repository response too large")
    return data


def serve(root, port):
    class Repository(BaseHTTPRequestHandler):
        def setup(self):
            super().setup()
            self.connection.settimeout(5)

        def do_GET(self):
            try:
                raw = fetch(str(root), self.path[1:])
            except (OSError, ValueError):
                return self.send_error(404)
            self.send_response(200)
            self.send_header("Content-Type", "application/octet-stream")
            self.send_header("Content-Length", str(len(raw)))
            self.end_headers()
            self.wfile.write(raw)

    return HTTPServer(("127.0.0.1", port), Repository)


def version(text):
    if not isinstance(text, str) or not re.fullmatch(VERSION, text):
        raise ValueError("Expected stable VIMP version x.y.z")
    return tuple(map(int, text.split(".")))


def matches(candidate, constraint):
    if not constraint:
        return True
    if not isinstance(constraint, str) or not RANGE.fullmatch(constraint):
        raise ValueError("Invalid version range")
    target = version(constraint.lstrip("^>="))
    current = version(candidate)
    if constraint.startswith(">="):
        return current >= target
    if constraint.startswith("^"):
        fixed = 1 if target[0] else 2 if target[1] else 3
        return current >= target and current[:fixed] == target[:fixed]
    return current == target


def requirement(spec):
    if not isinstance(spec, str):
        raise ValueError("Invalid requirement")
    name, at, constraint = spec.partition("@")
    if not bundle.NAME.fullmatch(name) or not bundle.safe(name) or (at and not RANGE.fullmatch(constraint)):
        raise ValueError("Invalid requirement")
    return name, constraint


def metadata(manifest, data):
    return {"name": manifest["name"], "version": manifest["version"],
            "dependencies": manifest.get("dependencies", []),
            "requiresVimp": manifest.get("requiresVimp", ">=0.0.0"),
            "sha256": hashlib.sha256(data).hexdigest(), "bytes": len(data)}


def validate(rows):
    if not isinstance(rows, list) or len(rows) > 2048:
        raise ValueError("Invalid package count")
    identities = set()
    for row in rows:
        if not isinstance(row, dict) or set(row) != {"name", "version", "dependencies", "requiresVimp", "sha256", "bytes"}:
            raise ValueError("Invalid package metadata")
        name = row["name"]
        if (not isinstance(name, str) or not bundle.NAME.fullmatch(name) or not bundle.safe(name)
                or not isinstance(row["sha256"], str) or not DIGEST.fullmatch(row["sha256"])
                or type(row["bytes"]) is not int or not 1 <= row["bytes"] <= bundle.LIMIT
                or not isinstance(row["requiresVimp"], str) or not RANGE.fullmatch(row["requiresVimp"])):
            raise ValueError("Invalid package fields")
        key = name, version(row["version"])
        deps = row["dependencies"]
        if (key in identities or not isinstance(deps, list) or len(deps) > 23
                or len({requirement(d)[0] for d in deps}) != len(deps)):
            raise ValueError("Duplicate release or invalid dependencies")
        identities.add(key)
    return rows


def catalog(source):
    record = decode(fetch(source, INDEX))
    if (not isinstance(record, dict) or set(record) != {"schema", "packages"}
            or record["schema"] != "vimp-index-1"):
        raise ValueError("Unsupported index schema")
    return validate(record["packages"])


# ROCLIC
def resolve(rows, entry, target, policy=None):
    candidates = {}
    for row in sorted(validate(rows), key=lambda item: version(item["version"]), reverse=True):
        candidates.setdefault(row["name"], []).append(row)
    budget = 10000
    problem = "No solution"

    def search(selected, work):
        nonlocal budget, problem
        if not work:
            return selected
        spec, chain = work[0]
        name, wanted = requirement(spec)
        if name in chain:
            problem = "Cycle: " + " -> ".join((*chain, name))
            return None
        if name in selected:
            if matches(selected[name]["version"], wanted):
                return search(selected, work[1:])
            problem = "Conflict for " + spec + " with " + selected[name]["version"]
            return None
        if len(selected) >= 24:
            problem = "Dependency closure exceeds 24"
            return None
        problem = "No compatible release for " + spec + " on VIMP " + target
        for row in candidates.get(name, []):
            budget -= 1
            if budget < 0:
                raise ValueError("Resolution limit reached")
            if (not matches(row["version"], wanted) or not matches(target, row["requiresVimp"])
                    or (policy and not policy(row))):
                continue
            deps = [(item, (*chain, name)) for item in row["dependencies"]]
            done = search({**selected, name: row}, deps + work[1:])
            if done:
                return done
        return None

    result = search({}, [(entry, ())])
    if not result:
        raise ValueError(problem)
    return sorted(result.values(), key=lambda row: row["name"])


def risks(manifest, rows):
    warnings = []
    for spec in manifest.get("dependencies", []):
        name, constraint = requirement(spec)
        if not constraint or constraint.startswith(">="):
            warnings.append("Open dependency range: " + spec)
        if not any(item["name"] == name and matches(item["version"], constraint) for item in rows):
            warnings.append("Missing dependency: " + spec)
    for field, entry in (("serverPermissions", "script"), ("clientPermissions", "clientScript")):
        if entry in manifest:
            if field not in manifest:
                warnings.append("Implicit capabilities: " + field)
            elif "network" in manifest[field] and "storage" in manifest[field]:
                warnings.append("Combined network and storage access")
    if "requiresVimp" not in manifest:
        warnings.append("Unspecified runtime version")
    if "uiPage" in manifest:
        warnings.append("Review interface scripts")
    return warnings


def publish(tool, key, root, archive):
    data = bundle.read(archive)
    with tempfile.TemporaryDirectory() as temp:
        stage = Path(temp) / "stage"
        stage.mkdir()
        manifest, _ = bundle.verified(data, tool, key, stage)
    with writer(root):
        rows = catalog(str(root)) if (root / INDEX).exists() else []
        row = metadata(manifest, data)
        validate(rows + [row])
        warnings = risks(manifest, rows)
        for warning in warnings:
            print("VIMP warning:", warning, file=sys.stderr)
        index = encode({"schema": "vimp-index-1", "packages": rows + [row]})
        if len(index) > MAX_INDEX:
            raise ValueError("Repository index full")
        atomic(root / (row["sha256"] + ".vimp"), data)
        atomic(root / INDEX, index)
        return {"package": row, "warnings": warnings}
# ROCLIC
