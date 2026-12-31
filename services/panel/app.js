// ROCLIC
"use strict";

const get = (id) => document.getElementById(id);
const errors = {
  invalid_backup: "Revisa la copia. Falló la lectura, la huella o la validación del servidor.",
  invalid_configuration: "No se pudo leer la configuración o su carpeta de copias.",
  command_rejected: "El servidor rechazó la orden. Comprueba el recurso y el comando en el registro.",
  unconfirmed: "Sin acuse del servidor. Revisa el registro antes de repetir la orden.",
  panel_unavailable: "No se pudo confirmar la operación. Revisa el almacenamiento del supervisor.",
  permission_denied: "Tu cuenta no tiene permiso para esta acción.",
  invalid_credentials: "Las credenciales no son válidas.",
  login_required: "Tu sesión terminó. Vuelve a iniciar sesión.",
  invalid_data: "Revisa los valores del formulario.",
  conflict: "Los datos cambiaron, la dirección está ocupada o la acción ya está en curso. Actualiza y vuelve a intentarlo.",
  rate_limited: "Se alcanzó el límite de intentos. Espera un minuto.",
  not_found: "La entrada ya no existe. Actualiza la lista.",
};
const activityLabels = {
  enroll: "Registró", edit: "Editó", rotate: "Renovó el token de", remove: "Retiró",
  start_requested: "Solicitó iniciar", restart_requested: "Solicitó reiniciar",
  ban: "Suspendió", unban: "Restituyó el acceso a",
  allow: "Añadió a la lista", disallow: "Retiró de la lista",
  restrict: "Activó la lista de", unrestrict: "Desactivó la lista de",
  stop_requested: "Solicitó detener", invite: "Emitió una invitación para",
};
const stateLabels = {
  stopped: "Detenido", starting: "Iniciando", running: "En ejecución",
  stopping: "Deteniendo", failed: "Requiere atención",
};
const runtimeErrors = {
  spawn_failed: "El ejecutable no pudo abrirse.",
  unexpected_exit: "El servidor terminó antes de una parada solicitada. Consulta el registro.",
  startup_timeout: "El servidor no publicó su estado durante el arranque.",
  status_timeout: "El servidor dejó de publicar su estado.",
  stop_timeout: "El servidor necesitó una parada forzada.",
  lease_failed: "No se pudo renovar el permiso temporal del proceso.",
};
const dateTime = new Intl.DateTimeFormat("es", { dateStyle: "short", timeStyle: "medium" });
let selectedInstance = sessionStorage.getItem("vimp-instance") || "";
get("instance").onchange = event => {
  sessionStorage.setItem("vimp-instance", event.currentTarget.value);
  location.reload();
};
let csrf = "";
let servers = [];
let editing = null;
let refreshing = null;
let lastRows = "";
let lastActivity = "";
let runtimeBusy = false;
let lastRuntime = null;
let rights = [];
const can = (key) => rights.includes(key);

function formatTime(value) {
  return value ? dateTime.format(new Date(value * 1000)) : "—";
}

function message(text = "", failure = false) {
  get("notice").textContent = text;
  get("notice").classList.toggle("failure", failure);
  get("notice").hidden = !text;
}

async function request(path, data) {
  const startingSession = csrf;
  const options = { cache: "no-store", signal: AbortSignal.timeout(8000) };
  if (data !== undefined) {
    options.method = "POST";
    options.headers = { "Content-Type": "application/json", "X-VIMP-CSRF": csrf };
    options.body = JSON.stringify(data);
  }
  if (path.startsWith("managed") && selectedInstance) {
    options.headers = {...options.headers, "X-VIMP-Instance": selectedInstance};
  }
  const response = await fetch("/v1/admin/" + path, options);
  const result = response.status === 204 ? {} : await response.json();
  if (startingSession !== csrf) throw new Error("La sesión ha cambiado.");
  if (!response.ok) {
    if (response.status === 401 && path !== "login") showLogin();
    throw new Error(errors[result.error] || "La operación no se pudo completar.");
  }
  // A pending poll may still hold a snapshot from before this write.
  if (data !== undefined && path.startsWith("managed/") && result?.managed) {
    refreshing = null;
  }
  return result;
}

let auditQuery = null;
let auditBefore = null;

