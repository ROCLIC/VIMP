// ROCLIC
"use strict";
const get = id => document.getElementById(id);
const source = get("source");
let options = [], index = 0, prefix = "", changed = false;
function select(next) {
  index = next;
  const rows = get("options").children;
  for (let i = 0; i < rows.length; i++) rows[i].classList.toggle("selected", i === index);
  rows[index]?.scrollIntoView({block: "nearest"});
  const item = options[index];
  get("hint").textContent = item ? item.description + " · " + item.returns + " · " + item.side : "Sin coincidencias";
}
function complete(i) {
  const item = options[i];
  const end = source.selectionStart;
  const start = end - prefix.length;
  const text = item.name.startsWith("on_") ? item.call : item.name + "()";
  source.setRangeText(text, start, source.selectionEnd, "end");
  const pos = start + text.length - (item.params.length && text.endsWith("()") ? 1 : 0);
  source.setSelectionRange(pos, pos);
  changed = true;
  source.focus();
  suggest();
}
function suggest(all = false) {
  prefix = source.value.slice(0, source.selectionStart).match(/[a-zA-Z_][a-zA-Z0-9_.]*$/)?.[0] || "";
  options = vimpAPI.filter(item => (prefix || all) && item.name.startsWith(prefix) &&
    (item.side === "ambos" || item.side.startsWith(get("side").value)));
  get("options").replaceChildren(...options.map((item, i) => {
    const row = document.createElement("button");
    row.textContent = item.call;
    row.onclick = () => complete(i);
    return row;
  }));
  const known = vimpAPI.find(item => item.name === prefix);
  if (!options.length && known && known.side !== "ambos") {
    get("hint").textContent = known.name + " · Disponible en " + known.side +
      ". Comprueba el recurso con " + (get("side").value === "cliente" ? "check-client" : "check") + ".";
    index = 0;
    return;
  }
  select(0);
}
// ROCLIC
source.oninput = () => { changed = true; suggest(); };
source.onclick = () => suggest();
get("side").onchange = () => suggest(true);
source.onkeydown = event => {
  if (event.ctrlKey && event.code === "Space") suggest(true);
  else if (options.length && event.key === "Tab") complete(index);
  else if (options.length && ["ArrowDown", "ArrowUp"].includes(event.key))
    select((index + (event.key === "ArrowDown" ? 1 : -1) + options.length) % options.length);
  else {
    if (event.key === "Escape" || event.key.startsWith("Arrow") || ["Home", "End"].includes(event.key)) {
      options = [];
      get("options").replaceChildren();
      get("hint").textContent = "";
    }
    return;
  }
  event.preventDefault();
};
get("file").onchange = async event => {
  const file = event.target.files[0];
  if (!file || !/\.lua$/i.test(file.name) || file.size > 65536) {
    get("status").textContent = "Elige un archivo Lua de hasta 64 KiB.";
    return;
  }
  if (changed && !confirm("¿Descartar los cambios del editor?")) return;
  source.value = await file.text();
  changed = false;
  get("side").value = /client/i.test(file.name) ? "cliente" : "servidor";
  get("name").textContent = file.name;
  get("status").textContent = "Archivo local abierto · Ctrl + Espacio para sugerencias";
  suggest(true);
};
get("save").onclick = () => {
  const blob = new Blob([source.value], {type: "text/plain"});
  if (blob.size > 65536) {
    get("status").textContent = "El código supera 64 KiB.";
    return;
  }
  const link = document.createElement("a");
  link.href = URL.createObjectURL(blob);
  link.download = get("name").textContent;
  link.click();
  setTimeout(() => URL.revokeObjectURL(link.href), 1000);
};
window.onbeforeunload = event => { if (changed) event.preventDefault(); };
suggest(true);
// ROCLIC
