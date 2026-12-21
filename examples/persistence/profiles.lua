-- ROCLIC
-- Server-side module. One writer per resource. IDs come from the authority.
profiles = {}
local schemas = {
    user = {"text", {0, 2147483647}},
    character = {{1, 2147483647}, "text", {0, 100}, {1, 999}},
    item = {{1, 2147483647}, "text", {1, 1000000}},
    vehicle = {{1, 2147483647}, "text", {0, 100}, {0, 1000}, {0, 1}},
    movement = {{1, 2147483647}, {0, 2147483647}, {0, 2147483647}, {-2147483647, 2147483647}, {0, 2147483647}},
    property = {{1, 2147483647}, "text", {0, 1}},
    organization = {"text", {1, 2147483647}},
    member = {{1, 2147483647}, {1, 2147483647}, {1, 10}},
    preferences = {"text", {0, 100}, {0, 1}},
    world = {{0, 2147483647}, {0, 1439}, "text", {0, 1}},
}

local function valid(kind, id, fields)
    local schema = schemas[kind]
    if not schema or math.type(id) ~= "integer"
        or id < 1 or id > 2147483647 or #fields ~= #schema then
        return false
    end
    for i = 1, #schema do
        local field = fields[i]
        if not field or not records.pack(field) then return false end
        if schema[i] == "text" then
            if math.type(field) or #field < 1 or #field > 32 then return false end
        elseif math.type(field) ~= "integer" or field < schema[i][1] or field > schema[i][2] then
            return false
        end
    end
    if kind == "movement" then
        return fields[2] < id and fields[4] ~= 0 and fields[3] + fields[4] == fields[5]
    end
    return true
end

-- ROCLIC
function profiles.save(kind, id, ...)
    if not valid(kind, id, {...}) then return nil end
    local encoded = records.pack(kind, id, ...)
    if encoded then return storage.put(kind .. "_" .. id, encoded) end
end

function profiles.load(kind, id)
    if schemas[kind] and math.type(id) == "integer"
        and id > 0 and id <= 2147483647 then
        return storage.get(kind .. "_" .. id)
    end
end

local function checked(kind, id, tag, stored, ...)
    if tag == kind and stored == id and valid(kind, id, {...}) then return ... end
end

function profiles.decode(kind, id, encoded)
    return checked(kind, id, records.unpack(encoded))
end
-- ROCLIC
