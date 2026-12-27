// ROCLIC
"use strict";
// ROCLIC
const vimpAPI = [
  {
    "name": "world.spawn_object",
    "params": [
      "x:number",
      "y:number",
      "z:number"
    ],
    "returns": "integer?",
    "side": "servidor",
    "call": "world.spawn_object(x, y, z)",
    "description": "Crea un objeto propio y devuelve su identificador",
    "example": "world.spawn_object(0, 0, 1)"
  },
  {
    "name": "world.spawn_vehicle",
    "params": [
      "x:number",
      "y:number",
      "z:number"
    ],
    "returns": "integer?",
    "side": "servidor",
    "call": "world.spawn_vehicle(x, y, z)",
    "description": "Crea un vehículo propio",
    "example": "world.spawn_vehicle(1, 0, 1)"
  },
  {
    "name": "world.owner",
    "params": [
      "handle:integer"
    ],
    "returns": "string?",
    "side": "servidor",
    "call": "world.owner(handle)",
    "description": "Consulta la sesión propietaria",
    "example": "world.owner(1)"
  },
  {
    "name": "world.exists",
    "params": [
      "handle:integer"
    ],
    "returns": "boolean",
    "side": "servidor",
    "call": "world.exists(handle)",
    "description": "Comprueba la existencia del objeto",
    "example": "world.exists(1)"
  },
  {
    "name": "world.get_position",
    "params": [
      "handle:integer"
    ],
    "returns": "number?,number?,number?",
    "side": "servidor",
    "call": "world.get_position(handle)",
    "description": "Devuelve coordenadas x, y, z",
    "example": "world.get_position(1)"
  },
  {
    "name": "world.set_position",
    "params": [
      "handle:integer",
      "x:number",
      "y:number",
      "z:number"
    ],
    "returns": "boolean",
    "side": "servidor",
    "call": "world.set_position(handle, x, y, z)",
    "description": "Mueve un objeto propio",
    "example": "world.set_position(1, 0, 1, 2)"
  },
  {
    "name": "world.remove",
    "params": [
      "handle:integer"
    ],
    "returns": "boolean",
    "side": "servidor",
    "call": "world.remove(handle)",
    "description": "Retira la entidad propia",
    "example": "world.remove(1)"
  },
  {
    "name": "native.call",
    "params": [
      "id:integer",
      "major:integer",
      "minor:integer",
      "...:VimpValue"
    ],
    "returns": "VimpValue?,string?",
    "side": "ambos",
    "call": "native.call(id, major, minor, ...)",
    "description": "Invoca una función versionada y devuelve valor o error",
    "example": "native.call(2, 1, 1, 3, 4)"
  },
  {
    "name": "records.pack",
    "params": [
      "...:string|integer"
    ],
    "returns": "string?",
    "side": "ambos",
    "call": "records.pack(...)",
    "description": "Codifica hasta 24 campos en 128 bytes",
    "example": "records.pack(\"item\", 1)"
  },
  {
    "name": "records.unpack",
    "params": [
      "bytes:string"
    ],
    "returns": "string|integer...",
    "side": "ambos",
    "call": "records.unpack(bytes)",
    "description": "Recupera los campos o devuelve cero resultados",
    "example": "records.unpack(records.pack(\"item\", 1))"
  },
  {
    "name": "players.count",
    "params": [],
    "returns": "integer",
    "side": "ambos",
    "call": "players.count()",
    "description": "Cuenta las sesiones disponibles",
    "example": "players.count()"
  },
  {
    "name": "players.get",
    "params": [
      "index:integer"
    ],
    "returns": "string?,string?",
    "side": "ambos",
    "call": "players.get(index)",
    "description": "Busca identificador y nombre desde el índice 1",
    "example": "players.get(1)"
  },
  {
    "name": "players.name",
    "params": [
      "peer:string"
    ],
    "returns": "string?",
    "side": "ambos",
    "call": "players.name(peer)",
    "description": "Lee el nombre de una sesión",
    "example": "players.name(\"1\")"
  },
  {
    "name": "players.account",
    "params": [
      "peer:string"
    ],
    "returns": "integer?",
    "side": "servidor",
    "call": "players.account(peer)",
    "description": "Con permiso accounts devuelve el identificador vinculado por el servidor o nil si no hay cuenta verificada",
    "example": "players.account(\"1\")"
  },
  {
    "name": "players.ping",
    "params": [
      "peer:string"
    ],
    "returns": "number?",
    "side": "ambos",
    "call": "players.ping(peer)",
    "description": "Consulta el tiempo de ida y vuelta en ms",
    "example": "players.ping(\"1\")"
  },
  {
    "name": "files.read",
    "params": [
      "name:string"
    ],
    "returns": "string?",
    "side": "ambos",
    "call": "files.read(name)",
    "description": "Lee un archivo declarado en el manifiesto",
    "example": "files.read(\"menu.txt\")"
  },
  {
    "name": "console.info",
    "params": [
      "message:string"
    ],
    "returns": "boolean",
    "side": "ambos",
    "call": "console.info(message)",
    "description": "Escribe en el registro dentro de la cuota",
    "example": "console.info(\"ready\")"
  },
  {
    "name": "settings.number",
    "params": [
      "key:string"
    ],
    "returns": "number?",
    "side": "ambos",
    "call": "settings.number(key)",
    "description": "Lee un ajuste numérico",
    "example": "settings.number(\"speed\")"
  },
  {
    "name": "settings.flag",
    "params": [
      "key:string"
    ],
    "returns": "boolean?",
    "side": "ambos",
    "call": "settings.flag(key)",
    "description": "Lee un ajuste lógico",
    "example": "settings.flag(\"active\")"
  },
  {
    "name": "settings.text",
    "params": [
      "key:string"
    ],
    "returns": "string?",
    "side": "ambos",
    "call": "settings.text(key)",
    "description": "Lee un ajuste de texto",
    "example": "settings.text(\"title\")"
  },
  {
    "name": "threads.create",
    "params": [
      "callback:function"
    ],
    "returns": "integer?",
    "side": "ambos",
    "call": "threads.create(callback)",
    "description": "Crea una tarea cooperativa",
    "example": "threads.create(function() threads.wait(0) end)"
  },
  {
    "name": "threads.wait",
    "params": [
      "seconds:number"
    ],
    "returns": "void",
    "side": "ambos",
    "call": "threads.wait(seconds)",
    "description": "Suspende la tarea actual entre 0 y 60 segundos",
    "example": "threads.wait(0.1)"
  },
  {
    "name": "threads.cancel",
    "params": [
      "id:integer"
    ],
    "returns": "boolean",
    "side": "ambos",
    "call": "threads.cancel(id)",
    "description": "Cancela la tarea indicada",
    "example": "threads.cancel(1)"
  },
  {
    "name": "timers.now",
    "params": [],
    "returns": "number",
    "side": "ambos",
    "call": "timers.now()",
    "description": "Devuelve el reloj simulado en segundos",
    "example": "timers.now()"
  },
  {
    "name": "timers.after",
    "params": [
      "seconds:number",
      "callback:function"
    ],
    "returns": "integer?",
    "side": "ambos",
    "call": "timers.after(seconds, callback)",
    "description": "Programa una función y devuelve el identificador",
    "example": "timers.after(1, function() console.info(\"timer\") end)"
  },
  {
    "name": "timers.cancel",
    "params": [
      "id:integer"
    ],
    "returns": "boolean",
    "side": "ambos",
    "call": "timers.cancel(id)",
    "description": "Cancela un temporizador pendiente",
    "example": "timers.cancel(1)"
  },
  {
    "name": "events.add",
    "params": [
      "name:string",
      "handler:function"
    ],
    "returns": "integer?",
    "side": "ambos",
    "call": "events.add(name, handler)",
    "description": "Registra una función para el evento",
    "example": "events.add(\"ready\", function() end)"
  },
  {
    "name": "events.remove",
    "params": [
      "id:integer"
    ],
    "returns": "boolean",
    "side": "ambos",
    "call": "events.remove(id)",
    "description": "Retira un manejador",
    "example": "events.remove(1)"
  },
  {
    "name": "events.trigger",
    "params": [
      "name:string",
      "value:VimpValue"
    ],
    "returns": "boolean",
    "side": "ambos",
    "call": "events.trigger(name, value)",
    "description": "Encola un evento local",
    "example": "events.trigger(\"ready\", true)"
  },
  {
    "name": "events.emit",
    "params": [
      "target:string",
      "name:string",
      "value:VimpValue"
    ],
    "returns": "boolean",
    "side": "ambos",
    "call": "events.emit(target, name, value)",
    "description": "Envía un evento a una dependencia",
    "example": "events.emit(\"base\", \"ready\", true)"
  },
  {
    "name": "commands.listen",
    "params": [
      "name:string"
    ],
    "returns": "boolean",
    "side": "ambos",
    "call": "commands.listen(name)",
    "description": "Declara una orden local",
    "example": "commands.listen(\"ping\")"
  },
  {
    "name": "commands.printable",
    "params": [
      "value:VimpValue"
    ],
    "returns": "boolean",
    "side": "ambos",
    "call": "commands.printable(value)",
    "description": "Comprueba texto ASCII imprimible no vacío dentro del límite de un evento",
    "example": "commands.printable(\"select 1\")"
  },
  {
    "name": "commands.arguments",
    "params": [
      "text:string"
    ],
    "returns": "string[]",
    "side": "ambos",
    "call": "commands.arguments(text)",
    "description": "Separa palabras del argumento",
    "example": "commands.arguments(\"a b\")"
  },
  {
    "name": "commands.run",
    "params": [
      "name:string",
      "text:string"
    ],
    "returns": "boolean",
    "side": "ambos",
    "call": "commands.run(name, text)",
    "description": "Encola una orden registrada",
    "example": "commands.run(\"ping\", \"hello\")"
  },
  {
    "name": "callbacks.call",
    "params": [
      "target:string",
      "name:string",
      "value:VimpValue",
      "handler:function"
    ],
    "returns": "boolean",
    "side": "ambos",
    "call": "callbacks.call(target, name, value, handler)",
    "description": "Solicita un export y recibe origen, estado y valor",
    "example": "callbacks.call(\"base\", \"score\", 1, function(source, status, value) end)"
  },
  {
    "name": "exports.provide",
    "params": [
      "name:string"
    ],
    "returns": "boolean",
    "side": "ambos",
    "call": "exports.provide(name)",
    "description": "Publica una operación atendida por on_export",
    "example": "exports.provide(\"score\")"
  },
  {
    "name": "exports.declare",
    "params": [
      "name:string",
      "fn:function"
    ],
    "returns": "void",
    "side": "ambos",
    "call": "exports.declare(name, fn)",
    "description": "Valida fn y registra el nombre. on_export debe llamar a la función",
    "example": "local function score() return 1 end\nexports.declare(\"score\", score)\nfunction on_export(sender, name, value)\n    if name == \"score\" then return score() end\nend"
  },
  {
    "name": "exports.call",
    "params": [
      "target:string",
      "name:string",
      "value:VimpValue"
    ],
    "returns": "boolean",
    "side": "ambos",
    "call": "exports.call(target, name, value)",
    "description": "Solicita un export de una dependencia",
    "example": "exports.call(\"base\", \"score\", 1)"
  },
  {
    "name": "storage.get",
    "params": [
      "key:string"
    ],
    "returns": "string?",
    "side": "servidor",
    "call": "storage.get(key)",
    "description": "Solicita una lectura y devuelve el identificador de petición",
    "example": "storage.get(\"score\")"
  },
  {
    "name": "storage.put",
    "params": [
      "key:string",
      "value:VimpValue"
    ],
    "returns": "string?",
    "side": "servidor",
    "call": "storage.put(key, value)",
    "description": "Solicita una escritura y devuelve el identificador de petición",
    "example": "storage.put(\"score\", 1)"
  },
  {
    "name": "storage.commit_checked",
    "params": [
      "changes:table"
    ],
    "returns": "string?",
    "side": "servidor",
    "call": "storage.commit_checked(changes)",
    "description": "Valida hasta seis registros de texto y confirma el lote o devuelve conflict sin escribir",
    "example": "storage.commit_checked({{key=\"wallet\", before=false, after=\"initial\"}})"
  },
  {
    "name": "storage.put_pair",
    "params": [
      "first:string",
      "a:VimpValue",
      "second:string",
      "b:VimpValue"
    ],
    "returns": "string?",
    "side": "servidor",
    "call": "storage.put_pair(first, a, second, b)",
    "description": "Encola dos escrituras atómicas del recurso y devuelve un solo identificador",
    "example": "storage.put_pair(\"left\", 1, \"right\", 2)"
  },
  {
    "name": "storage.erase",
    "params": [
      "key:string"
    ],
    "returns": "string?",
    "side": "servidor",
    "call": "storage.erase(key)",
    "description": "Solicita borrar una clave y devuelve el identificador de petición",
    "example": "storage.erase(\"score\")"
  },
  {
    "name": "state.get",
    "params": [
      "key:string"
    ],
    "returns": "VimpValue?",
    "side": "ambos",
    "call": "state.get(key)",
    "description": "Lee el estado local del recurso",
    "example": "state.get(\"mode\")"
  },
  {
    "name": "state.set",
    "params": [
      "key:string",
      "value:VimpValue"
    ],
    "returns": "boolean",
    "side": "servidor",
    "call": "state.set(key, value)",
    "description": "Publica el valor para las sesiones suscritas",
    "example": "state.set(\"mode\", \"day\")"
  },
  {
    "name": "state.subscribe",
    "params": [
      "peer:string",
      "key:string"
    ],
    "returns": "boolean",
    "side": "servidor",
    "call": "state.subscribe(peer, key)",
    "description": "Suscribe a una sesión al estado",
    "example": "state.subscribe(\"1\", \"mode\")"
  },
  {
    "name": "state.unsubscribe",
    "params": [
      "peer:string",
      "key:string"
    ],
    "returns": "boolean",
    "side": "servidor",
    "call": "state.unsubscribe(peer, key)",
    "description": "Retira la suscripción de una sesión",
    "example": "state.unsubscribe(\"1\", \"mode\")"
  },
  {
    "name": "state.view",
    "params": [
      "read:function",
      "write:function"
    ],
    "returns": "table",
    "side": "ambos",
    "call": "state.view(read, write)",
    "description": "Crea una vista con métodos de lectura y escritura",
    "example": "state.view(function() return 1 end, function() end)"
  },
  {
    "name": "net.listen",
    "params": [
      "topic:string"
    ],
    "returns": "boolean",
    "side": "ambos",
    "call": "net.listen(topic)",
    "description": "Registra un tema entrante",
    "example": "net.listen(\"hello\")"
  },
  {
    "name": "net.send",
    "params": [
      "peer:string",
      "topic:string",
      "value:VimpValue"
    ],
    "returns": "boolean",
    "side": "ambos",
    "call": "net.send(peer, topic, value)",
    "description": "Envía un valor al destino autorizado",
    "example": "net.send(\"0\", \"hello\", true)"
  },
  {
    "name": "nui.listen",
    "params": [
      "topic:string"
    ],
    "returns": "boolean",
    "side": "cliente con interfaz",
    "call": "nui.listen(topic)",
    "description": "Registra un tema de interfaz",
    "example": "nui.listen(\"menu\")"
  },
  {
    "name": "nui.send",
    "params": [
      "topic:string",
      "value:VimpValue"
    ],
    "returns": "boolean",
    "side": "cliente con interfaz",
    "call": "nui.send(topic, value)",
    "description": "Añade un mensaje a la respuesta de interfaz",
    "example": "nui.send(\"menu\", true)"
  },
  {
    "name": "on_start",
    "params": [],
    "returns": "void",
    "side": "ambos",
    "call": "on_start()",
    "description": "Se ejecuta al cargar el recurso",
    "example": "function on_start() end"
  },
  {
    "name": "on_tick",
    "params": [
      "dt:number"
    ],
    "returns": "void",
    "side": "ambos",
    "call": "on_tick(dt)",
    "description": "Recibe el tiempo transcurrido en segundos",
    "example": "function on_tick(dt) end"
  },
  {
    "name": "on_players_changed",
    "params": [
      "count:integer"
    ],
    "returns": "void",
    "side": "ambos",
    "call": "on_players_changed(count)",
    "description": "Recibe el tamaño de la lista actual",
    "example": "function on_players_changed(count) end"
  },
  {
    "name": "on_player_joined",
    "params": [
      "peer:string",
      "name:string"
    ],
    "returns": "void",
    "side": "ambos",
    "call": "on_player_joined(peer, name)",
    "description": "Notifica la entrada de una sesión",
    "example": "function on_player_joined(peer, name) end"
  },
  {
    "name": "on_player_left",
    "params": [
      "peer:string",
      "name:string"
    ],
    "returns": "void",
    "side": "ambos",
    "call": "on_player_left(peer, name)",
    "description": "Notifica la salida de una sesión",
    "example": "function on_player_left(peer, name) end"
  },
  {
    "name": "on_command",
    "params": [
      "name:string",
      "text:string"
    ],
    "returns": "void",
    "side": "ambos",
    "call": "on_command(name, text)",
    "description": "Atiende una orden registrada",
    "example": "function on_command(name, text) end"
  },
  {
    "name": "on_resource_event",
    "params": [
      "sender:string",
      "topic:string",
      "value:VimpValue"
    ],
    "returns": "void",
    "side": "ambos",
    "call": "on_resource_event(sender, topic, value)",
    "description": "Atiende un evento de recurso",
    "example": "function on_resource_event(sender, topic, value) end"
  },
  {
    "name": "on_network_event",
    "params": [
      "peer:string",
      "topic:string",
      "value:VimpValue"
    ],
    "returns": "void",
    "side": "ambos",
    "call": "on_network_event(peer, topic, value)",
    "description": "Atiende un evento autorizado de red",
    "example": "function on_network_event(peer, topic, value) end"
  },
  {
    "name": "on_export",
    "params": [
      "sender:string",
      "name:string",
      "value:VimpValue"
    ],
    "returns": "VimpValue?",
    "side": "ambos",
    "call": "on_export(sender, name, value)",
    "description": "Procesa una llamada de export",
    "example": "function on_export(sender, name, value) end"
  },
  {
    "name": "on_export_result",
    "params": [
      "sender:string",
      "name:string",
      "value:VimpValue?"
    ],
    "returns": "void",
    "side": "ambos",
    "call": "on_export_result(sender, name, value)",
    "description": "Recibe la respuesta de un export",
    "example": "function on_export_result(sender, name, value) end"
  },
  {
    "name": "on_storage_result",
    "params": [
      "id:string",
      "status:string",
      "value:VimpValue?",
      "diagnostic:string?"
    ],
    "returns": "void",
    "side": "servidor",
    "call": "on_storage_result(id, status, value, diagnostic)",
    "description": "Recibe el resultado de persistencia",
    "example": "function on_storage_result(id, status, value, diagnostic) end"
  },
  {
    "name": "on_nui_message",
    "params": [
      "owner:string",
      "topic:string",
      "value:VimpValue"
    ],
    "returns": "VimpValue?",
    "side": "cliente con interfaz",
    "call": "on_nui_message(owner, topic, value)",
    "description": "Responde a la interfaz",
    "example": "function on_nui_message(owner, topic, value) end"
  }
];
// ROCLIC
