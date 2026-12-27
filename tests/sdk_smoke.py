# ROCLIC
import argparse
import json
import pathlib
import subprocess
import tempfile


from package_cases import verify_packages
from migration_cases import verify_cases

def invoke(tool, *args, success=True, expected_code=None):
    result = subprocess.run(
        [tool, *args], capture_output=True, encoding="utf-8", errors="replace",
        timeout=5, check=False,
    )
    if expected_code is None:
        matched = (result.returncode == 0) == success
    else:
        matched = result.returncode == expected_code
    if not matched:
        raise AssertionError((args, result.returncode, result.stdout, result.stderr))
    return result


def run(tool, *args, success=True, expected_code=None):
    result = invoke(tool, *args, success=success, expected_code=expected_code)
    return result.stdout + result.stderr


# ROCLIC
def read_profile(tool, command, root, *options, ticks, expected_code=0):
    result = invoke(tool, command, root, *options, expected_code=expected_code)
    report = json.loads(result.stdout)
    assert report["ticks"] == ticks, report
    resources = {resource["name"]: resource for resource in report["resources"]}
    assert len(resources) == len(report["resources"]), report
    for resource in resources.values():
        assert type(resource["active"]) is bool, resource
        for field in ("ticks", "tick_wall_ns", "max_tick_wall_ns", "lua_heap_bytes", "lua_peak_heap_bytes"):
            assert type(resource[field]) is int and resource[field] >= 0, (field, resource)
        assert 1 <= resource["ticks"] <= ticks, resource
        assert 0 <= resource["max_tick_wall_ns"] <= resource["tick_wall_ns"], resource
        assert resource["tick_wall_ns"] > 0, resource
        assert resource["lua_peak_heap_bytes"] > 0, resource
        assert resource["lua_peak_heap_bytes"] >= resource["lua_heap_bytes"], resource
    return resources, report["failures"]


def verify_runtime_profiles(tool, root):
    for command, options, ticks in (
        ("profile", (), 10),
        ("profile-client", ("--ticks", "7"), 7),
    ):
        resources, failures = read_profile(tool, command, root, *options, ticks=ticks)
        assert not failures and set(resources) == {"orbit"}, (resources, failures)
        assert resources["orbit"]["active"] and resources["orbit"]["lua_heap_bytes"] > 0, resources
    for command, ticks in (("profile", "0"), ("profile-client", "301")):
        result = invoke(tool, command, root, "--ticks", ticks, expected_code=1)
        assert "[FATAL]" in result.stderr, result


def verify_configured_budgets(tool):
    with tempfile.TemporaryDirectory(prefix="vimp-limits-") as path:
        root = pathlib.Path(path) / "resources"
        root.mkdir()
        for name in ("worker", "neighbor"):
            run(tool, "init", root, name, "paired")
            for side in ("main.lua", "client.lua"):
                (root / name / side).write_text(
                    "function on_tick() local n=0 for i=1,2000 do n=n+i end end", encoding="utf8")
        config = root.parent / "limits.json"
        limits = dict(heapKiB=512, instructionBlocks=1, cpuUnitsPerTick=0)
        config.write_text(json.dumps({"resourceBudgets": {"worker": limits},
                                      "resourceSettings": {"worker": {"label": "private-marker"}}}))
        for command in ("profile", "profile-client"):
            rows, failures = read_profile(tool, command, root, ticks=10)
            assert not failures and all(r["active"] for r in rows.values())
            options = ["--budgets", config, "--ticks", "8"]
            if command == "profile-client":
                options = options[2:] + options[:2]
            result = invoke(tool, command, root, *options, expected_code=1)
            assert "private-marker" not in result.stdout + result.stderr
            report = json.loads(result.stdout)
            assert report["ticks"] == 8
            assert [f["name"] for f in report["failures"]] == ["worker"]
            assert "execution budget" in report["failures"][0]["reason"]
            rows = {row["name"]: row for row in report["resources"]}
            assert rows["worker"]["budget"] == limits and not rows["worker"]["active"]
            assert rows["neighbor"]["budget"]["instructionBlocks"] == 25
            assert rows["neighbor"]["active"] and rows["neighbor"]["ticks"] > 1
        for options in (("--ticks", "1", "--ticks", "2"), ("--budgets",),
                        ("--budgets", config, "--budgets", config), ("--unknown", "x")):
            invoke(tool, "profile", root, *options, expected_code=1)
        for invalid in ('{}', '{"resourceBudgets":{"worker":{"heapKiB":1}}}',
                        '{"resourceBudgets":{"missing":{"instructionBlocks":2}}}',
                        '{"resourceBudgets":{},"resourceBudgets":{}}', '{"private-marker":'):
            config.write_text(invalid)
            result = invoke(tool, "profile", root, "--budgets", config, expected_code=1)
            assert not result.stdout and "private-marker" not in result.stderr


