-- ROCLIC
function on_start()
    exports.provide("apply")
end

local roles = {none=true, police=true, medic=true, courier=true}
-- ROCLIC
function on_export(sender, method, input)
    if sender ~= "rp" or method ~= "apply" then return false end
    local text, state = records.unpack(input)
    local args = commands.arguments(text)
    local action = args[3]
    local role, duty, completed = "none", 0, 0
    if state ~= "" then role, duty, completed = records.unpack(state) end
    if not roles[role] or (duty ~= 0 and duty ~= 1) or math.type(completed) ~= "integer"
        or completed < 0 or completed > 1000000 then return false end
    if action == "assign" and #args == 4 and roles[args[4]] and duty == 0 then
        role, completed = args[4], 0
    elseif #args ~= 3 then return false
    elseif action == "start" and role ~= "none" and duty == 0 then duty = 1
    elseif action == "finish" and duty == 1 then duty = 0
    elseif action == "work" and duty == 1 and completed < 1000000 then completed = completed + 1
    elseif action ~= "get" then return false end
    if role then return records.pack(role, duty, completed) end
    return false
end
-- ROCLIC