function renderAudit(events) {
  get("audit").replaceChildren(...events.map(event => {
    const row = document.createElement("li");
    const result = event.result ? "HTTP " + event.result : "Pendiente";
    row.textContent = formatTime(event.recorded_at) + " · " + event.operator + " · " +
      event.scope + " · " + event.action + " " + event.detail + " · " + result;
    return row;
  }));
}

function resetAudit() {
  auditQuery = auditBefore = null;
  get("audit-search").reset();
  get("audit-older").hidden = true;
  get("audit-status").textContent = "Últimas operaciones en directo";
  renderAudit([]);
}

async function searchAudit(filters) {
  if (!can("audit")) return;
  auditQuery = filters;
  get("audit-older").hidden = true;
  get("audit-status").textContent = "Buscando operaciones…";
  renderAudit([]);
  try {
    const page = await request("audit/search", filters);
    if (auditQuery !== filters || !can("audit")) return;
    renderAudit(page.events);
    auditBefore = page.before;
    get("audit-older").hidden = !auditBefore;
    get("audit-status").textContent = page.events.length
      ? "Operaciones en esta página · " + page.events.length : "Sin coincidencias";
  } catch (error) {
    if (auditQuery === filters) get("audit-status").textContent = error.message;
  }
}

get("audit-search").onsubmit = event => {
  event.preventDefault();
  const filters = Object.fromEntries(new FormData(event.currentTarget));
  if (filters.result === "") delete filters.result;
  else filters.result = Number(filters.result);
  searchAudit(filters);
};
get("audit-older").onclick = () => {
  if (auditQuery && auditBefore) searchAudit({...auditQuery, before: auditBefore});
};
get("audit-live").onclick = () => {
  resetAudit();
  refresh().catch(error => message(error.message, true));
};

function showLogin() {
  resetAudit();
  const reset = Boolean(csrf);
  csrf = "";
  rights = [];
  accessLoaded = false;
  get("dashboard").hidden = true;
  get("account").hidden = true;
  get("login").hidden = false;
  for (const id of ["server-dialog", "confirm-dialog", "secret-dialog"]) {
    if (get(id).open) get(id).close();
  }
  get("secret-value").value = "";
  if (reset) {
    sessionStorage.removeItem("vimp-instance");
    location.reload();
  }
}

async function showDashboard(session) {
  csrf = session.csrf;
  get("operator").textContent = session.name;
  get("login").hidden = true;
  get("account").hidden = false;
  get("dashboard").hidden = false;
  await refresh();
}

function button(text, label, handler) {
  const control = document.createElement("button");
  control.type = "button";
  control.className = "secondary small";
  control.textContent = text;
  control.setAttribute("aria-label", label);
  control.onclick = handler;
  return control;
}

function renderServers() {
  const query = get("search").value.trim().toLocaleLowerCase();
  const filter = get("filter").value;
  const results = servers.filter((server) =>
    (filter === "all" || filter === "online" && server.online ||
     filter === "offline" && !server.online || filter === "hidden" && !server.listed) &&
    [server.id, server.name, server.host, String(server.port)].some((text) => text.toLocaleLowerCase().includes(query)));
  const signature = JSON.stringify([can("directory"), servers.length, results]);
  if (signature === lastRows) return;
  lastRows = signature;
  const focused = document.activeElement?.getAttribute("aria-label");
  const controls = new Map();
  const rows = results.map((server) => {
    const row = document.createElement("tr");
    const name = row.insertCell();
    const id = document.createElement("small");
    name.append(document.createTextNode(server.name), id);
    id.textContent = server.id;
    row.insertCell().textContent = server.host + ":" + server.port;
    const state = row.insertCell();
    const status = document.createElement("span");
    status.className = server.online ? "status online" : "status offline";
    status.textContent = server.online ? "En línea" : "Sin conexión";
    state.append(status);
    if (!server.listed) {
      const visibility = document.createElement("small");
      visibility.textContent = "Oculto";
      state.append(visibility);
    }
    row.insertCell().textContent = server.online ? server.players + "/" + server.capacity : "—";
    row.insertCell().textContent = formatTime(server.last_seen);
    const cell = row.insertCell();
    const container = document.createElement("div");
    container.className = "actions";
    const edit = button("Editar", "Editar " + server.id, () => openServer(server));
    const rotate = button("Renovar token", "Renovar token de " + server.id, () => rotateToken(server, rotate));
    const remove = button("Retirar", "Retirar " + server.id, () => removeServer(server, remove));
    for (const control of [edit, rotate, remove]) controls.set(control.getAttribute("aria-label"), control);
    container.append(edit, rotate, remove);
    if (can("directory")) cell.append(container);
    return row;
  });
  get("servers").replaceChildren(...rows);
  get("table").hidden = !rows.length;
  get("empty").hidden = Boolean(rows.length);
  get("empty").textContent = servers.length ? "Ningún servidor coincide con los filtros." : "Todavía no hay servidores registrados.";
  controls.get(focused)?.focus({ preventScroll: true });
}

