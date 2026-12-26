// ROCLIC
(() => {
  let pending;
  function loadIndex() {
    if (!pending) {
      pending = fetch("/buscar.json").then(response => response.json()).then(rows => {
        topics.push(...rows);
        if (dialog.open) filterTopics();
      }).catch(() => { pending = undefined; });
    }
  }
  new MutationObserver(() => { if (dialog.open) loadIndex(); })
    .observe(dialog, {attributes:true, attributeFilter:["open"]});
  for (const button of document.querySelectorAll(".lookup")) {
    button.hidden = false;
    button.addEventListener("click", openSearch);
  }
  const form = document.querySelector("#directory");
  if (!form) return;
  const file = document.querySelector("#import");
  const output = document.querySelector("#listings");
  const status = document.querySelector("#directory-status");
  const [query, language, category, slots] = document.querySelectorAll(".filters input,.filters select");
  let servers = [], source = "", controller;
  function valid(s) {
    const integer = (n, min, max) => Number.isInteger(n) && n >= min && n <= max;
    const text = value => typeof value === "string" && value.length > 0 && value.length <= 200;
    return s && text(s.name) && text(s.id) && text(s.host) && s.host.split(".").length === 4 &&
      s.host.split(".").every(part => /^(0|[1-9]\d{0,2})$/.test(part) && Number(part) <= 255) &&
      integer(s.port, 1, 65535) && integer(s.capacity, 1, 1024) && integer(s.players, 0, s.capacity) &&
      typeof s.online === "boolean" && [s.region,s.language,s.category].every(x => x === undefined || text(x)) &&
      (s.tags === undefined || (Array.isArray(s.tags) && s.tags.length <= 8 && s.tags.every(text)));
  }
  function render() {
    output.replaceChildren();
    if (!source) return;
    const words = normalize(query.value.trim()).split(/\s+/);
    for (const s of servers) {
      const address = s.host + ":" + s.port;
      const fields = [s.language, s.category, s.region, ...(s.tags || [])].filter(Boolean);
      const index = normalize([s.id,s.name,address,...fields].join(" "));
      if (!words.every(word => index.includes(word)) || (language.value && s.language !== language.value)
          || (category.value && s.category !== category.value)
          || (slots.value && (!s.online || (slots.value === "open" ? s.players >= s.capacity : !s.players)))) continue;
      const card = document.createElement("article");
      const title = document.createElement("h3");
      title.textContent = s.name;
      const info = document.createElement("p");
      info.textContent = [(s.online ? "En línea" : "Sin conexión"), s.players + "/" + s.capacity, ...fields].join(" · ");
      const host = document.createElement("code");
      host.textContent = address;
      card.append(title,info,host);
      output.append(card);
    }
    status.textContent = source + " · Resultados " + output.childElementCount + " de " + servers.length;
  }

  // ROCLIC
  const limit = 1024 * 1024;
  async function readStream(stream) {
    const reader = stream.getReader();
    let size = 0;
    const chunks = [];
    while (true) {
      const {done, value} = await reader.read();
      if (done) break;
      size += value.byteLength;
      if (size > limit) {
        await reader.cancel();
        throw Error();
      }
      chunks.push(value);
    }
    return JSON.parse(await new Blob(chunks).text());
  }
  async function load(local) {
    controller?.abort();
    const current = controller = new AbortController();
    const timer = setTimeout(() => current.abort(), 10000);
    source = "";
    servers = [];
    render();
    status.textContent = "Leyendo listado…";
    try {
      let stream;
      if (local) {
        stream = local.stream();
      } else {
        const url = new URL(form.elements.endpoint.value);
        if (url.protocol !== "https:" || url.username || url.password || url.pathname !== "/v1/servers"
            || url.search || url.hash) throw Error();
        const response = await fetch(url, {signal:current.signal, credentials:"omit", cache:"no-store",
          redirect:"error", referrerPolicy:"no-referrer"});
        if (!response.ok) throw Error();
        stream = response.body;
      }
      const data = await readStream(stream);
      if (current !== controller) return;
      if (!Array.isArray(data.servers) || data.servers.length > 500 || !data.servers.every(valid)) throw Error();
      servers = data.servers;
      source = local ? "Captura local, estado histórico" : "Consulta a las " + new Date().toLocaleTimeString("es");
      for (const select of [language, category]) {
        select.length = 1;
        const options = new Set(servers.map(s => s[select.id]).filter(Boolean));
        for (const choice of [...options].sort()) select.add(new Option(choice, choice));
      }
      render();
    } catch {
      if (controller === current) status.textContent = "No se pudo leer el listado. Comprueba el formato JSON, el límite de 1 MiB y 500 entradas o la URL HTTPS /v1/servers y el permiso CORS.";
    } finally {
      clearTimeout(timer);
    }
  }
  form.addEventListener("submit", e => { e.preventDefault(); load(); });
  file.addEventListener("change", () => { if (file.files.length) load(file.files[0]); });
  for (const field of [query,language,category,slots]) field.addEventListener("input", render);
})();
// ROCLIC