def verify_cpu(tool):
    with tempfile.TemporaryDirectory(prefix="vimp-cpu-") as path:
        root = pathlib.Path(path)
        for name, body in (("idle", "function on_tick() end"),
                           ("work", "local t = {}\nfunction on_tick(dt) for i=1,1000 do t[i]=i*dt end end")):
            run(tool, "init", root, name)
            (root / name / "main.lua").write_text(body, encoding="utf8")
        rows, failures = read_profile(tool, "profile", root, "--ticks", "180", ticks=180)
        assert not failures
        unit = "thread_cpu_ns" if "thread_cpu_ns" in rows["idle"] else "thread_cpu_cycles"
        for row in rows.values():
            assert row["ticks"] == row["cpu_samples"] == 180
        assert rows["work"][unit] > rows["idle"][unit]
        assert rows["work"]["lua_heap_bytes"] > rows["idle"]["lua_heap_bytes"]
        print([(name, unit, row[unit], row["lua_heap_bytes"]) for name, row in rows.items()])


def verify_watchdog_profile(tool, root):
    run(tool, "init", root, "watchdog")
    (root / "watchdog" / "main.lua").write_text(
        "function on_tick() while true do end end\n", encoding="utf-8"
    )
    resources, failures = read_profile(
        tool, "profile", root, "--ticks", "12", ticks=12, expected_code=1
    )
    assert set(resources) == {"orbit", "watchdog"}, resources
    assert len(failures) == 1 and failures[0]["name"] == "watchdog", failures
    assert "execution budget" in failures[0]["reason"], failures
    stopped = resources["watchdog"]
    healthy = resources["orbit"]
    assert stopped["failure"] == failures[0]["reason"]
    assert not healthy["failure"] and not stopped["dependencies"]
    assert not stopped["active"] and stopped["ticks"] == 1, stopped
    assert stopped["lua_heap_bytes"] == 0 and stopped["lua_peak_heap_bytes"] > 0, stopped
    assert healthy["active"] and healthy["lua_heap_bytes"] > 0, healthy
    assert healthy["ticks"] > stopped["ticks"], (stopped, healthy)


def verify_manifest_audit(tool, root):
    resource = root / "migration"
    dependency = root / "provided"
    resource.mkdir()
    dependency.mkdir()
    (dependency / "resource.json").write_text('{"name":"provided","script":"main.lua"}', encoding="utf-8")
    (dependency / "main.lua").write_text("-- present", encoding="utf-8")
    for name in ("server.lua", "client.lua", "shared.lua"):
        (resource / name).write_text("This is deliberately invalid Lua.", encoding="utf-8")
    manifest = resource / "fxmanifest.lua"
    literal = (
        "--[=[ server_script 'ignored.lua' ]=]\n"
        "fx_version 'cerulean'\n"
        "server_scripts({'server.lua';})\n"
        'client_script("client.lua"); shared_script "shared.lua"\n'
        "dependencies { 'provided' }\n"
    )
    manifest.write_text(literal, encoding="utf-8-sig")
    before = {file.name: file.read_bytes() for file in resource.iterdir()}
    output = run(tool, "audit", manifest, expected_code=0)
    for line in (
        "[MAP] name = migration", "[MAP] script = server.lua", "[MAP] clientScript = client.lua",
        "[MAP] sharedScript = shared.lua", "[MAP] dependencies += provided", "literal manifest candidate",
    ):
        assert line in output, output
    assert "ignored.lua" not in output and "[REVIEW]" not in output, output
    assert {file.name: file.read_bytes() for file in resource.iterdir()} == before

    manifest.write_text(
        literal
        + "server_scripts { '../outside.lua', 'wildcard*.lua', 'absent.lua' }\n"
        + "file 'ui.html'\nui_page 'ui.html'\nserver_export 'invalid method'\n"
        + "dependencies { 'missing', 'provided', '/server:123' }\n"
        + "local dynamic_entry = 'server.lua'\n",
        encoding="utf-8",
    )
    output = run(tool, "audit", manifest, expected_code=2)
    for line in (
        "combine multiple files", "without directories or globs", "absent.lua: script is missing",
        "asset packaging", "interface loading", "adapt exports", "missing: sibling dependency",
        "unique, valid sibling", "scan stopped", "manual review required",
    ):
        assert line in output, output

    manifest.write_bytes(b" " * 32769)
    assert "1..32768 bytes" in run(tool, "audit", manifest, expected_code=1)


