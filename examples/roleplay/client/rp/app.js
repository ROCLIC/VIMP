// ROCLIC
"use strict"
const get = id => document.getElementById(id)
let pending, stopped = false
const feedback = {
    unbound: "Esta sesión necesita una invitación vinculada a una cuenta.",
    denied: "Operación denegada. Comprueba las condiciones y el saldo.",
    busy: "Hay otra operación en curso. Vuelve a consultar antes de continuar.",
    expired: "La oferta ha caducado o cambió una sesión.",
    conflict: "El registro cambió. Consulta la última operación.",
    invalid: "Datos no válidos.", unavailable: "Servicio no disponible.",
    pending: "Ya hay una oferta pendiente."
}
function show(text) {
    if (typeof text !== "string") return
    const [state, ...arg] = text.split(" ")
    let message = feedback[state] || text
    if (state === "unbound") {
        get("session").textContent = "Sin cuenta"
        document.querySelectorAll("button").forEach(button => button.disabled = true)
    }
    if (state === "session") {
        get("session").textContent = "Sesión " + arg[0]
        message = "Cliente conectado. Consulta tus personajes o tu cartera."
    }
    if (state === "offered") message = "Oferta · vendedor " + arg[0] + " · secuencia " + arg[1] + " · " + arg[2] + " · precio " + arg[3]
    if (state === "paid") message = "Compra confirmada · operación " + arg[0]
    if (state === "already_paid") message = "Operación " + arg[0] + " ya confirmada."
    if (state === "cancelled") message = "Oferta " + arg[0] + " cancelada."
    if (state === "sales" || state === "purchases") {
        const label = state === "sales" ? "Ventas" : "Compras"
        const items = {water: "Agua", kit: "Kit", radio: "Radio"}
        const rows = []
        for (let i = 0; i + 2 < arg.length; i += 3)
            rows.push("#" + arg[i] + " · " + items[arg[i + 1]] + " · " + arg[i + 2] + " créditos")
        message = label + (rows.length ? " · " + rows.join(" / ") : " · Sin recibos")
    }
    if (state === "status") message = "Última secuencia " + arg[0] + " · " + arg[1]
    if (state === "read" && arg.length === 7)
        message = "Efectivo " + arg[0] + " · Banco " + arg[1] + " · Agua " + arg[2] + " · Kits " + arg[3] + " · Radios " + arg[4]
    if ((state === "read" || state === "stored") && arg.length === 4)
        message = "Selección " + arg[0] + " · Personajes " + arg.slice(1).join(" / ")
    if (state === "read" && arg.length === 6)
        message = "Perfil " + arg[1] + " · Rostro " + arg[3] + " · Pelo " + arg[4] + " · Conjunto " + arg[5]
    get("notice").textContent = message
    const row = document.createElement("li")
    row.textContent = message
    get("history").prepend(row)
    if (get("history").childElementCount > 10) get("history").lastElementChild.remove()
}
async function send(topic, text) {
    if (stopped) return
    try {
        const response = await window.vimp.request(topic, text)
        if (response.error) throw Error("unavailable")
        for (const [name, value] of response.messages) if (name === "result") show(value)
        if (response.value !== true) show("unavailable")
    } catch {
        stopped = true
        get("session").textContent = "Sin conexión"
        get("notice").textContent = "La interfaz perdió la conexión. Comprueba el cliente y el servidor."
        document.querySelectorAll("button").forEach(button => button.disabled = true)
    }
}
// ROCLIC
get("characters").onclick = () => send("character", "get")
for (const action of ["profile", "select"])
    get(action).onclick = () => send("character", action + " " + get("slot").value)
for (const action of ["balance", "status", "sales", "purchases"]) get(action).onclick = () => send("trade", action)
const clear = () => { pending = null; get("review").hidden = true }
for (const action of ["offer", "accept", "cancel"]) get(action).onclick = () => {
    clear()
    const [peer, seq, item, price] = ["peer", "seq", "item", "price"].map(id => get(id).value)
    const valid = value => /^[1-9][0-9]*$/.test(value)
    if (!valid(seq) || (action !== "cancel" && (!valid(peer) || !valid(price)))) {
        get("notice").textContent = "Introduce identificadores y cantidades enteras positivas."
        return
    }
    pending = action === "cancel" ? "cancel " + seq : [action, peer, seq, item, price].join(" ")
    const verb = action === "offer" ? "Vender a" : "Comprar a"
    get("terms").textContent = action === "cancel" ? "Cancelar la oferta " + seq :
        verb + " la sesión " + peer + " · " + get("item").selectedOptions[0].textContent +
        " por " + price + " · Secuencia " + seq
    get("review").hidden = false
}
document.querySelectorAll("input,select").forEach(field => field.oninput = clear)
get("back").onclick = clear
get("confirm").onclick = () => {
    const text = pending
    clear()
    if (text) send("trade", text)
}
async function poll() {
    await send("sync", true)
    if (!stopped) setTimeout(poll, 400)
}
send("trade", "session").then(poll)
// ROCLIC
