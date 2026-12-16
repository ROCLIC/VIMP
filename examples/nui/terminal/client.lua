-- ROCLIC
local routes = {}
routes.status = function(action)
    if action == "read" then return "Sesión local activa" end
end

-- ROCLIC
local water = 2
routes.inventory = function(action)
    if action == "use" and water > 0 then water = water - 1
    elseif action == "restock" and water < 5 then water = water + 1
    elseif action ~= "read" then return "Límite de inventario" end
    return "Agua · " .. water .. " de 5"
end
nui.listen("inventory")

local speed = 0
routes.hud = function(action)
    if action == "step" then speed = (speed + 12) % 72
    elseif action == "reset" then speed = 0
    elseif action ~= "read" then return nil end
    return speed .. " km/h · Muelle 04"
end
nui.listen("hud")

local phone = "Agenda · Central del puerto"
routes.phone = function(action)
    if action == "call" then phone = "Llamada local · Central del puerto"
    elseif action == "hangup" then phone = "Llamada finalizada"
    elseif action == "message" then phone = "Central · Turno confirmado"
    elseif action ~= "read" then return nil end
    return phone
end
nui.listen("phone")

local role = "moderator"
local tickets = 2
routes.admin = function(action)
    if action == "read" then return "Moderación · Avisos pendientes · " .. tickets end
    if action == "resolve" and role == "moderator" and tickets > 0 then
        tickets = tickets - 1
        return "Pendientes · " .. tickets
    end
    if action == "reset" and role == "admin" then
        tickets = 0
        return "Cola reiniciada"
    end
    return "Acceso denegado"
end
nui.listen("admin")

local characters = {ana="Ana · Piloto",leo="Leo · Mecánico"}
local current = "ana"
routes.characters = function(action)
    if characters[action] then current = action
    elseif action ~= "read" then return "Personaje no disponible" end
    return characters.ana .. " / " .. characters.leo .. "\nActivo · " .. characters[current]
end
nui.listen("characters")

local parked = {ana=true,leo=true}
routes.garage = function(action)
    if action == "take" and parked[current] then parked[current] = false
    elseif action == "park" and not parked[current] then parked[current] = true
    elseif action ~= "read" then return "Operación no autorizada" end
    local vehicle = current == "ana" and "Coupé" or "Furgón"
    return vehicle .. (parked[current] and " · En garaje" or " · En circulación")
end
nui.listen("garage")

local balance = {ana=150,leo=200}
local cash = {ana=50,leo=0}
routes.bank = function(action)
    if action == "deposit" and cash[current] >= 50 then
        cash[current] = cash[current] - 50
        balance[current] = balance[current] + 50
    elseif action == "withdraw" and balance[current] >= 50 then
        cash[current] = cash[current] + 50
        balance[current] = balance[current] - 50
    elseif action ~= "read" then return "Fondos insuficientes" end
    return "Saldo · " .. balance[current] .. " / Efectivo · " .. cash[current]
end
nui.listen("bank")

nui.listen("status")
function on_nui_message(owner, topic, action)
    if owner ~= "terminal" then return nil end
    return routes[topic](action)
end
-- ROCLIC