function renderActivity(events) {
  const signature = JSON.stringify(events);
  if (signature === lastActivity) return;
  lastActivity = signature;
  const rows = events.map((event) => {
    const row = document.createElement("li");
    const time = document.createElement("time");
    time.dateTime = new Date(event.recorded_at * 1000).toISOString();
    time.textContent = formatTime(event.recorded_at);
    const text = document.createElement("span");
    text.textContent = event.operator + " · " + (activityLabels[event.action] || event.action) + " " + event.target;
    row.append(time, text);
    return row;
  });
  get("activity").replaceChildren(...rows);
  get("activity-empty").hidden = Boolean(rows.length);
}

// ROCLIC
function summary(server, available) {
  const active = available && server?.state === "running";
  const elapsed = active ? server.uptime_seconds : 0;
  const warning = !available || server?.error || server?.announcement_failed;
  get("summary").dataset.health = warning ? "warning" : "ok";
  get("summary-title").textContent = server?.entry || server?.config || "Directorio de servidores";
  get("summary-state").textContent = available ? (stateLabels[server?.state] || "Sin supervisión") : "Sin datos";
  get("summary-uptime").textContent = active ?
    Math.floor(elapsed / 3600) + " h " + Math.floor(elapsed / 60) % 60 + " min " + elapsed % 60 + " s" : "—";
  get("summary-load").textContent = active ? server.players + " / " + server.capacity : "—";
  get("summary-presence").textContent = !available ? "Sin datos" : !server?.entry ? "Sin vincular" :
    server.announcement_failed ? "Error de anuncio" : active ? "Anunciada" : "Inactiva";
  get("occupancy-alert").hidden = !available || !server?.crowded;
  get("occupancy-alert").textContent = server?.crowded ?
    "Ocupación alta · Se ha alcanzado el umbral del " + server.threshold + " %" : "";
  const stats = available && active && server.metrics;
  const seconds = stats?.interval_s;
  const memory = bytes => Number.isFinite(bytes) && bytes > 0 ? (bytes / 1048576).toFixed(1) + " MiB" : "—";
  get("summary-cpu").textContent = Number.isFinite(stats?.cpu_cores) && stats.cpu_cores >= 0 ?
    stats.cpu_cores.toFixed(2) + " núcleos" : "—";
  get("summary-ram").textContent = memory(stats?.rss_bytes);
  get("summary-peak").textContent = memory(stats?.peak_rss_bytes);
  get("summary-metrics").textContent = seconds > 0 ?
    "Últimos " + seconds.toFixed(3) + " s · Entrada " + (stats.messages / seconds).toFixed(1) +
    " mensajes/s · Mundo en cola " + (stats.world_bytes / seconds).toFixed(1) +
    " B/s · Lua " + (server.resources.reduce((sum, r) => sum + r.heap_bytes, 0) / 1024).toFixed(1) +
    " KiB" : "";
  get("summary-health").textContent = available ?
    "Directorio y base de datos disponibles · " + (server ? "Supervisor conectado" : "Sin instancia local") +
    (active ? " · Muestra del servidor " + formatTime(server.sampled_at) : "") :
    "Sin comunicación con el panel. Actualiza para comprobar el estado.";
}