def verify_migration(tool, root):
    destination = root.parent / "converted"
    for name, side, api in (("clock", "server", "Citizen."), ("notice", "client", "")):
        src = root / name
        src.mkdir()
        manifest = src / "fxmanifest.lua"
        manifest.write_text(f"{side}_script 'entry.lua'\n", encoding="utf-8")
        code = f"""
            local complete = 0
            {api}CreateThread(function() {api}Wait(40) complete = complete + 1 end)
            {api}SetTimeout(60, function() complete = complete + 1 end)
            function on_tick()
                if timers.now() > 0.2 and complete ~= 2 then failed() end
            end
        """
        (src / "entry.lua").write_text(code, encoding="utf-8")
        before = {p.name: p.read_bytes() for p in src.iterdir()}
        assert "outside" in run(tool, "migrate", manifest, src / "nested", expected_code=1)
        assert "[MIGRATE] Created" in run(tool, "migrate", manifest, destination)
        result = destination / name
        snapshot = {p.name: p.read_bytes() for p in result.iterdir()}
        assert snapshot[f"{side}.lua"] == before["entry.lua"]
        assert "already exists" in run(tool, "migrate", manifest, destination, expected_code=1)
        assert snapshot == {p.name: p.read_bytes() for p in result.iterdir()}
        assert before == {p.name: p.read_bytes() for p in src.iterdir()}
    for operation, expected in (("check", "clock"), ("check-client", "notice")):
        assert run(tool, operation, destination).strip() == f"[RESOURCE] Passed {expected}"
    invalid = root / "dynamic"
    invalid.mkdir()
    path = invalid / "fxmanifest.lua"
    path.write_text("server_script(generate_path())", encoding="utf-8")
    assert "scan stopped" in run(tool, "migrate", path, destination, expected_code=2)
    assert not (destination / "dynamic").exists()


def verify_manifest_diagnostics(tool, root):
    src = root / "diagnostics"
    src.mkdir()
    manifest = src / "fxmanifest.lua"
    (src / "main.lua").write_text("missing()", encoding="utf-8")
    destination = root.parent / "invalid-output"
    for expression, message in (
        ("unmapped 'test'", "unmapped: directive has no manifest mapping"),
        ("client_scripts {}", "client_scripts: empty declaration"),
        ("client_script(dynamic())", "scan stopped"),
        ("client_script 'missing", "unterminated string"),
        ("--[==[ unterminated", "unterminated block comment"),
        ("dependency '../escape'", "expected a unique"),
    ):
        manifest.write_bytes(("server_script 'main.lua'\r\n-- ignored\r" + expression).encode())
        for operation, args in (("audit", []), ("migrate", [destination])):
            output = run(tool, operation, manifest, *args, expected_code=2)
            assert "[REVIEW] line 3 " in output and message in output, output
            assert not destination.exists()


def verify_native_manifest(tool, root):
    group = root.parent / "native"
    src = group / "sample"
    src.mkdir(parents=True)
    path = src / "resource.json"
    (src / "main.lua").write_text("function on_tick() end", encoding="utf-8")
    valid = {"name": "sample", "script": "main.lua", "clientScript": "main.lua"}
    for mode in ("check", "check-client"):
        path.write_text(json.dumps(valid), encoding="utf-8")
        assert "Passed sample" in run(tool, mode, group)
        for bad in (
            "[]", '{"name":"sample"}', '{"name":"sample","name":"sample","script":"main.lua"}',
            json.dumps({**valid, "name": "another"}),
            json.dumps({**valid, "dependencies": ["missing", "missing"]}),
            json.dumps({**valid, "dependencies": ["a"] * 8}),
            json.dumps({**valid, "dependencies": "test"}),
            json.dumps({**valid, "unknown": 1}),
            json.dumps({**valid, "sharedScript": "../escape.lua"}),
            json.dumps({**valid, "script": False}),
            json.dumps(valid) + " " * 4096,
        ):
            path.write_text(bad, encoding="utf-8")
            assert "[FATAL]" in run(tool, mode, group, expected_code=1)


