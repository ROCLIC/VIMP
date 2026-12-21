-- ROCLIC
function on_start()
    exports.provide("apply")
end

-- ROCLIC
function on_export(sender, method, input)
    if sender ~= "rp" or method ~= "apply" then return false end
    local text, state = records.unpack(input)
    local args = commands.arguments(text)
    if args[3] == "get" and #args == 3 and state ~= "" then return state end
    if args[3] == "register" and state == "" and #args == 4 and #args[4] <= 24 then
        return records.pack(args[4])
    end
    return false
end
-- ROCLIC
