# Referencia Lua · VIMP 0.1.11 Alpha

Generada con `python scripts/lua_reference.py --tool ruta_al_ejecutable`. Añade `--check` para comparar con los archivos publicados.

`VimpValue` admite texto, número finito o booleano. El signo ? admite nil. Los tiempos se expresan en segundos salvo indicación expresa. Las funciones que devuelven booleano pueden rechazar la operación. Las capacidades world, storage, files, network y accounts dependen del manifiesto y del anfitrión. El destino de red 0 identifica al servidor desde el cliente. Los ejemplos son fragmentos y requieren su contexto, claves, sesiones y dependencias.

### `world.spawn_object` · servidor

Crea un objeto propio y devuelve su identificador.

`world.spawn_object(x:number, y:number, z:number) → integer?`

```lua
world.spawn_object(0, 0, 1)
```

### `world.spawn_vehicle` · servidor

Crea un vehículo propio.

`world.spawn_vehicle(x:number, y:number, z:number) → integer?`

```lua
world.spawn_vehicle(1, 0, 1)
```

### `world.owner` · servidor

Consulta la sesión propietaria.

`world.owner(handle:integer) → string?`

```lua
world.owner(1)
```

### `world.exists` · servidor

Comprueba la existencia del objeto.

`world.exists(handle:integer) → boolean`

```lua
world.exists(1)
```

### `world.get_position` · servidor

Devuelve coordenadas x, y, z.

`world.get_position(handle:integer) → number?,number?,number?`

```lua
world.get_position(1)
```

### `world.set_position` · servidor

Mueve un objeto propio.

`world.set_position(handle:integer, x:number, y:number, z:number) → boolean`

```lua
world.set_position(1, 0, 1, 2)
```

### `world.remove` · servidor

Retira la entidad propia.

`world.remove(handle:integer) → boolean`

```lua
world.remove(1)
```

### `native.call` · ambos

Invoca una función versionada y devuelve valor o error.

`native.call(id:integer, major:integer, minor:integer, ...:VimpValue) → VimpValue?,string?`

```lua
native.call(2, 1, 1, 3, 4)
```

### `records.pack` · ambos

Codifica hasta 24 campos en 128 bytes.

`records.pack(...:string|integer) → string?`

```lua
records.pack("item", 1)
```

### `records.unpack` · ambos

Recupera los campos o devuelve cero resultados.

`records.unpack(bytes:string) → string|integer...`

```lua
records.unpack(records.pack("item", 1))
```

### `players.count` · ambos

Cuenta las sesiones disponibles.

`players.count() → integer`

```lua
players.count()
```

### `players.get` · ambos

Busca identificador y nombre desde el índice 1.

`players.get(index:integer) → string?,string?`

```lua
players.get(1)
```

### `players.name` · ambos

Lee el nombre de una sesión.

`players.name(peer:string) → string?`

```lua
players.name("1")
```

### `players.account` · servidor

Con permiso accounts devuelve el identificador vinculado por el servidor o nil si no hay cuenta verificada.

`players.account(peer:string) → integer?`

```lua
players.account("1")
```

### `players.ping` · ambos

Consulta el tiempo de ida y vuelta en ms.

`players.ping(peer:string) → number?`

```lua
players.ping("1")
```

### `files.read` · ambos

Lee un archivo declarado en el manifiesto.

`files.read(name:string) → string?`

```lua
files.read("menu.txt")
```

### `console.info` · ambos

Escribe en el registro dentro de la cuota.

`console.info(message:string) → boolean`

```lua
console.info("ready")
```

### `settings.number` · ambos

Lee un ajuste numérico.

`settings.number(key:string) → number?`

```lua
settings.number("speed")
```

### `settings.flag` · ambos

Lee un ajuste lógico.

`settings.flag(key:string) → boolean?`

```lua
settings.flag("active")
```

### `settings.text` · ambos

Lee un ajuste de texto.

`settings.text(key:string) → string?`

```lua
settings.text("title")
```

### `threads.create` · ambos

Crea una tarea cooperativa.

`threads.create(callback:function) → integer?`

```lua
threads.create(function() threads.wait(0) end)
```

