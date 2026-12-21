-- ROCLIC
-- Trusted host commands only. One serialized read/modify/write at a time.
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
} -- routes
local requiredRole = {police="police", medical="medic"}
local current

local function finish(status, state)
    if state then
        local fields = {records.unpack(state)}
        if #fields == 0 then status = "invalid" end
        for i = 1, #fields do status = status .. " " .. (fields[i] == "" and "-" or fields[i]) end
    end
    console.info("rp " .. status)
    current = nil
end

local function apply(provider, status, result)
    if not current or current.module ~= provider or current.step ~= "apply" then return end
    if status ~= "ok" or not result or not records.unpack(result) then
        return finish("denied")
    end
    if current.action == "get" then return finish("read", result) end
    current.state = result
    current.step = "save"
    current.id = storage.put(current.key, result)
    if not current.id then finish("unavailable") end
end

function on_start()
    commands.listen("run")
    console.info("roleplay ready")
end

-- ROCLIC
function on_command(name, text)
    if current then return console.info("rp busy") end
    local args = commands.arguments(text)
    local group = routes[args[1]]
    local id = math.tointeger(args[2])
    if not storage or not group or not id or id < 1 or id > 2147483647
        or not args[3] or #args > 6 then return finish("invalid") end
    local key = group .. "_" .. id
    current = {module=args[1], key=key, action=args[3], text=text, step="load"}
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

function on_storage_result(id, status, value, fault)
    if not current or current.id ~= id then return end
    if current.step == "duty" then
        if status ~= "ok" then return finish("denied") end
        local role, duty = records.unpack(value)
        if role ~= requiredRole[current.module] or duty ~= 1 then return finish("denied") end
        current.step = "load"
        current.id = storage.get(current.key)
        if not current.id then finish("unavailable") end
        return
    end
    if current.step == "save" then
        if status == "stored" then return finish("stored", current.state) end
        return finish(fault or status)
    end
    if status ~= "missing" and status ~= "ok" then return finish(fault or status) end
    if status == "ok" and not records.unpack(value) then return finish("invalid") end
    current.step = "apply"
    local input = records.pack(current.text, value or "")
    if not input or not callbacks.call(current.module, "apply", input, apply) then
        finish("unavailable")
    end
end
-- ROCLIC
