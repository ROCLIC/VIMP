-- ROCLIC
function on_start()
    exports.provide("apply")
end


-- ROCLIC
function on_export(sender, method, input)
    if sender ~= "rp" or method ~= "apply" then return false end
    local text, state = records.unpack(input)
    local args = commands.arguments(text)
    local action = args[3]
    local actor = math.tointeger(args[4])
    if not actor or actor < 1 or actor > 2147483647 then return false end
    if state == "" and action == "register" and #args == 4 then return records.pack(actor, 1) end
    local owner, locked = records.unpack(state)
    if owner ~= actor then return false end
    if action == "get" and #args == 4 then return state end
    if action == "lock" and #args == 4 then return records.pack(owner, 1) end
    if action == "unlock" and #args == 4 then return records.pack(owner, 0) end
    local buyer = math.tointeger(args[5])
    if action == "transfer" and #args == 5 and buyer and buyer > 0 and buyer <= 2147483647
        and buyer ~= actor then return records.pack(buyer, 1) end
    return false
end
-- ROCLIC