### `threads.wait` · ambos

Suspende la tarea actual entre 0 y 60 segundos.

`threads.wait(seconds:number) → void`

```lua
threads.wait(0.1)
```

### `threads.cancel` · ambos

Cancela la tarea indicada.

`threads.cancel(id:integer) → boolean`

```lua
threads.cancel(1)
```

### `timers.now` · ambos

Devuelve el reloj simulado en segundos.

`timers.now() → number`

```lua
timers.now()
```

### `timers.after` · ambos

Programa una función y devuelve el identificador.

`timers.after(seconds:number, callback:function) → integer?`

```lua
timers.after(1, function() console.info("timer") end)
```

### `timers.cancel` · ambos

Cancela un temporizador pendiente.

`timers.cancel(id:integer) → boolean`

```lua
timers.cancel(1)
```

### `events.add` · ambos

Registra una función para el evento.

`events.add(name:string, handler:function) → integer?`

```lua
events.add("ready", function() end)
```

### `events.remove` · ambos

Retira un manejador.

`events.remove(id:integer) → boolean`

```lua
events.remove(1)
```

### `events.trigger` · ambos

Encola un evento local.

`events.trigger(name:string, value:VimpValue) → boolean`

```lua
events.trigger("ready", true)
```

### `events.emit` · ambos

Envía un evento a una dependencia.

`events.emit(target:string, name:string, value:VimpValue) → boolean`

```lua
events.emit("base", "ready", true)
```

### `commands.listen` · ambos

Declara una orden local.

`commands.listen(name:string) → boolean`

```lua
commands.listen("ping")
```

### `commands.printable` · ambos

Comprueba texto ASCII imprimible no vacío dentro del límite de un evento.

`commands.printable(value:VimpValue) → boolean`

```lua
commands.printable("select 1")
```

### `commands.arguments` · ambos

Separa palabras del argumento.

`commands.arguments(text:string) → string[]`

```lua
commands.arguments("a b")
```

### `commands.run` · ambos

Encola una orden registrada.

`commands.run(name:string, text:string) → boolean`

```lua
commands.run("ping", "hello")
```

### `callbacks.call` · ambos

Solicita un export y recibe origen, estado y valor.

`callbacks.call(target:string, name:string, value:VimpValue, handler:function) → boolean`

```lua
callbacks.call("base", "score", 1, function(source, status, value) end)
```

### `exports.provide` · ambos

Publica una operación atendida por on_export.

`exports.provide(name:string) → boolean`

```lua
exports.provide("score")
```

### `exports.declare` · ambos

Valida fn y registra el nombre. on_export debe llamar a la función.

`exports.declare(name:string, fn:function) → void`

```lua
local function score() return 1 end
exports.declare("score", score)
function on_export(sender, name, value)
    if name == "score" then return score() end
end
```

### `exports.call` · ambos

Solicita un export de una dependencia.

`exports.call(target:string, name:string, value:VimpValue) → boolean`

```lua
exports.call("base", "score", 1)
```

### `storage.get` · servidor

Solicita una lectura y devuelve el identificador de petición.

`storage.get(key:string) → string?`

```lua
storage.get("score")
```

### `storage.put` · servidor

Solicita una escritura y devuelve el identificador de petición.

`storage.put(key:string, value:VimpValue) → string?`

```lua
storage.put("score", 1)
```

### `storage.commit_checked` · servidor

Valida hasta seis registros de texto y confirma el lote o devuelve conflict sin escribir.

`storage.commit_checked(changes:table) → string?`

```lua
storage.commit_checked({{key="wallet", before=false, after="initial"}})
```

### `storage.put_pair` · servidor

Encola dos escrituras atómicas del recurso y devuelve un solo identificador.

`storage.put_pair(first:string, a:VimpValue, second:string, b:VimpValue) → string?`

```lua
storage.put_pair("left", 1, "right", 2)
```

### `storage.erase` · servidor

Solicita borrar una clave y devuelve el identificador de petición.

`storage.erase(key:string) → string?`

```lua
storage.erase("score")
```

### `state.get` · ambos

Lee el estado local del recurso.

`state.get(key:string) → VimpValue?`

```lua
state.get("mode")
```

