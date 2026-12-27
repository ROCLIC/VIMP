-- ROCLIC
function on_start()
    commands.listen("character")
    commands.listen("trade")
    net.listen("result")
    if nui then
        nui.listen("character")
        nui.listen("trade")
        nui.listen("sync")
    end
end

function on_command(name, text)
    if (name == "character" or name == "trade") and not net.send("0", name, text) then
        console.info("rp unavailable")
    end
end

-- ROCLIC
local attached = false
function on_nui_message(owner, topic, value)
    if owner ~= "rp" then return false end
    attached = true
    if topic == "sync" then return true end
    return (topic == "character" or topic == "trade") and commands.printable(value)
        and net.send("0", topic, value)
end

function on_network_event(sender, topic, text)
    if sender == "0" and topic == "result" and commands.printable(text) then
        if attached then nui.send("result", text) end
        console.info("rp " .. text)
    end
end
-- ROCLIC
