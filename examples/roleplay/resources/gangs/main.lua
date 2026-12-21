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
    if action == "create" and state == "" and #args == 5 and #args[5] <= 16 then
        return records.pack(args[5], actor, 0, 0, 0)
    end
    local name, owner, a, b, c = records.unpack(state)
    if not c then return false end
    local roster = {a, b, c}
    if action == "get" and #args == 4 then
        if actor == owner or actor == a or actor == b or actor == c then return state end
        return false
    end
    if action == "leave" and #args == 4 and actor ~= owner then
        for i = 1, 3 do
            if roster[i] == actor then
                roster[i] = 0
                return records.pack(name, owner, roster[1], roster[2], roster[3])
            end
        end
        return false
    end
    if actor ~= owner or #args ~= 5 then return false end
    local target = math.tointeger(args[5])
    if not target or target < 1 or target > 2147483647 or target == owner then return false end
    local empty, member
    for i = 1, 3 do
        if roster[i] == 0 and not empty then empty = i end
        if roster[i] == target then member = i end
    end
    if action == "invite" and empty and not member then roster[empty] = target
    elseif action == "remove" and member then roster[member] = 0
    elseif action == "transfer" and member then owner, roster[member] = target, owner
    else return false end
    if owner then return records.pack(name, owner, roster[1], roster[2], roster[3]) end
    return false
end
-- ROCLIC
