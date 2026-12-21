-- ROCLIC
function on_start()
    exports.provide("record")
end

-- ROCLIC
function on_export(sender, method, input)
    if sender ~= "rp" or method ~= "record" then return false end
    local module, target, action, result = records.unpack(input)
    if not result then return false end
    console.info("module=" .. module .. " target=" .. target .. " action=" .. action .. " result=" .. result)
    return true
end
-- ROCLIC