def verify_side_entries(tool, root, side, wrong_context, check, opposite):
    src = root / f"{side}_list"
    src.mkdir()
    destination = root.parent / f"{side}_output"
    manifest = src / "fxmanifest.lua"
    manifest.write_text(f"{side}_script 'one.lua'\n{side}_scripts {{'two.lua','three.lua'}}", encoding="utf-8")
    (src / "one.lua").write_text("local secret = 2; step = 1; return 7", encoding="utf-8")
    (src / "two.lua").write_text("if secret or step ~= 1 then failed() end; step = 2 -- end", encoding="utf-8")
    (src / "three.lua").write_text(
        f"if step ~= 2 or {wrong_context} then failed() end; step = 3", encoding="utf-8-sig")
    run(tool, "migrate", manifest, destination)
    assert f"Passed {side}_list" in run(tool, check, destination)
    assert "Passed" not in run(tool, opposite, destination)
    manifest.write_text(f"{side}_script 'one.lua'\n" * 17, encoding="utf-8")
    assert "at most 16" in run(tool, "audit", manifest, expected_code=2)


def verify_server_entries(tool, root):
    verify_side_entries(tool, root, "server", "not world", "check", "check-client")


def verify_client_entries(tool, root):
    verify_side_entries(tool, root, "client", "world or storage", "check-client", "check")


def verify_shared_entries(tool, root):
    src = root / "both"
    src.mkdir()
    destination = root.parent / "both_output"
    manifest = src / "fxmanifest.lua"
    manifest.write_text("client_script 'ui.lua'\nshared_scripts {'start.lua', 'more.lua'}\n"
                        "server_script 'server.lua'", encoding="utf-8")
    (src / "start.lua").write_text("if stage then failed() end; stage = 1", encoding="utf-8")
    (src / "more.lua").write_text("stage = stage + 1", encoding="utf-8")
    for name, condition in (("server", "not world"), ("ui", "world")):
        (src / f"{name}.lua").write_text(
            f"if stage ~= 2 or {condition} then failed() end; stage = 3", encoding="utf-8")
    run(tool, "migrate", manifest, destination)
    for check in ("check", "check-client"):
        assert "Passed both" in run(tool, check, destination)


def verify_dependency_order(tool, root):
    destination = root.parent / "ordered"
    for name, deps in (("rootlib", ""), ("zlib", "dependency 'rootlib'"),
                       ("alpha", "dependencies {'zlib','rootlib'}")):
        src = root / name
        src.mkdir()
        (src / "entry.lua").write_text("started = true", encoding="utf-8")
        manifest = src / "fxmanifest.lua"
        manifest.write_text("server_script 'entry.lua'\n" + deps, encoding="utf-8")
        if deps:
            assert "sibling dependency" in run(tool, "migrate", manifest,
                                                root.parent / "empty", expected_code=2)
        run(tool, "migrate", manifest, destination)
    output = run(tool, "check", destination)
    assert output.splitlines() == [f"[RESOURCE] Passed {n}" for n in ("rootlib", "zlib", "alpha")]
    lib = destination / "rootlib" / "resource.json"
    lib.write_text(json.dumps({**json.loads(lib.read_text()), "dependencies": ["zlib"]}))
    src = root / "blocked"
    src.mkdir()
    (src / "main.lua").write_text("missing()")
    manifest = src / "fxmanifest.lua"
    manifest.write_text("server_script 'main.lua'\ndependency 'zlib'")
    assert "Circular" in run(tool, "migrate", manifest, destination, expected_code=1)
    assert not (destination / "blocked").exists()


def verify_exports(tool, root):
    verify_export_side(tool, root, "exports", "check-client", "check")
    verify_export_side(tool, root, "server_exports", "check", "check-client")


