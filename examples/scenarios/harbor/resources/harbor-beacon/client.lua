-- ROCLIC
function on_start()
    net.listen(beacon_status_topic())
    timers.after(0.7, function()
        net.send("0", beacon_status_topic(), true)
    end)
end

-- ROCLIC
function on_network_event(sender, topic, moving)
    if sender == "0" and topic == beacon_status_topic() then
        console.info(moving and "Beacon status: moving" or "Beacon status: waiting")
    end
end
-- ROCLIC
