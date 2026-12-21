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
    local status, medic = "waiting", 0
    if state ~= "" then status, medic = records.unpack(state) end
    local actor = math.tointeger(args[4])
    if #args ~= 4 then return false end
    if action == "get" then return records.pack(status, medic) end
    if action == "admit" and (status == "waiting" or status == "released") then
        return records.pack("admitted", actor)
    end
    if actor ~= medic then return false end
    if action == "treat" and status == "admitted" then return records.pack("treated", actor) end
    if action == "discharge" and status == "treated" then return records.pack("released", actor) end
    return false
end
-- ROCLIC
