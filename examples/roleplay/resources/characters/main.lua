-- ROCLIC
function on_start()
    exports.provide("apply")
    exports.provide("appearance")
end


-- ROCLIC
function on_export(sender, method, input)
    if sender ~= "rp" or (method ~= "apply" and method ~= "appearance") then return false end
    local text, state = records.unpack(input)
    local args = commands.arguments(text)
    local action = args[3]
    if method == "appearance" then
        local fields = {1, 0, 0, 0}
        if state ~= "" then fields = {records.unpack(state)} end
        if #fields ~= 4 or fields[1] ~= 1 then return false end
        for i = 2, 4 do
            if math.type(fields[i]) ~= "integer" or fields[i] < 0 or fields[i] > 255 then return false end
        end
        if action == "style" and #args == 6 then
            local index = ({face=2, hair=3, outfit=4})[args[5]]
            local value = math.tointeger(args[6])
            if not index or not value or value < 0 or value > 255 then return false end
            fields[index] = value
        elseif action ~= "profile" or #args ~= 4 then
            return false
        end
        return records.pack(fields[1], fields[2], fields[3], fields[4])
    end
    local selected, a, b, c = 0, "", "", ""
    if state ~= "" then selected, a, b, c = records.unpack(state) end
    local slots = {a, b, c}
    if math.type(selected) ~= "integer" or selected < 0 or selected > 3 then return false end
    for i = 1, 3 do
        if not slots[i] or math.type(slots[i]) or #slots[i] > 16 then return false end
    end
    if selected > 0 and slots[selected] == "" then return false end
    local slot = math.tointeger(args[4])
    if action == "get" and #args == 3 then
        return records.pack(selected, a, b, c)
    end
    if not slot or not slots[slot] then return false end
    if action == "style" or action == "profile" then
        local account = math.tointeger(args[2])
        if not account or account < 1 or account > 2147483647 or slots[slot] == "" then return false end
        return records.pack((account - 1) * 3 + slot, slots[slot])
    end
    if action == "create" and #args == 5 and slots[slot] == "" and #args[5] <= 16 then
        slots[slot] = args[5]
    elseif action == "select" and #args == 4 and slots[slot] ~= "" then
        selected = slot
    elseif action == "rename" and #args == 5 and slots[slot] ~= "" and #args[5] <= 16 then
        slots[slot] = args[5]
    else
        return false
    end
    return records.pack(selected, slots[1], slots[2], slots[3])
end
-- ROCLIC
