# ROCLIC
"""Install and update signed VIMP dependency graphs."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import secrets
import subprocess
import sys
import tempfile

import bundle
import repository as repo
from resource_lab import DEFAULT


def active(home):
    state = repo.decode(bundle.read(home / "active.json"))
    if (not isinstance(state, dict) or set(state) != {"current", "previous"}
            or not all(isinstance(value, str) and re.fullmatch("[0-9a-f]{32}", value)
                       for value in state.values() if value is not None)
            or state["current"] is None):
        raise ValueError("Invalid activation")
    return state


def validate_lock(lock, key, target):
    if (not isinstance(lock, dict) or set(lock) != {"schema", "key", "entry", "packages"}
            or lock["schema"] != "vimp-lock-1" or lock["key"] != key):
        raise ValueError("Unexpected lock format or trust key")
    rows = lock["packages"]
    if len(repo.validate(rows)) > 24 or repo.resolve(rows, lock["entry"], target) != rows:
        raise ValueError("Incomplete, unordered or ambiguous lock")
    return lock


def read_lock(path, key, target):
    return validate_lock(repo.decode(bundle.read(path)), key, target)


def get_artifact(source, cache, row, offline):
    digest = row["sha256"]
    path = cache / (row["name"] + "-" + row["version"] + "-" + digest + ".vimp")

    def valid(data):
        return len(data) == row["bytes"] and hashlib.sha256(data).hexdigest() == digest

    if path.is_file() and not path.is_symlink() and path.stat().st_size == row["bytes"]:
        content = bundle.read(path)
        if valid(content):
            return content, None
    if offline:
        raise ValueError("No intact offline package for " + row["name"])
    content = repo.fetch(source, digest + ".vimp")
    if not valid(content):
        raise ValueError("Integrity failure for " + row["name"])
    return content, path


def update_rule(previous, policy):
    installed = {row["name"]: repo.version(row["version"]) for row in previous}
    if policy not in ("patch", "compatible", "major"):
        raise ValueError("Unknown update policy")

    def allowed(row):
        old = installed.get(row["name"])
        if old is None:
            return True
        new = repo.version(row["version"])
        if new < old:
            return False
        if policy == "patch":
            return new[:2] == old[:2]
        if policy == "compatible":
            return repo.matches(row["version"], "^" + ".".join(map(str, old)))
        return True

    return allowed


def preflight(tool, path, entry):
    for side in ("check", "check-client"):
        result = subprocess.run([tool, side, path, "--entry", entry], capture_output=True, timeout=15)
        if result.returncode:
            raise ValueError("Preflight " + side + " failed: " + result.stderr[:512].decode("utf8", "replace"))


def deploy(tool, key, home, source, entry=None, *, policy=None, lockfile=None,
           cache=None, offline=False, rollback=False):
    if key.stat().st_size != 32:
        raise ValueError("Invalid public key size")
    target = subprocess.check_output([tool, "--version"], text=True, timeout=5).split()[1]
    fingerprint = hashlib.sha256(key.read_bytes()).hexdigest()
    cache = cache or home / "cache"
    with repo.writer(home):
        before = active(home) if (home / "active.json").exists() else {"current": None, "previous": None}
        if rollback or policy:
            release = before["previous" if rollback else "current"]
            if not release:
                raise ValueError("No matching release")
            earlier = home / "releases" / release
            prior = read_lock(earlier / "vimp.lock", fingerprint, target)
            entry = prior["entry"]
        elif before["current"]:
            raise ValueError("Already installed, use update")
        if rollback:
            lock = prior
        elif lockfile:
            lock = read_lock(lockfile, fingerprint, target)
            entry = lock["entry"]
        else:
            if offline:
                raise ValueError("Offline installation requires a lock")
            rows = repo.catalog(source)
            rule = update_rule(prior["packages"], policy) if policy else None
            plan = repo.resolve(rows, entry, target, rule)
            lock = {"schema": "vimp-lock-1", "entry": entry, "key": fingerprint, "packages": plan}
        name = repo.requirement(entry)[0]
        # ROCLIC
        warnings, downloads = [], 0
        with tempfile.TemporaryDirectory(prefix=".stage-", dir=home) as temp:
            stage = Path(temp) / "release"
            resources = stage / "resources"
            resources.mkdir(parents=True)
            for row in lock["packages"]:
                if rollback:
                    folder = earlier / "resources" / row["name"]
                    artifact = Path(temp) / (row["name"] + ".vimp")
                    subprocess.run([tool, "pack", folder, key, folder / "vimp.sig", artifact],
                                   check=True, timeout=10)
                    data, write_to = bundle.read(artifact), None
                else:
                    data, write_to = get_artifact(source, cache, row, offline)
                manifest, _ = bundle.verified(data, tool, key, resources)
                if repo.metadata(manifest, data) != row:
                    raise ValueError("Metadata disagrees with signed manifest")
                for risk in repo.risks(manifest, lock["packages"]):
                    warnings.append(row["name"] + ": " + risk)
                    print("VIMP warning:", warnings[-1], file=sys.stderr)
                if write_to:
                    repo.atomic(write_to, data)
                    downloads += 1
            preflight(tool, resources, name)
            repo.atomic(stage / "vimp.lock", repo.encode(lock))
            identity = secrets.token_hex(16)
            dest = home / "releases" / identity
            dest.parent.mkdir(exist_ok=True)
            stage.rename(dest)
            pointer = home / "active.json"
            try:
                repo.atomic(pointer, repo.encode({"current": identity, "previous": before["current"]}))
            except OSError:
                # Reclaim only this attempt, never a published or indeterminate release.
                try:
                    state = active(home)
                except FileNotFoundError:
                    state = {"current": None, "previous": None}
                except (OSError, ValueError):
                    state = None
                if state == before and identity not in before.values():
                    dest.rename(stage)
                raise
        return {"entry": name, "resources": str(dest / "resources"), "lock": str(dest / "vimp.lock"),
                "downloads": downloads, "warnings": warnings}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", default=DEFAULT, type=Path)
    subs = parser.add_subparsers(dest="mode", required=True)
    serve = subs.add_parser("serve")
    serve.add_argument("directory", type=Path)
    serve.add_argument("--port", type=int, default=8090)
    publish = subs.add_parser("publish")
    for field in ("directory", "archive", "key"):
        publish.add_argument(field, type=Path)
    search = subs.add_parser("search")
    search.add_argument("source")
    search.add_argument("query", nargs="?", default="")
    current = subs.add_parser("path")
    current.add_argument("home", type=Path)
    for mode in ("install", "update", "rollback"):
        cmd = subs.add_parser(mode)
        cmd.add_argument("home", type=Path)
        cmd.add_argument("key", type=Path)
        if mode != "rollback":
            cmd.add_argument("source")
            cmd.add_argument("--cache", type=Path)
        if mode == "install":
            choice = cmd.add_mutually_exclusive_group(required=True)
            choice.add_argument("--entry")
            choice.add_argument("--lock", type=Path)
            cmd.add_argument("--offline", action="store_true")
        if mode == "update":
            cmd.add_argument("--policy", choices=["patch", "compatible", "major"], default="compatible")
    args = parser.parse_args()
    if args.mode == "serve":
        with repo.serve(args.directory, args.port) as service:
            print(f"VIMP http://127.0.0.1:{service.server_port}", flush=True)
            service.serve_forever()
    elif args.mode == "path":
        print(args.home / "releases" / active(args.home)["current"] / "resources")
    elif args.mode == "search":
        print(json.dumps([row for row in repo.catalog(args.source) if args.query in row["name"]]))
    elif args.mode == "publish":
        print(json.dumps(repo.publish(args.tool, args.key, args.directory, args.archive)))
    else:
        print(json.dumps(deploy(args.tool, args.key, args.home, getattr(args, "source", ""),
                                getattr(args, "entry", None), policy=getattr(args, "policy", None),
                                cache=getattr(args, "cache", None), lockfile=getattr(args, "lock", None),
                                offline=getattr(args, "offline", False), rollback=args.mode == "rollback")))


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, RecursionError, subprocess.SubprocessError) as error:
        sys.exit(str(error))
# ROCLIC