function renderResources(server) {
  const list = get("resource-list");
  const signature = JSON.stringify([server.generation, rights,
    server.resources.map(({name, active, failed, version}) => [name, active, failed, version])]);
  if (list.dataset.signature === signature) return;
  list.dataset.signature = signature;
  list.replaceChildren(...server.resources.map((item) => {
    const row = document.createElement("p");
    row.className = "section-title";
    row.textContent = item.name + (item.version ? " · " + item.version : "") + " · " +
      (item.active ? "Activo" : item.failed ? "Con error" : "Detenido");
    const controls = document.createElement("span");
    controls.className = "actions";
    if (can("resources")) {
      for (const verb of item.active ? ["restart", "stop"] : ["start"]) {
        const label = {start: "Iniciar", stop: "Detener", restart: "Reiniciar"}[verb];
        controls.append(button(label, label + " recurso " + item.name, async (event) => {
          const control = event.currentTarget;
          if (!await confirmAction(label + " " + item.name,
            "La acción puede afectar a los recursos que dependen de este módulo.", label)) return;
          await run(control, async () => {
            const result = await request("managed/resource",
              {generation: server.generation, action: verb, resource: item.name});
            renderManaged(result.managed);
            message("Operación confirmada para " + item.name + ".");
          });
        }));
      }
    }
    row.append(controls);
    return row;
  }));
  if (!server.resources.length) list.textContent = "Sin recursos cargados.";
}

function renderManaged(server) {
  lastRuntime = server;
  summary(server, true);
  get("runtime-details").hidden = !server;
  get("runtime-actions").hidden = !server || !can("process");
  if (!server) {
    get("runtime-state").textContent = "El panel gestiona el directorio. Activa una configuración supervisada para controlar el proceso local.";
    return;
  }
  get("runtime-state").textContent = stateLabels[server.state] + (server.restart_pending ? " · reinicio en curso" : "");
  get("runtime-config").textContent = server.config + (server.world === "empty" ? " · Mundo vacío" : " · Demostración")
    + (server.world_capacity ? " · Capacidad del mundo " + server.world_capacity : "")
    + (server.demo_vehicles ? " · " + server.demo_vehicles + (server.demo_vehicles === 1 ? " vehículo" : " vehículos") : "")
    + (server.vehicle_persistence ? " · Persistencia SQLite" : "")
    + (server.entry ? " · Directorio: " + server.entry : "");
  get("runtime-pid").textContent = server.pid ? "PID " + server.pid + " · " + formatTime(server.started_at) : "—";
  get("runtime-players").textContent = server.players === null ? "—" : server.players + "/" + server.capacity;
  get("runtime-failure").hidden = !server.error;
  get("runtime-failure").textContent = (runtimeErrors[server.error] || "") +
    (server.error && server.exit_code !== null ? " Código de salida " + server.exit_code + "." : "");
  get("start-server").disabled = runtimeBusy || !["stopped", "failed"].includes(server.state);
  get("restart-server").disabled = runtimeBusy || server.state !== "running";
  get("stop-server").disabled = runtimeBusy || !["starting", "running"].includes(server.state);
  get("moderation").hidden = !server.invitations || !server.entry || !can("moderate");
  const list = server.allowlist || { enabled: false, players: [] };
  get("list-count").textContent = (list.enabled ? "Lista activa" : "Lista inactiva") + " · " + list.players.length;
  get("toggle-list").textContent = list.enabled ? "Desactivar lista" : "Activar lista";
  get("toggle-list").value = list.enabled ? "unrestrict" : "restrict";
  get("allowed-players").replaceChildren(...list.players.map(name => {
    const item = document.createElement("li");
    item.textContent = name;
    return item;
  }));
  const bans = server.bans || [];
  get("ban-count").textContent = "Suspensiones vigentes · " + bans.length;
  get("active-bans").replaceChildren(...bans.map(ban => {
    const item = document.createElement("li");
    item.textContent = ban.player + " · hasta " + formatTime(ban.expires);
    return item;
  }));
  get("invite-form").hidden = !server.invitations || !can("invite");
  get("invite-form").querySelector("button").disabled = runtimeBusy || server.state !== "running";
  get("command-form").hidden = !can("console") || server.state !== "running";
  get("configuration-form").querySelector("button").disabled = !configurationRevision ||
    !can("config") || !["failed", "stopped"].includes(server.state);
  get("backup-create").disabled = get("configuration-form").querySelector("button").disabled;
  get("backup-restore").disabled = get("backup-create").disabled || !get("backup-list").value;
  const alertForm = get("alert-form");
  alertForm.hidden = !can("config");
  if (alertForm.dataset.threshold !== String(server.threshold)) {
    alertForm.dataset.threshold = alertForm.elements.percent.value = String(server.threshold);
  }
  get("configuration").hidden = !can("config");
  get("schedule").hidden = !can("process") || server.state !== "running";
  get("restart-at").textContent = server.restart_at ? "Reinicio previsto el " + formatTime(server.restart_at) : "Sin reinicio previsto.";
  get("schedule-cancel").hidden = !server.restart_at;
  get("schedule-save").textContent = server.restart_at ? "Modificar hora" : "Programar";
  renderResources(server);
  const roster = get("roster");
  const signature = JSON.stringify([server.generation, server.roster, rights]);
  if (roster.dataset.signature !== signature) {
    roster.dataset.signature = signature;
    roster.replaceChildren(...server.roster.map((player) => {
      const row = document.createElement("p");
      row.className = "section-title";
      row.textContent = player.name + " · Sesión " + player.session;
      if (can("kick")) {
        row.append(button("Expulsar", "Expulsar a " + player.name, async (event) => {
          const control = event.currentTarget;
          if (!await confirmAction("Expulsar jugador", "Cerrar la sesión de " + player.name + ".", "Expulsar")) return;
          await run(control, async () => {
            await request("managed/kick", {generation: server.generation, session: player.session});
            await refresh(true);
          });
        }));
      }
      return row;
    }));
    if (!server.roster.length) roster.textContent = "Sin jugadores en la instancia.";
  }
  renderLog(server.logs);
}

