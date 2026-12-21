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
    if owner ~= actor or not plate or (parked ~= 0 and parked ~= 1) or not fuel then return false end
    if action == "get" and #args == 4 then return state end
    local value = math.tointeger(args[5])
    if #args ~= 5 or not value then return false end
    if action == "transfer" and parked == 1 and value > 0 and value <= 2147483647
        and value ~= actor then return records.pack(value, plate, parked, fuel) end
    if action == "fuel" and value >= 0 and value <= 100 then
        return records.pack(owner, plate, parked, value)
    end
    return false
end
-- ROCLIC
