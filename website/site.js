// ROCLIC
const root = new URL(".", document.currentScript.src);
const menu = document.querySelector("#menu");
const toggle = document.querySelector(".toggle");
const search = document.querySelector(".find");
const dialog = document.querySelector("dialog");
const input = dialog.querySelector("input");
const results = dialog.querySelector(".results");
const topics = [
  ["Descargar VIMP Alpha", "puerto/", "windows ubuntu linux instalar zip"],
  ["Crear un servidor en Windows", "puerto/#windows", "puerto 30120 conectar launcher"],
  ["Arrancar en Ubuntu", "puerto/#ubuntu", "linux terminal"],
  ["Configurar la baliza del puerto", "puerto/#recursos", "lua harbor eventos"],
  ["Solucionar problemas de conexión", "puerto/#ayuda", "ayuda errores"],
  ["Avances de los cinco bloques", "desarrollo/#plataforma", "vehículos pasajeros voz roleplay NUI sqlite datos"],
  ["Launcher y favoritos", "#launcher", "historial directorio búsqueda"],
  ["Panel de administración", "desarrollo/#panel", "operador copias recursos permisos"],
  ["Desarrollar con Lua", "desarrollo/#lua", "sdk scripts recursos eventos"],
  ["Documentación de VIMP", "desarrollo/#guias", "api guías compilar sdk"],
  ["Pruebas de carga con bots", "desarrollo/#laboratorio", "rendimiento 500 1024 5000 latencia"],
  ["Objetivo de integración con GTA VI", "#gta-vi", "gta 6 tráiler"],
  ["Comunidad y preguntas frecuentes", "#comunidad", "soporte foro bugs github"]
];

function setMenu(open) {
  toggle.setAttribute("aria-expanded", String(open));
  menu.classList.toggle("open", open);
}
toggle.hidden = false;
toggle.addEventListener("click", () => setMenu(!menu.classList.contains("open")));
document.addEventListener("click", event => {
  if (!toggle.contains(event.target)) setMenu(false);
});

function normalize(text) {
  return text.toLowerCase().normalize("NFD").replace(/\p{M}/gu, "");
}

function filterTopics() {
  const words = normalize(input.value.trim()).split(/\s+/);
  results.replaceChildren();
  for (const [title, path, keywords] of topics) {
    const haystack = normalize(title + " " + keywords);
    if (!words.every(word => haystack.includes(word))) continue;
    const link = document.createElement("a");
    link.href = new URL(path, root);
    link.textContent = title;
    results.append(link);
  }
  const count = results.childElementCount;
  const status = dialog.querySelector("[role=status]");
  status.textContent = count === 1 ? "1 tema disponible" : count + " temas disponibles";
  if (!count) status.textContent = "Sin resultados. Prueba con puerto, Lua o panel.";
}

function openSearch() {
  setMenu(false);
  input.value = "";
  filterTopics();
  dialog.showModal();
  input.focus();
}
search.hidden = false;
search.addEventListener("click", openSearch);
input.addEventListener("input", filterTopics);
input.addEventListener("keydown", event => {
  if (event.key === "Escape") {
    event.preventDefault();
    dialog.close();
  }
  if (event.key === "Enter" && !event.isComposing) {
    event.preventDefault();
    results.firstElementChild?.click();
  }
});
results.addEventListener("click", () => dialog.close());
document.addEventListener("keydown", event => {
  if (dialog.open || event.ctrlKey || event.altKey || event.metaKey) return;
  if (event.key === "Escape" && menu.classList.contains("open")) {
    setMenu(false);
    toggle.focus();
  }
  if (event.key === "/" && !event.target.closest("input, textarea, [contenteditable]")) {
    event.preventDefault();
    openSearch();
  }
});

// ROCLIC
const media = document.querySelector(".media");
if (media) {
  media.hidden = false;
  media.addEventListener("toggle", () => {
    if (media.open) {
      media.append(media.querySelector("template").content.cloneNode(true));
    } else {
      media.querySelectorAll("iframe, .screenshots").forEach(element => element.remove());
    }
  });
}

const choices = document.querySelector(".choices");
if (choices) {
  const buttons = [...choices.querySelectorAll("button")];
  function selectFeature(selected) {
    for (const button of buttons) {
      const active = selected === button;
      button.setAttribute("aria-pressed", String(active));
      document.getElementById(button.getAttribute("aria-controls")).hidden = !active;
    }
  }
  function followHash() {
    const selected = buttons.find(button => button.getAttribute("aria-controls") === location.hash.slice(1));
    if (selected) {
      selectFeature(selected);
      choices.scrollIntoView({block: "start"});
    }
  }
  choices.hidden = false;
  buttons.forEach(button => button.addEventListener("click", () => {
    selectFeature(button);
    if (document.querySelector(".feature:target")) {
      history.replaceState(null, "", "#" + button.getAttribute("aria-controls"));
    }
  }));
  selectFeature(buttons[0]);
  followHash();
  window.addEventListener("hashchange", followHash);
}

for (const snippet of document.querySelectorAll("pre code")) {
  const button = document.createElement("button");
  button.className = "copy";
  button.textContent = "Copiar";
  button.setAttribute("aria-live", "polite");
  snippet.after(button);
  let reset;
  button.addEventListener("click", async () => {
    try {
      await navigator.clipboard.writeText(snippet.textContent);
      button.textContent = "Copiado";
    } catch {
      const range = document.createRange();
      range.selectNodeContents(snippet);
      window.getSelection().removeAllRanges();
      window.getSelection().addRange(range);
      button.textContent = "Copia el texto seleccionado";
    }
    clearTimeout(reset);
    reset = setTimeout(() => { button.textContent = "Copiar"; }, 3200);
  });
}
// ROCLIC
