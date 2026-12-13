-- ROCLIC
function on_start()
    net.listen(beacon_status_topic())
    commands.listen("inspect")
    timers.after(0.7, function()
        net.send("0", beacon_status_topic(), true)
    end)
end

-- ROCLIC
function on_command(name, argument)
    if name == "inspect" and net.send("0", beacon_status_topic(), true) then
        console.info("Beacon inspection requested")
    end
end

function on_network_event(sender, topic, moving)
    if sender == "0" and topic == beacon_status_topic() then
        console.info(moving and "Beacon status: moving" or "Beacon status: waiting")
    end
end
-- ROCLIC
