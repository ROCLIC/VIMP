# ROCLIC
import argparse
import json
from pathlib import Path
import secrets
import subprocess
import sys
import tempfile
import threading
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "sdk"))
import distribute as dist
import repository as repo


def rejected(fn, *args, match="", **kwargs):
    try:
        fn(*args, **kwargs)
    except (ValueError, OSError, subprocess.SubprocessError) as error:
        assert match in str(error), str(error)
        return
    raise AssertionError("Unexpected acceptance")


def exercise(root, tool):
    seed = root / "seed"
    seed.write_bytes(secrets.token_bytes(32))
    key = root / "public"
    store = root / "store"
    target = subprocess.check_output([tool, "--version"], text=True).split()[1]

    def package(name, version, deps=(), code="function on_tick(dt) end", **values):
        work = root / secrets.token_hex(6)
        folder = work / name
        folder.mkdir(parents=True)
        record = dict(name=name, version=version, dependencies=list(deps), script="main.lua",
                      serverPermissions=[], requiresVimp=">=" + target)
        record.update(values)
        (folder / "resource.json").write_text(json.dumps(record))
        (folder / "main.lua").write_text(code)
        public = work / "pub"
        sig = work / "sig"
        archive = work / "out.vimp"
        subprocess.run([tool, "sign", folder, seed, public, sig], check=True)
        if not key.exists():
            key.write_bytes(public.read_bytes())
        subprocess.run([tool, "pack", folder, key, sig, archive], check=True)
        return archive

    lib = package("lib", "1.9.0")
    row = repo.publish(tool, key, store, lib)["package"]
    rejected(repo.publish, tool, key, store, lib)
    with repo.serve(store, 0) as service:
        thread = threading.Thread(target=service.serve_forever, daemon=True)
        thread.start()
        url = f"http://127.0.0.1:{service.server_port}"
        try:
            schema = json.loads((Path(repo.__file__).parent / "index.schema.json").read_text())
            fields = schema["properties"]["packages"]["items"]
            assert set(fields["required"]) == set(fields["properties"]) == set(row)
            assert schema["properties"]["schema"]["const"] == repo.decode((store / "index.json").read_bytes())["schema"]
            assert repo.catalog(url) == [row]
            assert repo.fetch(url, row["sha256"] + ".vimp") == lib.read_bytes()
            rejected(repo.fetch, url, "../seed")
            assert repo.version("1.9.0") < repo.version("1.10.0") < repo.version("1.10.1") < repo.version("2.0.0")
            for bad in ("01.0.0", "1.0", "1.0.0-beta", "1.0.0.1"):
                rejected(repo.version, bad)
            for spec, valid, invalid in (("^1.2.0", "1.4.0", "2.0.0"), ("^0.2.1", "0.2.9", "0.3.0"),
                                         ("^0.0.5", "0.0.5", "0.0.6"), (">=1.0.0", "2.0.1", "0.8.0")):
                assert repo.matches(valid, spec) and not repo.matches(invalid, spec)

            # ROCLIC
            def publish(*args, **kwargs):
                return repo.publish(tool, key, store, package(*args, **kwargs))
            publish("lib", "1.10.0")
            publish("lib", "2.0.0")
            publish("bridge", "1.0.0", ["lib@1.9.0"])
            publish("port", "1.0.0", ["lib@^1.0.0", "bridge"])
            publish("broken", "1.0.0", ["lib@2.0.0", "bridge"])
            rows = repo.catalog(url)
            plan = repo.resolve(rows, "port", target)
            assert [(r["name"], r["version"]) for r in plan] == [
                ("bridge", "1.0.0"), ("lib", "1.9.0"), ("port", "1.0.0")]
            rejected(repo.resolve, rows, "broken", target, match="Conflict for lib")
            rejected(repo.resolve, [dict(row, dependencies=["lib"])], "lib", target, match="Cycle")
            rejected(repo.resolve, rows, "missing", target, match="No compatible")
            home = root / "live"
            cache = root / "cache"
            def install(path, **opts):
                return dist.deploy(tool, key, path, url, cache=cache, **opts)
            first = install(home, entry="port")
            assert first["downloads"] == 3
            lock = Path(first["lock"])
            def releases(report):
                return {r["name"]: r["version"] for r in json.loads(Path(report["lock"]).read_bytes())["packages"]}
            assert releases(first)["lib"] == "1.9.0"
            publish("port", "1.0.1", ["lib@^1.0.0", "bridge"])
            publish("port", "1.1.0", ["lib@^1.0.0"])
            publish("port", "2.0.0", ["lib@2.0.0"])
            assert releases(install(home, policy="patch"))["port"] == "1.0.1"
            # Fail the final pointer swap after all signed dependencies have been staged.
            before_swap = (home / "active.json").read_bytes()
            previous = home / "releases" / dist.active(home)["current"]
            original = {p.relative_to(previous): p.read_bytes() for p in previous.rglob("*") if p.is_file()}
            replace = repo.os.replace
            def interrupt(source, target):
                if Path(target) == home / "active.json":
                    raise OSError("Interrupted activation")
                return replace(source, target)
            with patch.object(repo.os, "replace", interrupt):
                rejected(install, home, policy="compatible", match="Interrupted activation")
            assert not list(home.glob(".pending-*"))
            assert (home / "active.json").read_bytes() == before_swap
            assert original == {p.relative_to(previous): p.read_bytes() for p in previous.rglob("*") if p.is_file()}
            dist.preflight(tool, previous / "resources", "port")
            upgrade = install(home, policy="compatible")
            assert releases(upgrade) == {"port": "1.1.0", "lib": "1.10.0"}
            next_release = install(home, policy="major")
            assert releases(next_release) == {"port": "2.0.0", "lib": "2.0.0"}
            def inventory(report):
                folder = Path(report["resources"])
                return {p.relative_to(folder): p.read_bytes() for p in folder.rglob("*") if p.is_file()}
            replay = install(root / "clean", lockfile=lock, offline=True)
            assert inventory(replay) == inventory(first) and replay["downloads"] == 0
            assert Path(replay["lock"]).read_bytes() == lock.read_bytes()
            artifact = store / (row["sha256"] + ".vimp")
            good = artifact.read_bytes()
            artifact.write_bytes(good[:-1] + bytes([good[-1] ^ 1]))
            rejected(dist.deploy, tool, key, root / "corrupt", url, "lib@1.9.0", match="Integrity")
            artifact.write_bytes(good)
            wrong = root / "untrusted"
            wrong.write_bytes(secrets.token_bytes(32))
            rejected(dist.deploy, tool, wrong, root / "wrong", url, "lib")
            assert not (root / "wrong/active.json").exists()
            damaged = next(cache.glob("lib-1.9.0-*.vimp"))
            damaged.write_bytes(bytes(len(good)))
            repaired = install(root / "repaired", lockfile=lock)
            assert repaired["downloads"] == 1 and damaged.read_bytes() == good
            assert len(list(cache.glob("lib-*.vimp"))) == 3
            publish("port", "2.0.1", ["lib@2.0.0"], code="function on_tick() while true do end end")
            before = dist.active(home)
            rejected(install, home, policy="patch", match="Preflight")
            assert dist.active(home) == before
            rollback = install(home, rollback=True)
            assert inventory(rollback) == inventory(upgrade)
            changed = json.loads(lock.read_bytes())
            changed["packages"] = [dict(item, requiresVimp=">=0.0.0") for item in changed["packages"]]
            forged = root / "changed.lock"
            forged.write_bytes(repo.encode(changed))
            rejected(install, root / "tampered", lockfile=forged, match="Metadata disagrees")
            assert not (root / "tampered/active.json").exists()
            publish("future", "1.0.0", requiresVimp=">=999.0.0")
            rejected(install, root / "future", entry="future", match="No compatible")
            publish("depends", "1.0.0", ["future"])
            rejected(install, root / "requires", entry="depends", match="No compatible")
            assert not (root / "requires/active.json").exists()
            assert not (root / "future/active.json").exists()
            for bad in (dict(row, extra=1), dict(row, sha256="invalid"), dict(row, bytes=True),
                        dict(row, dependencies=["../lib"]), dict(row, requiresVimp="1.0")):
                rejected(repo.validate, [bad])
            flagged = publish("review", "1.0.0", ["lib"], serverPermissions=["network", "storage"])
            warnings = install(root / "review", entry="review")["warnings"]
            assert len(flagged["warnings"]) == len(warnings) == 2
            assert "Combined network" in warnings[1] and "Open dependency" in warnings[0]
            cli = Path(dist.__file__)
            listing = json.loads(subprocess.check_output([sys.executable, cli, "search", url, "bridge"]))
            assert [r["name"] for r in listing] == ["bridge"]
            local = root / "private"
            proc = subprocess.check_output([sys.executable, cli, "--tool", tool, "install", local,
                                            key, store, "--entry", "port@1.1.0"])
            assert inventory(json.loads(proc)) == inventory(upgrade)
            assert subprocess.check_output([sys.executable, cli, "path", local], text=True).strip() == json.loads(proc)["resources"]
        finally:
            service.shutdown()
            thread.join(timeout=3)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", type=Path, required=True)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="vimp-repo-") as temp:
        exercise(Path(temp), args.tool.resolve())
# ROCLIC
