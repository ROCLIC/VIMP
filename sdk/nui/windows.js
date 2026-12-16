// ROCLIC
(() => {
    const windows = new Map()
    let stack = []
    let previous = null
    let suspended = false
    const current = () => stack.at(-1)
    const restore = () => {
        for (const [id, panel] of windows) {
            panel.hidden = suspended || !stack.includes(id)
            panel.inert = suspended || id !== current()
        }
        const panel = suspended ? null : windows.get(current())
        if (panel) {
            const target = panel.querySelector("[autofocus],button:not(:disabled),input:not(:disabled)")
            ;(target || panel).focus()
        } else if (previous?.isConnected) {
            previous.focus()
        }
    }

    // ROCLIC
    const api = {
        register(id, panel) {
            if (!(panel instanceof HTMLElement) || !panel.isConnected || windows.size >= 8 ||
                typeof id !== "string" || !/^[a-z][a-z0-9_-]{0,31}$/.test(id) ||
                windows.has(id) || [...windows.values()].some(other =>
                    other.contains(panel) || panel.contains(other))) return false
            panel.tabIndex = -1
            panel.hidden = panel.inert = true
            windows.set(id, panel)
            return true
        },
        suspend() {
            suspended = true
            restore()
        },
        resume() {
            suspended = false
            restore()
        },
        dispose() {
            stack = []
            suspended = true
            restore()
            windows.clear()
            previous = null
        },
        open(id) {
            return api.focus(id)
        },
        update(id, text) {
            if (suspended || !stack.includes(id) || typeof text !== "string" || text.length > 512)
                return false
            const output = windows.get(id).querySelector("[data-output]")
            if (!output) return false
            output.textContent = text
            return true
        },
        focus(id) {
            if (!windows.has(id) || suspended) return false
            if (!stack.length) previous = document.activeElement
            stack = stack.filter(item => item !== id)
            stack.push(id)
            restore()
            return true
        },
        close(id) {
            if (!stack.includes(id)) return false
            stack = stack.filter(item => item !== id)
            restore()
            if (!stack.length) previous = null
            return true
        },
        current: () => suspended ? undefined : current()
    }
    window.addEventListener("pagehide", event => event.persisted ? api.suspend() : api.dispose())
    window.addEventListener("pageshow", event => { if (event.persisted) api.resume() })
    window.vimpWindows = Object.freeze(api)
})()
// ROCLIC
