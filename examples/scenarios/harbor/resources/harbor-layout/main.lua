-- ROCLIC
local berthMarker
local markerHeight = 0

function on_start()
    berthMarker = world.spawn_object(-6, 0, 0)
    world.spawn_object(0, 4, 0)
    world.spawn_object(6, 0, 0)
    exports.provide("marker-height")
end

-- ROCLIC
function on_resource_event(sender, topic, active)
    if berthMarker and sender == "harbor-beacon" and topic == "signal-active" then
        local height = active and 1 or 0
        if world.set_position(berthMarker, -6, 0, height) then
            markerHeight = height
        end
    end
end

function on_export(sender, name, value)
    if sender == "harbor-beacon" and name == "marker-height" and berthMarker then
        return markerHeight
    end
end
-- ROCLIC
