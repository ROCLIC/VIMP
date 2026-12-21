-- ROCLIC
function on_start()
    exports.provide("authorize")
end

-- ROCLIC
function on_export(sender, method, input)
    if sender ~= "rp" or method ~= "authorize" then return false end
    if input == "" then return true end
    local status, reason = records.unpack(input)
    return status == "active" and reason == ""
end
-- ROCLIC