def verify_export_side(tool, root, directive, mode, opposite):
    destination = root.parent / (directive + "_output")
    src = root / ("lib_" + directive)
    src.mkdir()
    manifest = src / "fxmanifest.lua"
    manifest.write_text("server_script 'entry.lua'\nclient_script 'entry.lua'\n"
                        + directive + " {'double'}", encoding="utf-8")
    (src / "entry.lua").write_text("function double(x) return x * 2 end", encoding="utf-8")
    run(tool, "migrate", manifest, destination)
    user = destination / "consumer"
    user.mkdir()
    (user / "resource.json").write_text(json.dumps({
        "name": "consumer", "dependencies": [src.name], "script": "main.lua", "clientScript": "main.lua",
    }))
    script = user / "main.lua"
    script.write_text(f"""
        local result
        if not exports.call('{src.name}', 'double', 21) then failed() end
        function on_export_result(source, name, value)
            if source == '{src.name}' and name == 'double' then result = value end
        end
        function on_tick()
            if timers.now() > 0.2 and result ~= 42 then failed() end
        end
    """)
    assert "Passed consumer" in run(tool, mode, destination)
    script.write_text(f"if exports.call('{src.name}', 'double', 21) then failed() end")
    assert "Passed consumer" in run(tool, opposite, destination)
    (src / "entry.lua").write_text("double = 2")
    bad = root.parent / (directive + "_invalid")
    run(tool, "migrate", manifest, bad)
    assert "declared export" in run(tool, mode, bad, expected_code=1)


def verify_assets(tool, root):
    src = root / "assets"
    (src / "ui").mkdir(parents=True)
    (src / "ui" / "data.txt").write_bytes(b"VIMP\x00ok")
    (src / "hidden.txt").write_bytes(b"secret")
    (src / "main.lua").write_text(
        r"if files.read('ui/data.txt') ~= 'VIMP\0ok' or files.read('hidden.txt') or "
        "files.read('../hidden.txt') then failed() end")
    path = src / "fxmanifest.lua"
    entries = "server_script 'main.lua'\nclient_script 'main.lua'\n"
    path.write_text(entries + "files {'ui/data.txt'}")
    dest = root.parent / "asset_output"
    run(tool, "migrate", path, dest)
    for side in ("check", "check-client"):
        assert "Passed assets" in run(tool, side, dest)
    assert not (dest / "assets" / "hidden.txt").exists()
    (src / "large.txt").write_bytes(b"x" * 262145)
    (src / "copy.txt").hardlink_to(src / "hidden.txt")
    for bad in ("../hidden.txt", "missing.txt", "large.txt", "copy.txt", "resource.json",
                "main.lua", "/absolute.txt", "nul.txt", "ui/data.txt"):
        path.write_text(entries + f"files {{'ui/data.txt', '{bad}'}}")
        assert "asset packaging" in run(tool, "audit", path, expected_code=2)
    (dest / "assets" / "ui" / "data.txt").write_bytes(b"x" * 262145)
    assert "size limit" in run(tool, "check-client", dest, expected_code=1)


def verify_ui_page(tool, root):
    src = root / "web"
    src.mkdir()
    (src / "main.lua").write_text("missing()")
    (src / "index.html").write_text("<h1>VIMP</h1>")
    path = src / "fxmanifest.lua"
    base = "client_script 'main.lua'\nfiles {'index.html'}\n"
    for page in ("https://example.invalid", "../index.html", "other.html", "main.lua"):
        path.write_text(base + f"ui_page '{page}'")
        assert "interface loading" in run(tool, "audit", path, expected_code=2)
    path.write_text(base + "ui_page 'index.html'")
    dest = root.parent / "ui_bundle"
    run(tool, "migrate", path, dest)
    packet = json.loads(run(tool, "inspect-ui", dest / "web"))
    assert packet["page"] == "index.html"
    assert bytes.fromhex(packet["files"]["index.html"]) == b"<h1>VIMP</h1>"
    assert list(packet["files"]) == ["index.html"]