let logLines = [];
get("log-query").oninput = () => renderLog(logLines);
function renderLog(lines) {
  logLines = lines;
  const term = get("log-query").value.trim().toLowerCase();
  lines = lines.filter(line => line.toLowerCase().includes(term));
  const log = get("runtime-log");
  const output = lines.join("\n") || (term ? "Sin coincidencias." : "Todavía no hay mensajes del proceso.");
  if (log.textContent !== output) {
    const follow = log.scrollHeight - log.scrollTop - log.clientHeight < 18;
    log.textContent = output;
    if (follow) log.scrollTop = log.scrollHeight;
  }
}

function refresh(afterWrite = false) {
  const session = csrf;
  if (!session) return Promise.resolve();
  if (!afterWrite && refreshing?.session === session) return refreshing.promise;
  const promise = Promise.all([request("overview"), request("managed")]).then(([overview, runtime]) => {
    if (session !== csrf || refreshing?.promise !== promise) return;
    servers = overview.servers;
    get("registered-count").textContent = servers.length;
    get("online-count").textContent = servers.filter((server) => server.online).length;
    get("players-count").textContent = servers.reduce((sum, server) => sum + (server.online ? server.players : 0), 0);
    get("directory-status").textContent = "Actualizado a las " + new Date().toLocaleTimeString("es");
    const choices = runtime.instances;
    if (!runtime.managed && selectedInstance) {
      selectedInstance = "";
      sessionStorage.removeItem("vimp-instance");
      location.reload();
      return;
    }
    if (choices.length) {
      selectedInstance = runtime.managed.entry;
      const selector = get("instance");
      if (!selector.options.length) selector.replaceChildren(...choices.map(key => new Option(key, key)));
      selector.value = selectedInstance;
    }
    get("instance-picker").hidden = choices.length <= 1;
    rights = runtime.rights;
    get("permissions").hidden = !can("roles");
    get("activity-section").hidden = !can("audit");
    get("add-server").hidden = !can("directory");
    if (can("roles") && !accessLoaded) loadAccess().catch((error) => message(error.message, true));
    renderServers();
    if (!can("audit")) resetAudit();
    else if (!auditQuery) renderAudit(overview.audit || []);
    renderActivity(overview.activity);
    renderManaged(runtime.managed);
  }).catch((error) => {
    if (refreshing?.promise !== promise) return;
    if (session === csrf) summary(lastRuntime, false);
    throw error;
  }).finally(() => {
    if (refreshing?.promise === promise) refreshing = null;
  });
  refreshing = { session, promise };
  return promise;
}

function openServer(server = null) {
  editing = server;
  const form = get("server-form");
  form.reset();
  get("server-form-error").hidden = true;
  get("server-dialog-title").textContent = server ? "Editar servidor" : "Registrar servidor";
  get("save-server").textContent = server ? "Guardar cambios" : "Registrar";
  form.elements.id.readOnly = Boolean(server);
  if (server) {
    for (const key of ["region", "language", "category"]) form.elements[key].value = server[key] || "";
    form.elements.tags.value = (server.tags || []).join(", ");
    for (const key of ["id", "name", "host", "port"]) form.elements[key].value = server[key];
    form.elements.listed.checked = server.listed;
  }
  get("server-dialog").showModal();
}

