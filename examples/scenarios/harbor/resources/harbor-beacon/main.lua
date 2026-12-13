-- ROCLIC
local beacon
local phase = 0
local occupied = false
local moving = false
local pendingStart
local height = math.max(-20, math.min(20, settings.number("height") or 2))
local amplitude = math.max(0, math.min(5, settings.number("amplitude") or 1))
local speed = math.max(0.1, math.min(5, settings.number("speed") or 1))
local startDelay = math.max(0.01, math.min(60, settings.number("start-delay") or 0.25))
local announce = settings.flag("announce") ~= false

function on_start()
    beacon = world.spawn_object(0, 0, height)
    if net then net.listen(beacon_status_topic()) end
    commands.listen("inspect")
end

function on_command(name, argument)
    if name == "inspect" then
        exports.call("harbor-layout", "marker-height", true)
    end
end

function on_export_result(provider, name, value)
    if provider == "harbor-layout" and name == "marker-height" and value ~= nil then
        console.info("Dock marker height: " .. value)
    end
end

function on_network_event(session, topic, requested)
    if topic == beacon_status_topic() and requested == true then
        net.send(session, topic, moving)
    end
end

function on_player_joined(id, name)
    if announce then console.info("Guest arrived: " .. name .. " (session " .. id .. ")") end
end

function on_player_left(id, name)
    if announce then console.info("Guest departed: " .. name .. " (session " .. id .. ")") end
end

-- ROCLIC
function on_players_changed(count)
    local previouslyOccupied = occupied
    occupied = count > 0
    if not occupied then
        if pendingStart then
            timers.cancel(pendingStart)
            pendingStart = nil
        end
        moving = false
        phase = 0
        events.emit("harbor-layout", "signal-active", false)
        if beacon then
            world.set_position(beacon, 0, 0, height)
        end
        if announce then console.info("Harbor idle") end
    elseif not previouslyOccupied then
        pendingStart = timers.after(startDelay, function()
            pendingStart = nil
            moving = true
            events.emit("harbor-layout", "signal-active", true)
        end)
    end
    if occupied and announce then console.info("Harbor occupied: " .. count) end
end

function on_tick(dt)
    if beacon and moving then
        phase = (phase + dt * speed) % (2 * math.pi)
        world.set_position(beacon, 0, 0, height + amplitude * math.sin(phase))
    end
end
-- ROCLIC