def verify_migrated_settings(tool, root):
    src = root / "options"
    src.mkdir()
    manifest = src / "fxmanifest.lua"
    manifest.write_text("shared_script 'config.lua'\nclient_script 'ui.lua'\nserver_script 'run.lua'")
    (src / "config.lua").write_text("""
        Config = { cost = 12.5, title = "Pier", active = false }
        Config.limit = GetConvarInt("limit", 4)
        Config.show = GetConvarBool("show", false)
        Config.label = GetConvar("label", "local")
    """)
    for entry in ("ui", "run"):
        (src / (entry + ".lua")).write_text("""
            if Config.cost ~= 12.5 or Config.title ~= "Pier" or Config.active ~= false
                or Config.limit ~= 4 or Config.show ~= false or Config.label ~= "local"
                then failed() end
        """)
    dest = root.parent / "configured"
    run(tool, "migrate", manifest, dest)
    for side in ("check", "check-client"):
        assert "Passed options" in run(tool, side, dest)


def verify_callbacks(tool, root):
    dest = root.parent / "callback_output"
    for name, dependencies, code in (
        ("provider", "", """
            RegisterCallback("price", function(caller, qty)
                if caller == "requester" and qty > 0 then return 3 * qty end
            end)
        """),
        ("requester", "dependency 'provider'\n", """
            local count = 0
            TriggerCallback("provider", "price", function(value, status)
                if value == 21 and status == "ok" then count = count + 1 end
            end, 7)
            TriggerCallback("provider", "price", function(value, status)
                if value == nil and status == "no_result" then count = count + 1 end
            end, 0)
            TriggerCallback("provider", "missing", function(value, status)
                if value == nil and status == "rejected" then count = count + 1 end
            end, 1)
            function on_tick()
                if timers.now() > 0.2 and count ~= 3 then failed() end
            end
        """),
    ):
        src = root / name
        src.mkdir()
        manifest = src / "fxmanifest.lua"
        manifest.write_text(dependencies + "server_script 'main.lua'\nclient_script 'main.lua'")
        (src / "main.lua").write_text(code)
        run(tool, "migrate", manifest, dest)
    for mode in ("check", "check-client"):
        assert "Passed requester" in run(tool, mode, dest)


