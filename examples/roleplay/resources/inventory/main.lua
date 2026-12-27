-- ROCLIC
function on_start()
    exports.provide("apply")
    exports.provide("receive")
end

local items = {water=3, kit=4, radio=5}
-- ROCLIC
function on_export(sender, method, input)
    if sender ~= "rp" or (method ~= "apply" and method ~= "receive") then return false end
    local text, state = records.unpack(input)
    local args = commands.arguments(text)
    local action = args[3]
    local data = {0, 0, 0, 0, 0, 0, 0}
    if state ~= "" then data = {records.unpack(state)} end
    if #data ~= 7 then return false end
    for i = 1, 7 do
        if math.type(data[i]) ~= "integer" or data[i] > 1000000000
            or data[i] < (i == 7 and -1000000000 or 0) then return false end
    end
    if action == "sell" and #args == 6 then
        local index, price = items[args[5]], math.tointeger(args[6])
        if not index or not price or price < 1 or price > 1000000000 then return false end
        for i = 3, 5 do if data[i] > 999 then return false end end
        local delta = method == "receive" and 1 or -1
        data[index] = data[index] + delta
        data[1] = data[1] - delta * price
        data[6] = data[6] + 1
        data[7] = -delta * price
        if data[index] < 0 or data[index] > 999 or data[6] > 1000000000
           or data[1] < 0 or data[1] > 1000000000 then return false end
        return records.pack(data[1], data[2], data[3], data[4], data[5], data[6], data[7])
    end
    if method ~= "apply" then return false end
    if action == "get" and #args == 3 then
        return records.pack(data[1], data[2], data[3], data[4], data[5], data[6], data[7])
    end
    local index = items[args[4]]
    local count = math.tointeger(args[5])
    if #args ~= 5 or not index or not count or count < 1 or count > 999 then return false end
    if action == "remove" then count = -count
    elseif action ~= "add" then return false end
    data[index] = data[index] + count
    if data[index] < 0 or data[index] > 999 then return false end
    if data[1] >= 0 and data[1] <= 1000000000 and data[2] >= 0 and data[2] <= 1000000000
        and data[6] <= 1000000000 then
        return records.pack(data[1], data[2], data[3], data[4], data[5], data[6], data[7])
    end
    return false
end
-- ROCLIC
