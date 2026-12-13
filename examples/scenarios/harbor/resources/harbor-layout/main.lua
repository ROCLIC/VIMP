-- ROCLIC
local berthMarker

function on_start()
    berthMarker = world.spawn_object(-6, 0, 0)
    world.spawn_object(0, 4, 0)
    world.spawn_object(6, 0, 0)
end

-- ROCLIC
function on_resource_event(sender, topic, active)
    if berthMarker and sender == "harbor-beacon" and topic == "signal-active" then
        world.set_position(berthMarker, -6, 0, active and 1 or 0)
    end
end
-- ROCLIC
