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
    local operator = math.tointeger(settings.number("operator"))
    local target = math.tointeger(args[2])
    if not operator or operator < 1 or operator == target or math.tointeger(args[4]) ~= operator then
        return false
    end
    local status, reason = "active", ""
    if state ~= "" then status, reason = records.unpack(state) end
    if action == "get" and #args == 4 then return records.pack(status, reason) end
    if action == "suspend" and #args == 5 and #args[5] <= 24 and status == "active" then
        return records.pack("suspended", args[5])
    end
    if action == "restore" and #args == 4 and status == "suspended" then
        return records.pack("active", "")
    end
    return false
end
-- ROCLIC