function confirmAction(title, description, label) {
  const dialog = get("confirm-dialog");
  get("confirm-title").textContent = title;
  get("confirm-description").textContent = description;
  get("confirm-action").textContent = label;
  dialog.returnValue = "cancel";
  if (selectedInstance) get("confirm-description").textContent += " Instancia · " + selectedInstance;
  dialog.showModal();
  return new Promise((resolve) =>
    dialog.addEventListener("close", () => resolve(dialog.returnValue === "confirm"), { once: true }));
}

function showSecret(title, description, value) {
  get("secret-title").textContent = title;
  get("secret-description").textContent = description;
  get("secret-value").value = value;
  get("secret-feedback").textContent = "";
  get("secret-dialog").showModal();
}

async function run(control, action) {
  message();
  control.disabled = true;
  try {
    await action();
  } catch (error) {
    message(error.message, true);
  } finally {
    control.disabled = false;
  }
}

function rotateToken(server, control) {
  run(control, async () => {
    if (!await confirmAction("Renovar token", "El agente de " + server.name + " deberá usar el nuevo token para anunciarse.", "Renovar")) return;
    const { token, revision } = await request("rotate", { id: server.id, revision: server.revision });
    // Rebind the row before the operator can close the dialog and act again.
    servers = servers.map(row => row.id === server.id && row.revision === server.revision
      ? {...row, revision, online: false, players: 0, last_seen: 0} : row);
    renderServers();
    showSecret("Token del agente", "Copia el token y actualiza la configuración del agente.", token);
    await refresh(true);
  });
}

function removeServer(server, control) {
  run(control, async () => {
    if (!await confirmAction("Retirar servidor", "Se quitará " + server.name + " del directorio y se revocará su token.", "Retirar")) return;
    await request("remove", { id: server.id, revision: server.revision });
    await refresh(true);
    message("Servidor retirado.");
  });
}

async function controlServer(action, control) {
  if (runtimeBusy) return;
  if (action !== "start" && !await confirmAction(action === "stop" ? "Detener servidor" : "Reiniciar servidor",
    "El servidor cerrará las conexiones activas de forma ordenada.", action === "stop" ? "Detener" : "Reiniciar")) return;
  runtimeBusy = true;
  control.disabled = true;
  try {
    const { managed } = await request("managed/action", { action });
    renderManaged(managed);
  } catch (error) {
    message(error.message, true);
  } finally {
    runtimeBusy = false;
    renderManaged(lastRuntime);
    await refresh(true).catch((error) => message(error.message, true));
  }
}

get("login-form").onsubmit = (event) => {
  event.preventDefault();
  const form = event.currentTarget;
  const data = Object.fromEntries(new FormData(form));
  form.elements.password.value = "";
  run(form.querySelector("button"), async () => showDashboard(await request("login", data)));
};

get("server-form").onsubmit = async (event) => {
  event.preventDefault();
  const form = event.currentTarget;
  const data = Object.fromEntries(new FormData(form));
  const save = get("save-server");
  save.disabled = true;
  get("server-form-error").hidden = true;
  data.port = Number(data.port);
  data.listed = form.elements.listed.checked;
  data.catalog = {
    language: data.language,
    category: data.category,
    region: data.region.toUpperCase(),
    tags: data.tags.trim() ? data.tags.split(",").map(tag => tag.trim().toLowerCase()) : []
  };
  for (const key of Object.keys(data.catalog)) delete data[key];
  if (editing) data.revision = editing.revision;
  try {
    const edited = Boolean(editing);
    const { token } = await request(edited ? "edit" : "enroll", data);
    get("server-dialog").close();
    if (token) showSecret("Token del agente", edited
      ? "La dirección cambió. Sustituye el token del agente para volver a publicar su estado."
      : "Cópialo para publicar el estado de este servidor.", token);
    message(edited ? "Cambios guardados." : "Servidor registrado.");
    await refresh(true).catch((error) => message(error.message, true));
  } catch (error) {
    get("server-form-error").textContent = error.message;
    get("server-form-error").hidden = false;
  } finally {
    save.disabled = false;
  }
};

