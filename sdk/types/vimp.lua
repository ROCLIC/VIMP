-- ROCLIC
---@meta
---VIMP 0.1.10 Alpha
---@alias VimpValue string|number|boolean

world = {}
---Crea un objeto propio y devuelve su identificador · servidor
---@param x number
---@param y number
---@param z number
---@return integer?
function world.spawn_object(x, y, z) end

---Crea un vehículo propio · servidor
---@param x number
---@param y number
---@param z number
---@return integer?
function world.spawn_vehicle(x, y, z) end

---Consulta la sesión propietaria · servidor
---@param handle integer
---@return string?
function world.owner(handle) end

---Comprueba la existencia del objeto · servidor
---@param handle integer
---@return boolean
function world.exists(handle) end

---Devuelve coordenadas x, y, z · servidor
---@param handle integer
---@return number?,number?,number?
function world.get_position(handle) end

---Mueve un objeto propio · servidor
---@param handle integer
---@param x number
---@param y number
---@param z number
---@return boolean
function world.set_position(handle, x, y, z) end

---Retira la entidad propia · servidor
---@param handle integer
---@return boolean
function world.remove(handle) end

native = {}
---Invoca una función versionada y devuelve valor o error · ambos
---@param id integer
---@param major integer
---@param minor integer
---@param ... VimpValue
---@return VimpValue?,string?
function native.call(id, major, minor, ...) end

records = {}
---Codifica hasta 24 campos en 128 bytes · ambos
---@param ... string|integer
---@return string?
function records.pack(...) end

---Recupera los campos o devuelve cero resultados · ambos
---@param bytes string
---@return string|integer...
function records.unpack(bytes) end

players = {}
---Cuenta las sesiones disponibles · ambos
---@return integer
function players.count() end

---Busca identificador y nombre desde el índice 1 · ambos
---@param index integer
---@return string?,string?
function players.get(index) end

---Lee el nombre de una sesión · ambos
---@param peer string
---@return string?
function players.name(peer) end

---Con permiso accounts devuelve el identificador vinculado por el servidor o nil si no hay cuenta verificada · servidor
---@param peer string
---@return integer?
function players.account(peer) end

---Consulta el tiempo de ida y vuelta en ms · ambos
---@param peer string
---@return number?
function players.ping(peer) end

files = {}
---Lee un archivo declarado en el manifiesto · ambos
---@param name string
---@return string?
function files.read(name) end

console = {}
---Escribe en el registro dentro de la cuota · ambos
---@param message string
---@return boolean
function console.info(message) end

settings = {}
---Lee un ajuste numérico · ambos
---@param key string
---@return number?
function settings.number(key) end

---Lee un ajuste lógico · ambos
---@param key string
---@return boolean?
function settings.flag(key) end

---Lee un ajuste de texto · ambos
---@param key string
---@return string?
function settings.text(key) end

threads = {}
---Crea una tarea cooperativa · ambos
---@param callback function
---@return integer?
function threads.create(callback) end

---Suspende la tarea actual entre 0 y 60 segundos · ambos
---@param seconds number
function threads.wait(seconds) end

---Cancela la tarea indicada · ambos
---@param id integer
---@return boolean
function threads.cancel(id) end

timers = {}
---Devuelve el reloj simulado en segundos · ambos
---@return number
function timers.now() end

---Programa una función y devuelve el identificador · ambos
---@param seconds number
---@param callback function
---@return integer?
function timers.after(seconds, callback) end

---Cancela un temporizador pendiente · ambos
---@param id integer
---@return boolean
function timers.cancel(id) end

events = {}
---Registra una función para el evento · ambos
---@param name string
---@param handler function
---@return integer?
function events.add(name, handler) end

---Retira un manejador · ambos
---@param id integer
---@return boolean
function events.remove(id) end

---Encola un evento local · ambos
---@param name string
---@param value VimpValue
---@return boolean
function events.trigger(name, value) end

---Envía un evento a una dependencia · ambos
---@param target string
---@param name string
---@param value VimpValue
---@return boolean
function events.emit(target, name, value) end

commands = {}
---Declara una orden local · ambos
---@param name string
---@return boolean
function commands.listen(name) end

---Comprueba texto ASCII imprimible no vacío dentro del límite de un evento · ambos
---@param value VimpValue
---@return boolean
function commands.printable(value) end

-- ROCLIC
---Separa palabras del argumento · ambos
---@param text string
---@return string[]
function commands.arguments(text) end

