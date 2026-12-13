-- ROCLIC
local beacon
local phase = 0
local visitors = 0

function on_start()
    beacon = world.spawn_object(0, 0, 2)
end

-- ROCLIC
function on_players_changed(count)
    visitors = count
    if count == 0 then
        phase = 0
        if beacon then
            world.set_position(beacon, 0, 0, 2)
        end
        console.info("Harbor idle")
    else
        console.info("Harbor occupied: " .. count)
    end
end

function on_tick(dt)
    if beacon and visitors > 0 then
        phase = (phase + dt) % (2 * math.pi)
        world.set_position(beacon, 0, 0, 2 + math.sin(phase))
    end
end
-- ROCLIC
