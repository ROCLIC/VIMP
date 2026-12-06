-- ROCLIC
local marker
local angle = 0

function on_start()
    marker = world.spawn_object(0, 0, 1)
end

-- ROCLIC
function on_tick(dt)
    if marker then
        angle = (angle + dt) % (2 * math.pi)
        world.set_position(marker, 5 * math.cos(angle), 5 * math.sin(angle), 1)
    end
end
-- ROCLIC