async function changeList(button, name) {
  const action = button.value;
  const prompt = {
    allow: "Se añadirá a " + name + " a la lista de acceso.",
    disallow: "Se retirará a " + name + ". Si la lista está activa se cerrará su sesión.",
    restrict: "Se desconectará a quienes estén fuera de la lista. Si está vacía, nadie podrá entrar.",
    unrestrict: "Podrá entrar cualquier persona con invitación válida y sin suspensión.",
  }[action];
  if (!await confirmAction("Lista de acceso", prompt, button.textContent)) return;
  await run(button, async () => {
    await request("managed/moderate", { action, name });
    await refresh(true);
    message("Lista de acceso actualizada.");
  });
}
get("toggle-list").onclick = event => changeList(event.currentTarget);
get("list-form").onsubmit = event => {
  event.preventDefault();
  return changeList(event.submitter, new FormData(event.currentTarget).get("name"));
};

for (const action of ["ban", "unban"]) {
  get(action + "-form").onsubmit = async (event) => {
    event.preventDefault();
    const form = event.currentTarget;
    const fields = new FormData(form);
    const data = { action, name: fields.get("name") };
    const suspend = action === "ban";
    if (suspend) data.seconds = Number(fields.get("minutes")) * 60;
    const title = suspend ? "Suspender acceso" : "Restituir acceso";
    const prompt = suspend ? "Se cerrará la sesión de " + data.name + " y se bloqueará su acceso durante " +
      fields.get("minutes") + " minutos." : "Se levantará la suspensión de " + data.name + ".";
    if (!await confirmAction(title, prompt, title)) return;
    await run(form.querySelector("button"), async () => {
      const { expires } = await request("managed/moderate", data);
      await refresh(true);
      message(expires ? "Acceso suspendido hasta " + new Date(expires * 1000).toLocaleString() :
        "Suspensión retirada.");
    });
  };
}

let accessLoaded = false;
const labels = {
  viewer: "Consulta", moderator: "Moderación", operator: "Operación", admin: "Administración",
  process: "Procesos y reinicios", resources: "Recursos", directory: "Directorio", logs: "Registro",
  config: "Configuración", audit: "Auditoría", console: "Consola", kick: "Expulsiones",
  invite: "Invitaciones", moderate: "Control de acceso",
};
async function loadAccess() {
  const session = csrf;
  const data = await request("permissions");
  if (session !== csrf || !can("roles")) return;
  accessLoaded = true;
  const select = get("access-name");
  const previous = select.value;
  const people = data.operators.filter((op) => op.name !== get("operator").textContent);
  select.replaceChildren(...people.map((op) => new Option(op.name, op.name)));
  if (people.some((op) => op.name === previous)) select.value = previous;
  get("access-role").replaceChildren(...data.roles.map((role) => new Option(labels[role], role)));
  get("assign-role").disabled = !people.length;
  function change(control, values) {
    run(control, async () => {
      const form = get("permissions");
      const controls = Array.from(form.querySelectorAll("select, button"));
      for (const input of controls) input.disabled = true;
      try {
        await request("permissions", {name: select.value, ...values});
        await loadAccess();
        message("Permisos actualizados.");
      } finally {
        for (const input of controls) input.disabled = false;
        get("assign-role").disabled = select.options.length === 0;
      }
    });
  }
  get("assign-role").onclick = (event) => change(event.currentTarget, {role: get("access-role").value});
  select.onchange = () => {
    const person = people.find((op) => op.name === select.value);
    if (!person) {
      get("access-rules").textContent = "No hay otros operadores.";
      return;
    }
    get("access-role").value = person.role;
    get("access-rules").replaceChildren(...data.capabilities.map((capability) => {
      const enabled = person.rights.includes(capability);
      const name = (enabled ? "Revocar " : "Conceder ") + labels[capability];
      const control = button(name, name, () => change(control, {capability, allowed: !enabled}));
      control.dataset.grant = capability;
      return control;
    }));
  };
  select.onchange();
}