---Encola una orden registrada · ambos
---@param name string
---@param text string
---@return boolean
function commands.run(name, text) end

callbacks = {}
---Solicita un export y recibe origen, estado y valor · ambos
---@param target string
---@param name string
---@param value VimpValue
---@param handler function
---@return boolean
function callbacks.call(target, name, value, handler) end

exports = {}
---Publica una operación atendida por on_export · ambos
---@param name string
---@return boolean
function exports.provide(name) end

---Valida fn y registra el nombre. on_export debe llamar a la función · ambos
---@param name string
---@param fn function
function exports.declare(name, fn) end

---Solicita un export de una dependencia · ambos
---@param target string
---@param name string
---@param value VimpValue
---@return boolean
function exports.call(target, name, value) end

storage = {}
---Solicita una lectura y devuelve el identificador de petición · servidor
---@param key string
---@return string?
function storage.get(key) end

---Solicita una escritura y devuelve el identificador de petición · servidor
---@param key string
---@param value VimpValue
---@return string?
function storage.put(key, value) end

---Valida hasta seis registros de texto y confirma el lote o devuelve conflict sin escribir · servidor
---@param changes table
---@return string?
function storage.commit_checked(changes) end

---Encola dos escrituras atómicas del recurso y devuelve un solo identificador · servidor
---@param first string
---@param a VimpValue
---@param second string
---@param b VimpValue
---@return string?
function storage.put_pair(first, a, second, b) end

---Solicita borrar una clave y devuelve el identificador de petición · servidor
---@param key string
---@return string?
function storage.erase(key) end

state = {}
---Lee el estado local del recurso · ambos
---@param key string
---@return VimpValue?
function state.get(key) end

---Publica el valor para las sesiones suscritas · servidor
---@param key string
---@param value VimpValue
---@return boolean
function state.set(key, value) end

---Suscribe a una sesión al estado · servidor
---@param peer string
---@param key string
---@return boolean
function state.subscribe(peer, key) end

---Retira la suscripción de una sesión · servidor
---@param peer string
---@param key string
---@return boolean
function state.unsubscribe(peer, key) end

---Crea una vista con métodos de lectura y escritura · ambos
---@param read function
---@param write function
---@return table
function state.view(read, write) end

net = {}
---Registra un tema entrante · ambos
---@param topic string
---@return boolean
function net.listen(topic) end

---Envía un valor al destino autorizado · ambos
---@param peer string
---@param topic string
---@param value VimpValue
---@return boolean
function net.send(peer, topic, value) end

nui = {}
---Registra un tema de interfaz · cliente con interfaz
---@param topic string
---@return boolean
function nui.listen(topic) end

---Añade un mensaje a la respuesta de interfaz · cliente con interfaz
---@param topic string
---@param value VimpValue
---@return boolean
function nui.send(topic, value) end

---Se ejecuta al cargar el recurso · ambos
function on_start() end

---Recibe el tiempo transcurrido en segundos · ambos
---@param dt number
function on_tick(dt) end

---Recibe el tamaño de la lista actual · ambos
---@param count integer
function on_players_changed(count) end

---Notifica la entrada de una sesión · ambos
---@param peer string
---@param name string
function on_player_joined(peer, name) end

---Notifica la salida de una sesión · ambos
---@param peer string
---@param name string
function on_player_left(peer, name) end

---Atiende una orden registrada · ambos
---@param name string
---@param text string
function on_command(name, text) end

---Atiende un evento de recurso · ambos
---@param sender string
---@param topic string
---@param value VimpValue
function on_resource_event(sender, topic, value) end

---Atiende un evento autorizado de red · ambos
---@param peer string
---@param topic string
---@param value VimpValue
function on_network_event(peer, topic, value) end

---Procesa una llamada de export · ambos
---@param sender string
---@param name string
---@param value VimpValue
---@return VimpValue?
function on_export(sender, name, value) end

---Recibe la respuesta de un export · ambos
---@param sender string
---@param name string
---@param value VimpValue?
function on_export_result(sender, name, value) end

---Recibe el resultado de persistencia · servidor
---@param id string
---@param status string
---@param value VimpValue?
---@param diagnostic string?
function on_storage_result(id, status, value, diagnostic) end

---Responde a la interfaz · cliente con interfaz
---@param owner string
---@param topic string
---@param value VimpValue
---@return VimpValue?
function on_nui_message(owner, topic, value) end

-- ROCLIC
