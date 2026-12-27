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
local offers = {}

local function live(t)
    return t and timers.now() < t.expires and players.account(t.seller) == t.owner
        and players.account(t.buyer) == t.recipient
end

function on_player_left(peer)
    offers[peer] = nil
end

local function match(t, other)
    return live(t) and t.seller == other.seller and t.buyer == other.buyer
        and t.seq == other.seq and t.item == other.item and t.price == other.price
end

local function terms(t)
    return t.seller .. " " .. t.seq .. " " .. t.item .. " " .. t.price
end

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
        if current.notify and players.account(current.notify) == current.notifyAccount then
            net.send(current.notify, "result", status)
        end
        console.info("rp " .. (current.peer and outcome or status))
        current = nil
    end
    if not current then return console.info("rp " .. status) end
    local args = commands.arguments(current.text)
    local action = current.action
    if #action > 24 then action = "invalid" end
    local event = records.pack(current.module, math.tointeger(args[2]), current.mode or action, outcome)
    if not event or not callbacks.call("activity", "record", event, report) then report() end
end

local function commit(changes, step)
    local op = current
    if op.peer and players.account(op.peer) ~= op.account then return finish("denied") end
    if op.accessKey then
        changes[#changes+1] = {key=op.accessKey, before=op.access, after=false}
    end
    if op.buyerAccessKey then
        changes[#changes+1] = {key=op.buyerAccessKey, before=op.buyerAccess, after=false}
    end
    op.step = step
    op.id = storage.commit_checked(changes)
    if not op.id then finish("unavailable") end
end

local function save(value)
    local op = current
    if op.peer or op.buyerKey or op.module == "inventory" or op.module == "economy"
        or op.module == "bank" or op.module == "shops" or op.module == "characters" then
        local changes = {{key=op.key, before=op.before, after=value}}
        if op.characterKey then
            changes[2] = {key=op.characterKey, before=op.characterState, after=false}
        end
        return commit(changes, "checked")
    end
    op.step = "save"
    op.id = storage.put(op.key, value)
    if not op.id then finish("unavailable") end
end

local function appearance(provider, status, result)
    if not current or current.step ~= "appearance" or provider ~= "characters" then return end
    if status ~= "ok" or not result or not records.unpack(result) then return finish("denied") end
    local schema, face, hair, outfit = records.unpack(result)
    current.state = records.pack(current.character, current.label, schema, face, hair, outfit)
    if current.action == "profile" then return finish("read", current.state) end
    save(result)
end

local function receive(provider, status, result)
    if not current or current.step ~= "receive" or provider ~= "inventory" then return end
    if status ~= "ok" or not result or not records.unpack(result) then return finish("denied") end
    local op, t = current, current.trade
    local changes = {
        {key=op.key, before=op.before, after=op.state},
        {key=op.buyerKey, before=op.buyerBefore, after=result}
    }
    if t then
        if not live(t) then return finish("expired") end
        if op.mode == "offer" then
            -- Proposals verify both wallets but never debit either participant.
            changes[1].after, changes[2].after = false, false
        elseif not match(offers[t.seller], t) then
            return finish("expired")
        end
        local stage = op.mode == "offer" and "pending" or "paid"
        changes[3] = {key=op.receiptKey, before=op.receipt,
                      after=records.pack(t.seq, t.recipient, t.item, t.price, stage)}
    end
    commit(changes, "commit")
end

local function apply(provider, status, result)
    if not current or current.module ~= provider or current.step ~= "apply" then return end
    if status ~= "ok" or not result or not records.unpack(result) then
        return finish("denied")
    end
    if provider == "characters" and (current.action == "profile" or current.action == "style") then
        current.character, current.label = records.unpack(result)
        current.characterKey, current.characterState = current.key, current.before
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
    save(result)
end

function on_start()
    commands.listen("run")
    if net and players.account then
        net.listen("character")
        net.listen("trade")
    end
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
        current.buyerAccessKey = "access_" .. buyer
        current.id = storage.get(current.buyerAccessKey)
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

local function run(text, peer, account, transfer)
    if current then return console.info("rp busy") end
    local args = commands.arguments(text)
    local group = routes[args[1]]
    local id = math.tointeger(args[2])
    if not storage or not group or not id or id < 1 or id > 2147483647
        or not args[3] or #args > 6 then return finish("invalid") end
    local key = group .. "_" .. id
    current = {module=args[1], key=key, action=args[3], text=text, step="load",
               peer=peer, account=account}
    if transfer then
        current.trade, current.mode = transfer.trade, transfer.mode
        current.receiptKey, current.receipt = transfer.receiptKey, transfer.receipt
    end
    if current.module == "admin" then return authorized(nil, "ok", true) end
    local actor = id
    if byActor[current.module] then actor = math.tointeger(args[4]) end
    if not actor or actor < 1 or actor > 2147483647 then return finish("denied") end
    current.step = "permission"
    current.accessKey = "access_" .. actor
    current.id = storage.get(current.accessKey)
    if not current.id then finish("unavailable") end
end

function on_command(name, text)
    if name == "run" then run(text) end
end

-- A persistent sequence consumes each seller offer once, even across restarts.
-- A pending row alone never authorizes a sale. Both session bindings must still be live.
local function requestTrade(peer, account, args, reject)
    local mode = args[1]
    local t = {seller=peer, owner=account, expires=timers.now()+30}
    if mode == "balance" and #args == 1 then
        return run("inventory " .. account .. " get", peer, account)
    end
    if mode == "status" and #args == 1 then
        t.seq = 0
    elseif mode == "cancel" and #args == 2 then
        t.seq = math.tointeger(args[2])
        if not t.seq or t.seq < 1 then return reject("invalid") end
    else
        if (mode ~= "offer" and mode ~= "accept") or #args ~= 5 then return reject("invalid") end
        local other = players.account(args[2])
        if not other or other == account then return reject("denied") end
        t.seq, t.item, t.price = math.tointeger(args[3]), args[4], math.tointeger(args[5])
        if not t.seq or t.seq < 1 or t.seq > 2147483647 or not t.price or t.price < 1
            or t.price > 1000000000 or (t.item ~= "water" and t.item ~= "kit" and t.item ~= "radio")
            then return reject("invalid") end
        t.buyer, t.recipient = args[2], other
        if mode == "accept" then
            t.seller, t.owner, t.buyer, t.recipient = args[2], other, peer, account
        end
    end
    current = {module="inventory", action=mode, mode=mode, peer=peer, account=account, trade=t,
               text="inventory " .. t.owner .. " " .. mode, receiptKey="trade_" .. t.owner, step="receipt"}
    current.id = storage.get(current.receiptKey)
    if not current.id then finish("unavailable") end
end

local function receipt(value)
    local op, t = current, current.trade
    local seq, buyer, item, price, stage = 0
    if value then
        seq, buyer, item, price, stage = records.unpack(value)
        if math.type(seq) ~= "integer" or seq < 1 or seq > 2147483647 or
            (stage ~= "paid" and stage ~= "pending" and stage ~= "cancelled") then
            return finish("invalid")
        end
    end
    op.receipt = value or false
    local active = offers[t.seller]
    if op.mode == "status" then
        if stage == "pending" and (not live(active) or active.seq ~= seq) then stage = "expired" end
        return finish("status " .. seq .. " " .. (stage or "none"))
    elseif op.mode == "cancel" then
        if t.seq ~= seq or stage ~= "pending" then return finish("denied") end
        local cancelled = records.pack(seq, buyer, item, price, "cancelled")
        if not cancelled then return finish("invalid") end
        return commit({{key=op.receiptKey, before=value, after=cancelled}}, "cancel")
    elseif op.mode == "offer" then
        if seq+1 ~= t.seq then return finish("conflict") end
        if live(active) and active.seq == seq then return finish("pending") end
    else
        if seq ~= t.seq or buyer ~= t.recipient or item ~= t.item or price ~= t.price then
            return finish("denied")
        end
        if stage == "paid" then return finish("already_paid " .. seq) end
        if stage ~= "pending" or not match(active, t) then return finish("expired") end
        t.expires = active.expires
    end
    current = nil
    run("inventory " .. t.owner .. " sell " .. t.recipient .. " " .. t.item .. " " .. t.price,
        op.peer, op.account, op)
end

local characterArgs = {get=1, create=3, rename=3, select=2, profile=2, style=4}
function on_network_event(peer, topic, text)
    local function reject(reason) net.send(peer, "result", reason) end
    local account = players.account(peer)
    if not account then return reject("unbound") end
    if not commands.printable(text) or #text > 64 then return reject("invalid") end
    -- Read-only session discovery must also work while a wallet request is pending.
    if topic == "trade" and text == "session" then
        net.send(peer, "result", "session " .. peer)
        return
    end
    if current then return reject("busy") end
    if not storage then return reject("unavailable") end
    local args = commands.arguments(text)
    if topic == "trade" then return requestTrade(peer, account, args, reject) end
    if topic ~= "character" or characterArgs[args[1]] ~= #args then return reject("invalid") end
    run("characters " .. account .. " " .. text, peer, account)
end

function on_storage_result(id, status, value, fault)
    if not current or current.id ~= id then return end
    if current.step == "receipt" then
        if status ~= "missing" and status ~= "ok" then return finish("unavailable") end
        if status == "ok" and (value == false or value == true or math.type(value)) then
            return finish("invalid")
        end
        return receipt(value)
    end
    if current.step == "permission" then
        if current.buyerAccessKey then current.buyerAccess = value or false
        else current.access = value or false end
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
    if current.step == "commit" or current.step == "checked" or current.step == "cancel" then
        if status ~= "committed" then return finish(fault or status) end
        local t = current.trade
        if not t then return finish("stored", current.state) end
        offers[t.seller] = nil
        if current.mode == "cancel" then return finish("cancelled " .. t.seq) end
        if current.mode == "offer" then
            if not live(t) then return finish("expired") end
            offers[t.seller] = t
            current.notify, current.notifyAccount = t.buyer, t.recipient
            return finish("offered " .. terms(t))
        end
        current.notify, current.notifyAccount = t.seller, t.owner
        return finish("paid " .. t.seq)
    end
    if current.step == "save" then
        if status == "stored" then return finish("stored", current.state) end
        return finish(fault or status)
    end
    if status ~= "missing" and status ~= "ok" then return finish(fault or status) end
    if status == "ok" and not records.unpack(value) then return finish("invalid") end
    if current.step == "buyer" then current.buyerBefore = value or false
    else current.before = value or false end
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
