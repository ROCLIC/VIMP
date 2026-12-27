-- ROCLIC
function on_start()
    commands.listen("character")
    commands.listen("trade")
    net.listen("result")
end

function on_command(name, text)
    if (name == "character" or name == "trade") and not net.send("0", name, text) then
        console.info("rp unavailable")
    end
end

-- ROCLIC
function on_network_event(sender, topic, text)
    if sender == "0" and topic == "result" and commands.printable(text) then
        console.info("rp " .. text)
    end
end
-- ROCLIC