### `state.set` · servidor

Publica el valor para las sesiones suscritas.

`state.set(key:string, value:VimpValue) → boolean`

```lua
state.set("mode", "day")
```

### `state.subscribe` · servidor

Suscribe a una sesión al estado.

`state.subscribe(peer:string, key:string) → boolean`

```lua
state.subscribe("1", "mode")
```

### `state.unsubscribe` · servidor

Retira la suscripción de una sesión.

`state.unsubscribe(peer:string, key:string) → boolean`

```lua
state.unsubscribe("1", "mode")
```

### `state.view` · ambos

Crea una vista con métodos de lectura y escritura.

`state.view(read:function, write:function) → table`

```lua
state.view(function() return 1 end, function() end)
```

### `net.listen` · ambos

Registra un tema entrante.

`net.listen(topic:string) → boolean`

```lua
net.listen("hello")
```

### `net.send` · ambos

Envía un valor al destino autorizado.

`net.send(peer:string, topic:string, value:VimpValue) → boolean`

```lua
net.send("0", "hello", true)
```

### `nui.listen` · cliente con interfaz

Registra un tema de interfaz.

`nui.listen(topic:string) → boolean`

```lua
nui.listen("menu")
```

### `nui.send` · cliente con interfaz

Añade un mensaje a la respuesta de interfaz.

`nui.send(topic:string, value:VimpValue) → boolean`

```lua
nui.send("menu", true)
```

### `on_start` · ambos

Se ejecuta al cargar el recurso.

`on_start() → void`

```lua
function on_start() end
```

### `on_tick` · ambos

Recibe el tiempo transcurrido en segundos.

`on_tick(dt:number) → void`

```lua
function on_tick(dt) end
```

### `on_players_changed` · ambos

Recibe el tamaño de la lista actual.

`on_players_changed(count:integer) → void`

```lua
function on_players_changed(count) end
```

### `on_player_joined` · ambos

Notifica la entrada de una sesión.

`on_player_joined(peer:string, name:string) → void`

```lua
function on_player_joined(peer, name) end
```

### `on_player_left` · ambos

Notifica la salida de una sesión.

`on_player_left(peer:string, name:string) → void`

```lua
function on_player_left(peer, name) end
```

### `on_command` · ambos

Atiende una orden registrada.

`on_command(name:string, text:string) → void`

```lua
function on_command(name, text) end
```

### `on_resource_event` · ambos

Atiende un evento de recurso.

`on_resource_event(sender:string, topic:string, value:VimpValue) → void`

```lua
function on_resource_event(sender, topic, value) end
```

### `on_network_event` · ambos

Atiende un evento autorizado de red.

`on_network_event(peer:string, topic:string, value:VimpValue) → void`

```lua
function on_network_event(peer, topic, value) end
```

### `on_export` · ambos

Procesa una llamada de export.

`on_export(sender:string, name:string, value:VimpValue) → VimpValue?`

```lua
function on_export(sender, name, value) end
```

### `on_export_result` · ambos

Recibe la respuesta de un export.

`on_export_result(sender:string, name:string, value:VimpValue?) → void`

```lua
function on_export_result(sender, name, value) end
```

### `on_storage_result` · servidor

Recibe el resultado de persistencia.

`on_storage_result(id:string, status:string, value:VimpValue?, diagnostic:string?) → void`

```lua
function on_storage_result(id, status, value, diagnostic) end
```

### `on_nui_message` · cliente con interfaz

Responde a la interfaz.

`on_nui_message(owner:string, topic:string, value:VimpValue) → VimpValue?`

```lua
function on_nui_message(owner, topic, value) end
```

## Natives

El segundo retorno de `native.call` identifica el error en caso de fallo. El identificador 3 necesita un objeto propio válido. Las versiones indican la revisión publicada.

### runtime_name

`() → text` · both · public

```lua
local value, failure = native.call(1, 1, 0)
```

### length_2d

`(number, number) → number` · both · public

```lua
local value, failure = native.call(2, 1, 1, 3, 4)
```

### owned_exists

`(number) → flag` · server · world

```lua
local value, failure = native.call(3, 1, 0, handle)
```
