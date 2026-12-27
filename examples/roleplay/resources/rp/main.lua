-- ROCLIC
-- Host commands and account-scoped requests share one serialized operation.
local routes = {
    identity = "identity",
    characters = "characters",
    inventory = "wallet",
    economy = "wallet",
    bank = "wallet",
    jobs = "jobs",
    police = "police",
    medical = "medical",
    organizations = "organizations",
    gangs = "gangs",
    properties = "properties",
    garage = "fleet",
    vehicles = "fleet",
    shops = "wallet",
    admin = "access",
} -- routes
local requiredRole = {police="police", medical="medic"}
local current

local function finish(status, state)
    local outcome = status
    if state then
        local fields = {records.unpack(state)}
        if #fields == 0 then status = "invalid" end
        for i = 1, #fields do status = status .. " " .. (fields[i] == "" and "-" or fields[i]) end
    end
    local function report(_, code, ok)
        if code ~= "ok" or ok ~= true then console.info("activity unavailable") end
        if current.peer and players.account(current.peer) == current.account then
            net.send(current.peer, "result", status)
        end
        console.info("rp " .. (current.peer and outcome or status))
        current = nil
    end
    if not current then return console.info("rp " .. status) end
    local args = commands.arguments(current.text)
    local action = current.action
    if #action > 24 then action = "invalid" end
    local event = records.pack(current.module, math.tointeger(args[2]), action, outcome)
    if not event or not callbacks.call("activity", "record", event, report) then report() end
end

local function appearance(provider, status, result)
    if not current or current.step ~= "appearance" or provider ~= "characters" then return end
    if status ~= "ok" or not result or not records.unpack(result) then return finish("denied") end
    local schema, face, hair, outfit = records.unpack(result)
    current.state = records.pack(current.character, current.label, schema, face, hair, outfit)
    if current.action == "profile" then return finish("read", current.state) end
    current.step = "save"
    current.id = storage.put(current.key, result)
    if not current.id then finish("unavailable") end
end

local function receive(provider, status, result)
    if not current or current.step ~= "receive" or provider ~= "inventory" then return end
    if status ~= "ok" or not result or not records.unpack(result) then return finish("denied") end
    current.step = "commit"
    current.id = storage.put_pair(current.key, current.state, current.buyerKey, result)
    if not current.id then finish("unavailable") end
end

local function apply(provider, status, result)
    if not current or current.module ~= provider or current.step ~= "apply" then return end
    if status ~= "ok" or not result or not records.unpack(result) then
        return finish("denied")
    end
    if provider == "characters" and (current.action == "profile" or current.action == "style") then
        current.character, current.label = records.unpack(result)
        current.key = "look_" .. current.character
        current.step = "look"
        current.id = storage.get(current.key)
        if not current.id then finish("unavailable") end
        return
    end
    if current.buyerKey then
        current.state = result
        current.step = "buyer"
        current.id = storage.get(current.buyerKey)
        if not current.id then finish("unavailable") end
        return
    end
    if current.action == "get" then return finish("read", result) end
    current.state = result
    current.step = "save"
    current.id = storage.put(current.key, result)
    if not current.id then finish("unavailable") end
end

function on_start()
    commands.listen("run")
    if net then net.listen("character") end
    console.info("roleplay ready")
end

-- ROCLIC
local byActor = {police=true, medical=true, organizations=true, gangs=true,
                 garage=true, vehicles=true, properties=true}

local function authorized(provider, status, allowed)
    if status ~= "ok" or allowed ~= true then return finish("denied") end
    local args = commands.arguments(current.text)
    local id = math.tointeger(args[2])
    local key = current.key
    if current.module == "inventory" and current.action == "sell" and not current.buyerKey then
        local buyer = math.tointeger(args[4])
        if #args ~= 6 or not buyer or buyer < 1 or buyer > 2147483647 or buyer == id then
            return finish("denied")
        end
        current.buyerKey = "wallet_" .. buyer
        current.id = storage.get("access_" .. buyer)
        if not current.id then finish("unavailable") end
        return
    end
    current.step = "load"
    local required = requiredRole[current.module]
    if required then
        local actor = math.tointeger(args[4])
        if not actor or actor < 1 or actor > 2147483647 or actor == id then
            return finish("denied")
        end
        current.step = "duty"
        current.id = storage.get("jobs_" .. actor)
    else
        current.id = storage.get(key)
    end
    if not current.id then finish("unavailable") end
end

local function run(text, peer, account)
    if current then return console.info("rp busy") end
    local args = commands.arguments(text)
    local group = routes[args[1]]
    local id = math.tointeger(args[2])
    if not storage or not group or not id or id < 1 or id > 2147483647
        or not args[3] or #args > 6 then return finish("invalid") end
    local key = group .. "_" .. id
    current = {module=args[1], key=key, action=args[3], text=text, step="load",
               peer=peer, account=account}
    if current.module == "admin" then return authorized(nil, "ok", true) end
    local actor = id
    if byActor[current.module] then actor = math.tointeger(args[4]) end
    if not actor or actor < 1 or actor > 2147483647 then return finish("denied") end
    current.step = "permission"
    current.id = storage.get("access_" .. actor)
    if not current.id then finish("unavailable") end
end

function on_command(name, text)
    if name == "run" then run(text) end
end

local characterArgs = {get=1, create=3, rename=3, select=2, profile=2, style=4}
function on_network_event(peer, topic, text)
    local function reject(reason) net.send(peer, "result", reason) end
    local account = players.account(peer)
    if not account then return reject("unbound") end
    if not commands.printable(text) or #text > 48 then return reject("invalid") end
    if current then return reject("busy") end
    if not storage then return reject("unavailable") end
    local args = commands.arguments(text)
    if topic ~= "character" or characterArgs[args[1]] ~= #args then return reject("invalid") end
    run("characters " .. account .. " " .. text, peer, account)
end

function on_storage_result(id, status, value, fault)
    if not current or current.id ~= id then return end
    if current.step == "permission" then
        if status ~= "missing" and status ~= "ok" then return finish("unavailable") end
        if status == "ok" and not records.unpack(value) then return finish("denied") end
        if not callbacks.call("permissions", "authorize", value or "", authorized) then
            finish("unavailable")
        end
        return
    end
    if current.step == "duty" then
        if status ~= "ok" then return finish("denied") end
        local role, duty = records.unpack(value)
        if role ~= requiredRole[current.module] or duty ~= 1 then return finish("denied") end
        current.step = "load"
        current.id = storage.get(current.key)
        if not current.id then finish("unavailable") end
        return
    end
    if current.step == "commit" then
        if status == "committed" then return finish("stored", current.state) end
        return finish(fault or status)
    end
    if current.step == "save" then
        if status == "stored" then return finish("stored", current.state) end
        return finish(fault or status)
    end
    if status ~= "missing" and status ~= "ok" then return finish(fault or status) end
    if status == "ok" and not records.unpack(value) then return finish("invalid") end
    local input = records.pack(current.text, value or "")
    if current.step == "buyer" then
        current.step = "receive"
        if not input or not callbacks.call("inventory", "receive", input, receive) then
            finish("unavailable")
        end
        return
    end
    if current.step == "look" then
        current.step = "appearance"
        if not input or not callbacks.call("characters", "appearance", input, appearance) then
            finish("unavailable")
        end
        return
    end
    current.step = "apply"
    if not input or not callbacks.call(current.module, "apply", input, apply) then
        finish("unavailable")
    end
end
-- ROCLIC