let configurationRevision = "";
get("alert-form").onsubmit = event => {
  event.preventDefault();
  const form = event.currentTarget;
  run(form.querySelector("button"), async () => {
    const data = await request("managed/threshold", {percent: Number(form.elements.percent.value)});
    renderManaged(data.managed);
    message("Umbral guardado.");
  });
};
async function readConfiguration() {
  configurationRevision = "";
  const form = get("configuration-form");
  form.querySelector("button").disabled = true;
  const data = await request("managed/config");
  get("backup-list").replaceChildren(...data.backups.map(copy =>
    new Option(formatTime(copy.time) + " · " + copy.id.slice(0, 12), copy.id)));
  configurationRevision = data.revision;
  for (const [key, value] of Object.entries(data.values)) form.elements[key].value = value;
  renderManaged(lastRuntime);
}
for (const action of ["create", "restore"]) {
  get("backup-" + action).onclick = (event) => run(event.currentTarget, async () => {
    const data = {action, revision: configurationRevision};
    if (action === "restore") {
      data.id = get("backup-list").value;
      if (!await confirmAction("Restaurar configuración",
        "Se aplicará la copia " + data.id.slice(0, 12) + " tras validar su contenido.", "Restaurar")) return;
    }
    const result = await request("managed/backup", data);
    await readConfiguration();
    get("backup-list").value = result.id;
    message(action === "create" ? "Copia verificada." : "Configuración restaurada y validada.");
  });
}
get("configuration").ontoggle = (event) => {
  if (event.currentTarget.open) readConfiguration().catch((error) => message(error.message, true));
};
get("configuration-form").onsubmit = (event) => {
  event.preventDefault();
  const form = event.currentTarget;
  run(form.querySelector("button"), async () => {
    const values = Object.fromEntries(new FormData(form));
    for (const key of ["maxPlayers", "tickRate", "snapshotRateHz"]) values[key] = Number(values[key]);
    const saved = await request("managed/config", {revision: configurationRevision, values});
    configurationRevision = saved.revision;
    message("Configuración validada y guardada.");
  });
};

function scheduleRestart(control, seconds) {
  run(control, async () => {
    const result = await request("managed/schedule", {generation: lastRuntime.generation, seconds});
    renderManaged(result.managed);
    message(seconds ? "Reinicio programado." : "Programación cancelada.");
  });
}
get("schedule-form").onsubmit = (event) => {
  event.preventDefault();
  scheduleRestart(get("schedule-save"), Number(event.currentTarget.elements.seconds.value));
};
get("schedule-cancel").onclick = (event) => scheduleRestart(event.currentTarget, 0);

get("command-form").onsubmit = (event) => {
  event.preventDefault();
  const form = event.currentTarget;
  const data = Object.fromEntries(new FormData(form));
  data.generation = lastRuntime.generation;
  run(form.querySelector("button"), async () => {
    const result = await request("managed/command", data);
    form.elements.argument.value = "";
    message("Orden " + result.sequence + " en cola. Comprueba el resultado en el registro.");
  });
};

let readingLog = false;
setInterval(async () => {
  if (document.hidden || !csrf || readingLog || lastRuntime?.state !== "running") return;
  const session = csrf;
  readingLog = true;
  try {
    const {managed} = await request("managed");
    if (session === csrf && managed && managed.generation === lastRuntime?.generation) renderLog(managed.logs);
  } catch {
    if (session === csrf) summary(lastRuntime, false);
  } finally {
    readingLog = false;
  }
}, 1000);

get("invite-form").onsubmit = (event) => {
  event.preventDefault();
  const data = Object.fromEntries(new FormData(event.currentTarget));
  data.seconds = Number(data.seconds);
  run(event.currentTarget.querySelector("button"), async () => {
    const { token } = await request("managed/invite", data);
    showSecret("Invitación para " + data.name, "Válida durante " + data.seconds + " segundos para un solo acceso.", token);
    await refresh(true);
  });
};

get("copy-secret").onclick = async () => {
  const code = get("secret-value");
  try {
    await navigator.clipboard.writeText(code.value);
    get("secret-feedback").textContent = "Código copiado.";
  } catch {
    code.focus();
    code.select();
    get("secret-feedback").textContent = "Usa Ctrl+C para copiar el código seleccionado.";
  }
};

get("secret-dialog").addEventListener("close", () => { get("secret-value").value = ""; });
get("search").oninput = renderServers;
get("filter").onchange = renderServers;
get("add-server").onclick = () => openServer();
get("cancel-edit").onclick = () => get("server-dialog").close();
get("refresh").onclick = (event) => run(event.currentTarget, refresh);
for (const action of ["start", "restart", "stop"]) {
  get(action + "-server").onclick = (event) => controlServer(action, event.currentTarget);
}
get("logout").onclick = (event) => run(event.currentTarget, async () => {
  await request("logout", {});
  showLogin();
});

setInterval(() => {
  if (!document.hidden && csrf) refresh().catch(() => {
    get("directory-status").textContent = "No se pudo actualizar. Se muestran los últimos datos recibidos.";
  });
}, 5000);
request("session").then(showDashboard, showLogin).catch((error) => message(error.message, true));
// ROCLIC
