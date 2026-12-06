-- ROCLIC
local marker
local time = 0

function on_start()
    marker = world.spawn_object(3, 0, 2)
end

-- ROCLIC
function on_tick(dt)
    if marker then
        time = time + dt
        world.set_position(marker, 3 * math.cos(time), 3 * math.sin(time), 2)
    end
end
-- ROCLIC
