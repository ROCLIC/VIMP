# ROCLIC
"""Original VIMP fixtures for bounded migration contracts, independent of any game."""
import json


def migrate(run, tool, sources, destination, name, code, dependencies=()):
    src = sources / name
    src.mkdir()
    manifest = src / "fxmanifest.lua"
    entries = "server_script 'entry.lua'\n"
    if dependencies:
        entries += "dependencies {" + ",".join(repr(dep) for dep in dependencies) + "}\n"
    manifest.write_text(entries, encoding="utf-8")
    (src / "entry.lua").write_text(code, encoding="utf-8")
    run(tool, "migrate", manifest, destination)
    result = json.loads((destination / name / "resource.json").read_text(encoding="utf-8"))
    assert result["dependencies"] == list(dependencies)


# ROCLIC
def verify_cases(run, tool, root):
    group = root.parent / "case1"
    migrate(run, tool, root, group, "roles", """
        local jobs = {guest = "dock"}
        RegisterCallback("role", function(caller, user)
            if caller == "roster" then return jobs[user] end
        end)
    """)
    migrate(run, tool, root, group, "roster", """
        local answer
        RegisterCommand("lookup", function(_, args)
            TriggerCallback("roles", "role", function(result, status)
                if status == "ok" then answer = result end
            end, args[1])
        end, false)
        commands.run("lookup", "guest")
        function on_tick()
            if timers.now() > 0.2 and answer ~= "dock" then unexpected_role() end
        end
    """, ["roles"])
    assert "Passed roster" in run(tool, "check", group)

    group = root.parent / "case2"
    migrate(run, tool, root, group, "registry", """
        RegisterCallback("balance", function(owner, account)
            if owner == "bankui" and account == "cash" then return 125 end
        end)
    """)
    migrate(run, tool, root, group, "bankui", """
        local receipts = 0
        TriggerCallback("registry", "balance", function(v, status)
            if v == 125 and status == "ok" then receipts = receipts + 1 end
        end, "cash")
        TriggerCallback("registry", "absent", function(v, status)
            if v == nil and status == "rejected" then receipts = receipts + 1 end
        end, "cash")
        function on_tick()
            if timers.now() > 0.2 and receipts ~= 2 then wrong_receipts() end
        end
    """, ["registry"])
    assert "Passed bankui" in run(tool, "check", group)

    group = root.parent / "case3"
    migrate(run, tool, root, group, "utilities", """
        local allowed = { pier = true, hall = true }
        RegisterCallback("contains", function(_, key) return allowed[key] or false end)
    """)
    migrate(run, tool, root, group, "consumerlib", """
        local matched = 0
        TriggerCallback("utilities", "contains", function(result, status)
            if result == true and status == "ok" then matched = matched + 1 end
        end, "pier")
        TriggerCallback("utilities", "contains", function(result, status)
            if result == false and status == "ok" then matched = matched + 1 end
        end, "other")
        function on_tick()
            if timers.now() > 0.2 and matched ~= 2 then failed() end
        end
    """, ["utilities"])
    assert "Passed consumerlib" in run(tool, "check", group)

    group = root.parent / "case4"
    migrate(run, tool, root, group, "stock", """
        local available = 3
        RegisterCallback("take", function(caller, count)
            if caller ~= "shop" or count < 1 or count > available then return false end
            available = available - count
            return available
        end)
    """)
    migrate(run, tool, root, group, "shop", """
        local replies = 0
        local function take(n, expected)
            TriggerCallback("stock", "take", function(value, status)
                if status == "ok" and value == expected then replies = replies + 1 end
            end, n)
        end
        take(2, 1)
        take(2, false)
        take(1, 0)
        function on_tick()
            if timers.now() > 0.2 and replies ~= 3 then failed() end
        end
    """, ["stock"])
    assert "Passed shop" in run(tool, "check", group)
# ROCLIC
