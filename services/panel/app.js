// ROCLIC
"use strict";

const element = (id) => document.getElementById(id);
let csrf = "";

const errorMessages = {
  invalid_credentials: "Las credenciales no son válidas.",
  login_required: "Inicia sesión para administrar el directorio.",
  invalid_data: "Revisa los datos y comprueba que el identificador o la dirección estén libres.",
  rate_limited: "Demasiados intentos. Vuelve a intentarlo en un minuto.",
  not_found: "La entrada ya no existe.",
};

function notice(message = "") {
  element("notice").textContent = message;
  element("notice").hidden = !message;
}

async function request(path, data) {
  const options = data === undefined ? {} : {
    method: "POST",
    headers: { "Content-Type": "application/json", "X-VIMP-CSRF": csrf },
    body: JSON.stringify(data),
  };
  const response = await fetch("/v1/admin/" + path, options);
  const result = response.status === 204 ? {} : await response.json();
  if (!response.ok) {
    if (result.error === "login_required") showLogin();
    throw new Error(errorMessages[result.error] || "La operación no se pudo completar.");
  }
  return result;
}

function showLogin() {
  csrf = "";
  element("login").hidden = false;
  element("dashboard").hidden = true;
  element("account").hidden = true;
  element("token").value = "";
  element("new-token").hidden = true;
  element("servers").replaceChildren();
}

async function showDashboard(session) {
  csrf = session.csrf;
  element("operator").textContent = session.name;
  element("login").hidden = true;
  element("dashboard").hidden = false;
  element("account").hidden = false;
  await refresh();
}

// ROCLIC
async function refresh() {
  const { servers } = await request("servers");
  const rows = servers.map((server) => {
    const row = document.createElement("tr");
    for (const text of [server.name, `${server.host}:${server.port}`,
      server.online ? "En línea" : "Sin conexión",
      server.online ? `${server.players}/${server.capacity}` : "—"]) {
      row.insertCell().textContent = text;
    }
    row.cells[2].className = server.online ? "online" : "offline";
    const remove = document.createElement("button");
    remove.type = "button";
    remove.className = "secondary";
    remove.textContent = "Retirar";
    remove.setAttribute("aria-label", `Retirar ${server.name}`);
    remove.onclick = () => {
      if (!window.confirm(`¿Retirar ${server.name} y revocar su token?`)) return;
      run(remove, async () => {
        await request("remove", { id: server.id });
        await refresh();
        notice("Servidor retirado del directorio.");
      });
    };
    row.insertCell().append(remove);
    return row;
  });
  element("servers").replaceChildren(...rows);
  element("table").hidden = rows.length === 0;
  element("empty").hidden = rows.length > 0;
}

async function run(control, action) {
  notice();
  control.disabled = true;
  try {
    await action();
  } catch (error) {
    notice(error.message);
  } finally {
    control.disabled = false;
  }
}

element("login-form").onsubmit = (event) => {
  event.preventDefault();
  const form = event.currentTarget;
  const data = Object.fromEntries(new FormData(form));
  form.elements.password.value = "";
  run(event.submitter, async () => showDashboard(await request("login", data)));
};

element("enroll-form").onsubmit = (event) => {
  event.preventDefault();
  const form = event.currentTarget;
  const data = Object.fromEntries(new FormData(form));
  data.port = Number(data.port);
  run(event.submitter, async () => {
    const { token } = await request("enroll", data);
    form.reset();
    element("token").value = token;
    element("new-token").hidden = false;
    await refresh();
    notice("Servidor registrado. Conecta su agente para anunciarlo.");
  });
};

element("refresh").onclick = (event) => run(event.currentTarget, refresh);
element("logout").onclick = (event) => run(event.currentTarget, async () => {
  await request("logout", {});
  showLogin();
});

request("session").then(showDashboard).catch(showLogin);
// ROCLIC
