-- ROCLIC
local beacon
local phase = 0

function on_start()
    beacon = world.spawn_object(0, 0, 2)
end

-- ROCLIC
function on_tick(dt)
    if beacon then
        phase = (phase + dt) % (2 * math.pi)
        world.set_position(beacon, 0, 0, 2 + math.sin(phase))
    end
end
-- ROCLIC
