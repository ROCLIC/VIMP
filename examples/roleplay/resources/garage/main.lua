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
    local owner, plate, parked, fuel = records.unpack(state)
    if action == "register" and state == "" and #args == 5 and #args[5] <= 12 then
        return records.pack(actor, args[5], 1, 100)
    end
    if owner ~= actor or not plate or (parked ~= 0 and parked ~= 1) or not fuel then return false end
    if action == "get" and #args == 4 then return state end
    if action == "retrieve" and parked == 1 and #args == 4 then
        return records.pack(owner, plate, 0, fuel)
    end
    if action == "park" and parked == 0 and #args == 4 then
        return records.pack(owner, plate, 1, fuel)
    end
    return false
end
-- ROCLIC
