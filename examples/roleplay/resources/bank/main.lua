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
    local data = {0, 0, 0, 0, 0, 0, 0}
    if state ~= "" then data = {records.unpack(state)} end
    if #data ~= 7 then return false end
    for i = 1, 7 do
        if math.type(data[i]) ~= "integer" or data[i] > 1000000000
            or data[i] < (i == 7 and -1000000000 or 0) then return false end
    end
    if action == "get" and #args == 3 then
        return records.pack(data[1], data[2], data[3], data[4], data[5], data[6], data[7])
    end
    local amount = math.tointeger(args[4])
    if #args ~= 4 or not amount or amount < 1 or amount > 1000000000 then return false end
    if action == "deposit" then amount = -amount
    elseif action ~= "withdraw" then return false end
    data[2] = data[2] - amount
    data[1] = data[1] + amount
    data[6] = data[6] + 1
    data[7] = amount
    if data[1] >= 0 and data[1] <= 1000000000 and data[2] >= 0 and data[2] <= 1000000000
        and data[6] <= 1000000000 then
        return records.pack(data[1], data[2], data[3], data[4], data[5], data[6], data[7])
    end
    return false
end
-- ROCLIC
