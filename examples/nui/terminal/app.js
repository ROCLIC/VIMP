// ROCLIC
const modules = [
    ["status", "Inicio",
        [],
        [["read", "Sesión local activa"]]],
    ["inventory", "Inventario",
        [["use", "Usar agua"], ["restock", "Reponer"]],
        [["read", "Agua · 2 de 5"],
         ["use", "Agua · 1 de 5"],
         ["use", "Agua · 0 de 5"],
         ["use", "Límite de inventario"],
         ["restock", "Agua · 1 de 5"]]],
    ["hud", "HUD",
        [["step", "Avanzar"], ["reset", "Reiniciar recorrido"]],
        [["read", "0 km/h · Muelle 04"],
         ["step", "12 km/h · Muelle 04"],
         ["step", "24 km/h · Muelle 04"],
         ["reset", "0 km/h · Muelle 04"]]],
    ["phone", "Teléfono",
        [["call", "Llamar a central"], ["hangup", "Colgar"], ["message", "Confirmar turno"]],
        [["read", "Agenda · Central del puerto"],
         ["call", "Llamada local · Central del puerto"],
         ["hangup", "Llamada finalizada"],
         ["message", "Central · Turno confirmado"]]],
    ["admin", "Administración",
        [["resolve", "Resolver aviso"], ["reset", "Reiniciar cola · Solo administrador"]],
        [["read", "Moderación · Avisos pendientes · 2"],
         ["resolve", "Pendientes · 1"],
         ["reset", "Acceso denegado"],
         ["read", "Moderación · Avisos pendientes · 1"]]],
    ["characters", "Personajes",
        [["ana", "Seleccionar a Ana"], ["leo", "Seleccionar a Leo"]],
        [["read", "Ana · Piloto / Leo · Mecánico\nActivo · Ana · Piloto"],
         ["leo", "Ana · Piloto / Leo · Mecánico\nActivo · Leo · Mecánico"],
         ["other", "Personaje no disponible"],
         ["ana", "Ana · Piloto / Leo · Mecánico\nActivo · Ana · Piloto"]]],
    ["garage", "Garaje",
        [["take", "Retirar vehículo"], ["park", "Guardar vehículo"]],
        [["read", "Coupé · En garaje"],
         ["take", "Coupé · En circulación"],
         ["foreign", "Operación no autorizada"],
         ["read", "Coupé · En circulación"],
         ["park", "Coupé · En garaje"]]],
    ["bank", "Banco",
        [["deposit", "Ingresar 50"], ["withdraw", "Retirar 50"]],
        [["read", "Saldo · 150 / Efectivo · 50"],
         ["deposit", "Saldo · 200 / Efectivo · 0"],
         ["deposit", "Fondos insuficientes"],
         ["withdraw", "Saldo · 150 / Efectivo · 50"]]],
]
const get = id => document.getElementById(id)
const nav = document.querySelector("nav")
let active = ""
let revision = 0

async function perform(topic, action) {
    const current = ++revision
    const reply = await vimp.request(topic, action)
    if (reply.owner !== "terminal" || reply.error) throw Error(reply.error || "owner")
    if (current === revision && topic === active) {
        get("value").textContent = reply.value
        get("feedback").textContent = ""
    }
    return reply.value
}

function button(container, title, fn) {
    const item = document.createElement("button")
    item.textContent = title
    item.onclick = () => fn().catch(failed)
    container.append(item)
    return item
}

// ROCLIC
async function select([topic,title,actions]) {
    active = topic
    for (const item of nav.children) {
        if (item.dataset.topic === topic) item.setAttribute("aria-current", "page")
        else item.removeAttribute("aria-current")
    }
    get("title").textContent = title
    get("value").textContent = "Cargando…"
    get("actions").replaceChildren()
    for (const [action,label] of actions)
        button(get("actions"), label, () => perform(topic, action))
    return perform(topic, "read")
}

function failed(error) {
    document.body.dataset.result = "failed"
    get("feedback").textContent = "No se pudo completar la solicitud · " + error.message
}

async function start() {
    for (const entry of modules)
        button(nav, entry[1], () => select(entry)).dataset.topic = entry[0]
    if (location.hash !== "#test") return select(modules[0])
    for (const entry of modules) {
        for (const [action,expected] of entry[3]) {
            const result = action === "read" ? await select(entry) : await perform(entry[0], action)
            if (result !== expected || get("value").textContent !== String(expected))
                throw Error(entry[0] + "/" + action)
        }
        document.body.dataset[entry[0]] = "passed"
    }
    document.body.dataset.result = "passed"
}
if (location.hash !== "#test") {
    setInterval(() => {
        if (active === "hud" && !document.hidden) perform("hud","step").catch(failed)
    }, 1200)
}
start().catch(failed)
// ROCLIC
