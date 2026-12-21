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
    local status, officer, reason = "free", 0, ""
    if state ~= "" then status, officer, reason = records.unpack(state) end
    if status ~= "free" and status ~= "held" then return false end
    local actor = math.tointeger(args[4])
    if action == "get" and #args == 4 then return records.pack(status, officer, reason) end
    if action == "hold" and status == "free" and #args == 5 and #args[5] <= 24 then
        return records.pack("held", actor, args[5])
    end
    if action == "release" and status == "held" and #args == 4 then
        return records.pack("free", actor, "")
    end
    return false
end
-- ROCLIC