def verify_analysis(tool, root):
    src = root / "analysis"
    src.mkdir()
    manifest = src / "fxmanifest.lua"
    manifest.write_text("server_script 'entry.lua'")
    script = src / "entry.lua"
    script.write_text("""-- Wait(0)
local note = "CreateThread(function() end)"
--[=[ math.abs(0) ]=]
local ignored = [[math.ceil(2)]]
Citizen.CreateThread(function()
    Citizen.Wait(10)
    SetTimeout(1, function() print(math.floor(4.3)) end)
end)
local function Wait(x) return x end
Wait(5)
""")
    report = run(tool, "audit", manifest)
    for item in ("5 Citizen.CreateThread", "6 Citizen.Wait", "7 SetTimeout", "7 math.floor"):
        assert f"[SUPPORTED] entry.lua:{item} " in report, report
    assert report.count("[SUPPORTED]") == 4, report


    script.write_text("RegisterCommand('demo', fn, true)\nTriggerEvent('test',1,2)\nGetConvar('a','b')")
    output = run(tool, "audit", manifest)
    for label, detail in (("RegisterCommand", "restricted registration rejected"),
                          ("TriggerEvent", "one scalar payload"),
                          ("GetConvar", "current resource only")):
        assert any("[PARTIAL]" in line and label in line and detail in line
                   for line in output.splitlines()), output


    script.write_text("GetEntityCoords(PlayerPedId())\nCitizen.InvokeNative(0)\n-- CreateVehicle()")
    output = run(tool, "audit", manifest)
    assert output.count("[ADAPTER]") == 3 and "CreateVehicle" not in output, output
    assert "entry.lua:2 Citizen.InvokeNative" in output


    manifest.write_text("server_script 'entry.lua'\ndependencies {'absent','options'}")
    output = run(tool, "audit", manifest, expected_code=2)
    for dep in ("absent", "options"):
        assert f"[MISSING] analysis:2 requires {dep}" in output, output


    assert "[CHANGE] analysis/entry.lua:1 isolate GetEntityCoords" in output
    assert "[CHANGE] analysis:2 absent - sibling dependency" in output


    manifest.write_text("server_script 'entry.lua'\npermission 'all'\nfile '../invalid.txt'")
    script.write_text("io.open('private')\n-- os.execute('not called')\nload('text')")
    report = run(tool, "audit", manifest, expected_code=2)
    for item in ("[SECURITY] entry.lua:1 io.open", "[SECURITY] entry.lua:3 load",
                 "[SECURITY] analysis:2 permission", "[SECURITY] analysis:3 asset"):
        assert item in report, report
    assert "os.execute" not in report
    manifest.write_text("server_script 'entry.lua'")
    target = root.parent / "unsafe"
    run(tool, "migrate", manifest, target, expected_code=2)
    assert not target.exists()


    script.write_text("Citizen.Await(promise.new())\nrequire('foo')\nRegisterCommand('a', fn, false)")
    report = run(tool, "audit", manifest, expected_code=2)
    assert report.count("[INCOMPATIBLE]") == 3 and report.count("[PARTIAL]") == 1, report
    assert "[CHANGE] analysis/entry.lua:2 replace require" in report
    run(tool, "migrate", manifest, target, expected_code=2)
    assert not target.exists()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", type=pathlib.Path, required=True)
    parser.add_argument("--schema", type=pathlib.Path, required=True)
    parser.add_argument("--version", required=True)
    args = parser.parse_args()
    schema = json.loads(args.schema.read_text(encoding="utf-8"))
    assert schema["required"] == ["name"]
    assert {tuple(option["required"]) for option in schema["anyOf"]} == {("script",), ("clientScript",)}
    assert run(args.tool, "--version").strip() == f"VIMP {args.version} Alpha"
    usage = run(args.tool, "--help", expected_code=0)
    for operation in ("init", "check", "check-client", "profile", "profile-client", "install",
                      "update", "sign", "uninstall", "audit", "migrate", "nui-host", "inspect-ui",
                      "natives", "native-json", "--version"):
        assert "vimp-resource " + operation in usage
    assert "--help" in run(args.tool, "unknown", expected_code=1)
    with tempfile.TemporaryDirectory(prefix="vimp-templates-") as directory:
        root = pathlib.Path(directory)
        run(args.tool, "init", root, "bad", "unknown", expected_code=1)
        assert not (root / "bad").exists()
        for kind in ("world", "client", "paired"):
            group = root / kind
            run(args.tool, "init", group, "sample", kind, expected_code=0)
            for mode, script in (("check", "main.lua"), ("check-client", "client.lua")):
                path = group / "sample" / script
                if path.exists():
                    assert "Passed sample" in run(args.tool, mode, group, expected_code=0)
                    content = path.read_text(encoding="utf-8")
                    assert content.count("-- ROCLIC") == 3
                    path.write_text("local x = 1\nlocal = 3", encoding="utf-8")
                    message = run(args.tool, mode, group, expected_code=1)
                    assert "sample/" in message and ":2:" in message and "expected" in message, message
                    path.write_text(content, encoding="utf-8")
            (group / "sample/resource.json").write_text('{"name":"sample"}', encoding="utf-8")
            message = run(args.tool, "check", group, expected_code=1)
            assert "sample/resource.json" in message and "script" in message, message
    with tempfile.TemporaryDirectory(prefix="vimp-debug-") as root:
        run(args.tool, "init", root, "pilot", "paired")
        for command, file in (("debug", "main.lua"), ("debug-client", "client.lua")):
            path = pathlib.Path(root) / "pilot" / file
            path.write_text("function on_start()\n local n = 41\n n = n + 1\n n = n + 2\nend\n")
            proc = subprocess.run([args.tool, command, root, "pilot", "3"], text=True, timeout=5,
                                  input="locals\nstep\nlocals\ncontinue\n", capture_output=True)
            assert proc.returncode == 0, proc.stderr
            assert 'Paused at 3' in proc.stdout and '{"n":41}' in proc.stdout, proc.stdout
            assert 'Paused at 4' in proc.stdout and '{"n":42}' in proc.stdout, proc.stdout
            assert 'Passed pilot' in proc.stdout
            assert "not reached" in run(args.tool, command, root, "pilot", "51", expected_code=1)
            path.write_text("function on_start()\n while true do end\nend\n")
            assert "execution budget" in run(args.tool, command, root, "pilot", "51", expected_code=1)
            path.write_text("function on_start() end\n")
    with tempfile.TemporaryDirectory(prefix="vimp-sdk-") as directory:
        root = pathlib.Path(directory) / "resources"
        run(args.tool, "init", root, "Orbit", success=False)
        assert not root.exists()
        run(args.tool, "init", root, "orbit")
        script = root / "orbit" / "main.lua"
        source = script.read_text(encoding="utf-8")
        assert source.count("-- ROCLIC") == 3
        assert "[RESOURCE] Passed orbit" in run(args.tool, "check", root)
        assert "[RESOURCE] Passed orbit" in run(args.tool, "check", root, "--world-capacity", "1024")
        assert "1 to 1024" in run(args.tool, "check", root, "--world-capacity", "1025", success=False)
        assert "already exists" in run(args.tool, "init", root, "orbit", success=False)
        assert script.read_text(encoding="utf-8") == source
        manifest = script.parent / "resource.json"
        definition = json.loads(manifest.read_text(encoding="utf-8"))
        definition["clientScript"] = "client.lua"
        manifest.write_text(json.dumps(definition), encoding="utf-8")
        client = script.parent / "client.lua"
        client.write_text(
            "function on_start() if world ~= nil then error('server API') end end\n",
            encoding="utf-8",
        )
        assert "[RESOURCE] Passed orbit" in run(args.tool, "check-client", root)
        verify_runtime_profiles(args.tool, root)
        client.write_text("function on_tick() while true do end end\n", encoding="utf-8")
        assert "execution budget" in run(args.tool, "check-client", root, success=False)
        assert "[RESOURCE] Passed orbit" in run(args.tool, "check", root)
        script.write_text("function on_tick() error('stopped') end\n", encoding="utf-8")
        assert "[RESOURCE] orbit" in run(args.tool, "check", root, success=False)
        script.write_text(source, encoding="utf-8")
        verify_cpu(args.tool)
        verify_configured_budgets(args.tool)
        verify_watchdog_profile(args.tool, root)
        verify_manifest_audit(args.tool, root)
        verify_migration(args.tool, root)
        verify_manifest_diagnostics(args.tool, root)
        verify_native_manifest(args.tool, root)
        verify_server_entries(args.tool, root)
        verify_client_entries(args.tool, root)
        verify_shared_entries(args.tool, root)
        verify_dependency_order(args.tool, root)
        verify_exports(args.tool, root)
        verify_assets(args.tool, root)
        verify_ui_page(args.tool, root)
        verify_migrated_settings(args.tool, root)
        verify_callbacks(args.tool, root)
        verify_analysis(args.tool, root)
        for request, expected in (([1,1,0], {"value":"VIMP"}), ([2,1,1,3,4], {"value":5}),
                                  ([3,1,0,1], {"error":"wrong_context"}),
                                  ([2,1,0,True,4], {"error":"invalid_arguments"})):
            response = run(args.tool, "native-json", json.dumps(request), success="value" in expected)
            assert json.loads(response) == expected
        for raw in ("[]", "[1,1,0,[]]", "[4294967297,1,0]", " " * 2050):
            run(args.tool, "native-json", raw, success=False)
        docs = run(args.tool, "natives")
        assert docs == run(args.tool, "natives")
        entries = json.loads(docs)
        assert [item["id"] for item in entries] == sorted({item["id"] for item in entries})
        assert [(e["id"], e["name"], e["origin"], e["context"], e["permission"])
                for e in entries] == [
            (1, "runtime_name", "core", "both", "public"),
            (2, "length_2d", "core", "both", "public"),
            (3, "owned_exists", "adapter", "server", "world"),
        ]
        assert all(set(e) == {"id", "name", "origin", "context", "permission", "arguments",
                              "returns", "major", "minor", "change"} for e in entries)
        assert entries[0]["name"] == "runtime_name" and entries[0]["returns"] == "text"
        assert (entries[1]["major"], entries[1]["minor"], entries[1]["change"]) == (1, 1, "finite_result")
        assert entries[1]["name"] == "length_2d"
        assert entries[1]["arguments"] == ["number", "number"]
        verify_packages(run, args.tool, root)
        verify_cases(run, args.tool, root)
    print("SDK scaffold, runtime checks, Lua profiling and static manifest audit passed")


if __name__ == "__main__":
    main()
# ROCLIC
