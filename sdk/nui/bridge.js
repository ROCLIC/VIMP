// ROCLIC
(() => {
    const page = new URL("__VIMP_PAGE__")
    const source = new URL(document.currentScript.src)
    if (location.href.split("#")[0] !== page.href || source.origin !== page.origin ||
        window !== window.top || page.hostname !== "127.0.0.1") return
    const endpoint = new URL("./exchange", document.currentScript.src)
    let next = Number("__VIMP_SEQUENCE__") || 1
    let tail = Promise.resolve()
    const send = async (topic, value) => {
        if (typeof topic !== "string" || !/^[a-z][a-z0-9_-]{0,31}$/.test(topic) ||
            !(typeof value === "boolean" || Number.isFinite(value) ||
              (typeof value === "string" && new TextEncoder().encode(value).length <= 128)))
            throw new TypeError("invalid_message")
        const id = next
        const response = await fetch(endpoint, {method: "POST", credentials: "omit",
            redirect: "error", body: JSON.stringify([id, topic, value])})
        if (!response.ok) throw new Error("bridge_unavailable")
        const reply = await response.json()
        if (reply.id !== id) throw new Error("unexpected_sequence")
        next++
        return reply
    }

    // ROCLIC
    window.vimp = Object.freeze({
        request(topic, value) {
            const task = tail.then(() => send(topic, value))
            tail = task.catch(() => {})
            return task
        }
    })
})()
// ROCLIC
