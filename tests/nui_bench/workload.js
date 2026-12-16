// ROCLIC
(async () => {
    const root = document.querySelector("main")
    const panels = ["Inventario", "HUD", "Teléfono", "Administración", "Personajes", "Garaje", "Banco"]
    const rows = []
    for (const title of panels) {
        const panel = document.createElement("section")
        panel.textContent = title
        for (let n = 0; n < 12; ++n) {
            const label = document.createElement("div")
            panel.appendChild(label)
            rows.push(label)
        }
        root.appendChild(panel)
    }
    const size = () => root.getBoundingClientRect().width
    const update = i => {
        rows.forEach((row, j) => { row.textContent = "VIMP " + (i + j) })
        return size()
    }
    const report = async data => {
        const response = await fetch("result", {method:"POST", body:JSON.stringify(data)})
        if (!response.ok) throw Error("report")
    }

    // ROCLIC
    await report({phase:"ready", width:update(0), rows:rows.length, agent:navigator.userAgent})
    for (let i=0;i<30;++i) update(i)
    const batches = []
    let checksum = 0
    for (let batch=0;batch<20;++batch) {
        await new Promise(resolve => setTimeout(resolve, 10))
        const start = performance.now()
        for (let i=0;i<25;++i) checksum += update(batch*25+i)
        batches.push(performance.now()-start)
    }
    await report({phase:"done", checksum, batches, last:rows.at(-1).textContent,
        features:{grid:CSS.supports("display","grid"), audio:!!window.AudioContext,
            socket:!!window.WebSocket, fetch:!!window.fetch, worker:!!window.Worker,
            focus:!!HTMLElement.prototype.focus, messaging:!!window.MessageChannel,
            canvas:!!document.createElement("canvas").getContext("2d")}})
})()
// ROCLIC
