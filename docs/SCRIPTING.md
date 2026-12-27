# Scripting Lua de servidor

El operador puede iniciar el servidor con un archivo Lua indicado por ruta. El paquete de
Windows incluye el ejemplo `examples/scripts/orbit.lua`.

```powershell
.\bin\vimp-server.exe --config .\configs\server.json --script .\examples\scripts\orbit.lua
```

## Presupuestos de recursos del dedicado

En el archivo de configuración del servidor, `resourceBudgets` permite reducir los límites de una VM concreta. Inicia el servidor con `--resources`. Cada nombre debe pertenecer a un script del servidor en la selección o sus dependencias. El perfil se conserva al recargar el recurso. Este fragmento se puede añadir a la configuración del puerto.

```json
{
  "resourceBudgets": {
    "harbor-beacon": {"heapKiB": 1024, "instructionBlocks": 20}
  }
}
```

- `heapKiB` entre 512 y 2048, por defecto 2048. Cuenta el asignador de Lua y excluye estructuras del host.
- `instructionBlocks` entre 1 y 25, por defecto 25. El supervisor revisa la ejecución cada mil instrucciones Lua. Se mantiene el límite temporal de cinco milisegundos. El gancho es cooperativo y las llamadas nativas pueden completar su operación antes del control.
- `cpuUnitsPerTick` de 0 a 1000000000, por defecto 0 para omitir el control adicional. En Windows mide ciclos del hilo mediante QueryThreadCycleTime y en Linux nanosegundos de CPU del hilo. Calibra el valor en la plataforma de destino con el perfil del SDK. Se comprueba al volver del tick. Si se supera, se detiene la VM y sus dependientes. Los efectos del tick ya ejecutado permanecen. Con contador no disponible se rechaza la activación del límite.

Los perfiles de presupuesto son independientes de los valores `resourceSettings` que puede consultar el script. En Lua pueden seguir ejecutándose recursos ajenos al fallo. Revisa el registro antes de recargar.

## Ejecución de scripts

El motor evalúa el archivo y llama a `on_start()` si está definida. Después llama a
`on_tick(dt)` en cada tick del servidor. `dt` es el tiempo del servidor en segundos desde
el tick anterior. Las operaciones del script se incorporan a los snapshots del mundo.

| Función | Resultado |
|---|---|
| `world.spawn_object(x, y, z)` | Un identificador local al script o `nil` cuando se alcanza un límite |
| `world.set_position(handle, x, y, z)` | `true` si se actualizó una entidad propia |
| `world.remove(handle)` | `true` si se eliminó una entidad propia |

Las posiciones se expresan en unidades de mundo. La capa de entidades valida coordenadas
finitas dentro de ±1 000 000. Un script puede poseer hasta cuatro entidades entre objetos y vehículos. Sus identificadores
son distintos de los IDs de red y dejan de ser válidos cuando se elimina el objeto.

El script se carga como texto Lua de hasta 64 KiB. El entorno expone la tabla `math` y la API
`world`. Cada VM dispone de hasta 2 MiB y cada llamada admite hasta ocho operaciones de
mundo. Lua comprueba un límite de 25 000 instrucciones y un plazo de 5 ms cada 1000
instrucciones. El plazo es aproximado y el runtime se ejecuta dentro del proceso del servidor.

## Jugadores y mensajes del recurso

En el dedicado, `on_players_changed(count)` recibe el número de sesiones activas cuando
cambia la lista de la sala. Cada VM recibe el último estado observado antes de ejecutar
`on_tick(dt)`. Si se acumulan cambios entre dos ejecuciones de un recurso, se entrega el
estado resultante en una única llamada. Un cambio de sesión con la misma cantidad de
jugadores también activa el callback.

| Función | Resultado |
|---|---|
| `players.count()` | Cantidad de sesiones activas en el dedicado, incluidas las que observan el mundo |
| `players.get(index)` | Identificador de sesión como texto y nombre del jugador. El índice empieza en 1, en orden de sesión. Devuelve `nil, nil` fuera de rango |
| `console.info(message)` | Envía un mensaje a la consola del servidor con el nombre del recurso. Devuelve `true` si se aceptó |

Al iniciar un script, la lista está vacía. Las sesiones aparecen después de que el servidor
acepta el saludo y salen al cerrarse la conexión. Los nombres son los nombres de juego usados
en la sesión. Los IDs distinguen reconexiones aunque el nombre sea el mismo. Cada tick comparte
el presupuesto de Lua y las ocho operaciones de mundo entre los callbacks. La consola admite
ocho mensajes por segundo por VM, de hasta 240 bytes cada uno, y sustituye los controles ASCII
por espacios. Si la consola del anfitrión está deshabilitada para el script, `console.info`
devuelve `false`.

```lua
function on_players_changed(count)
    local session, name = players.get(1)
    if session then
        console.info("Usuarios conectados: " .. count .. ". Primera sesion: " .. name)
    else
        console.info("La sala se ha quedado vacia")
    end
end
```

## Eventos individuales de sesión

El dedicado llama a `on_player_joined(session, name)` tras aceptar una sesión
y a `on_player_left(session, name)` tras cerrarla. Ambos argumentos son texto. El
identificador permite distinguir dos visitas con el mismo nombre y conserva todos sus dígitos.
El dedicado registra ambos eventos aunque una entrada y una salida ocurran entre dos ticks.

Cada VM procesa hasta ocho cambios por tick, en el orden en que los registró el servidor.
El historial conserva los 256 cambios más recientes. Si una VM queda más retrasada, retoma
el historial disponible. `players.get` siempre consulta la lista activa del tick actual,
incluido cuando un callback entrega un evento de un tick anterior.
Al apagar el dedicado, los cambios que sigan pendientes se descartan.

## Mensajes entre recursos

En un recurso, `events.emit(target, topic, value)` encola un
mensaje para una dependencia directa del manifiesto. El nombre del destinatario y el tema
usan la sintaxis de los nombres de recursos. El valor admite un booleano, un número finito
o hasta 128 bytes de texto. El remitente lo asigna el dedicado.

```lua
-- En el recurso que declara "harbor-layout" como dependencia.
local queued = events.emit("harbor-layout", "signal-active", true)

-- En harbor-layout.
function on_resource_event(sender, topic, active)
    if sender == "harbor-beacon" and topic == "signal-active" then
        console.info(active and "Señal activada" or "Señal apagada")
    end
end
```

El resultado indica si el dedicado aceptó encolar el mensaje. La ejecución se difiere
al siguiente tick del gestor de recursos. Cada recurso tiene una cola de 16 entradas,
procesa hasta cuatro mensajes por tick y puede intentar hasta ocho envíos con nombres
válidos por fase de ejecución. Los mensajes comparten el presupuesto de Lua con el
resto de callbacks del tick y viajan dentro del servidor. Con `--script` aislado,
`events.emit` devuelve `false`.

## Eventos de red

En la rama principal, el cliente puede cargar los `clientScript` de un directorio local
indicado con `--resources`. Cada máquina virtual usa su propio estado. El cliente recibe
temporizadores, consola, mensajes locales y eventos de red. La API `world` pertenece al
dedicado, que conserva la autoridad sobre los objetos del escenario.

| Función | Resultado |
|---|---|
| `net.listen(topic)` | Inscribe un tema para ese recurso y devuelve si fue aceptado. Cada recurso admite ocho temas |
| `net.send(peer, topic, value)` | Envía un booleano, número finito o texto de hasta 128 bytes. Devuelve si el transporte aceptó la solicitud |
| `on_network_event(peer, topic, value)` | Recibe un evento fiable para un tema registrado, en un tick del recurso |

Usa el texto `"0"` para enviar al dedicado y recibir sus mensajes en el cliente.
El dedicado recibe el identificador de la sesión como texto y puede responder a esa misma
sesión. Los dos extremos deben tener cargado el recurso del mismo nombre.
La negociación mantiene la conexión básica con versiones anteriores. Si el bit de eventos
no se negoció, `net.send` devuelve `false`.

El puerto incluye un recorrido completo. Su cliente pregunta por la baliza y el dedicado
responde con su estado. Valida siempre el tema, los valores y los permisos de la sesión
antes de aplicar efectos en el servidor.
[Ejemplo del puerto](RESOURCES.md#lua-en-el-cliente) · [Formato en el protocolo](https://github.com/ROCLIC/VIMP/blob/main/docs/PROTOCOL.md#eventos-de-recursos).

## Comandos locales

`commands.listen(name)` registra hasta ocho nombres por VM. El callback
`on_command(name, argument)` recibe texto de hasta 128 bytes. El mismo recurso
puede encolar comandos registrados con `commands.run(name, argument)`.

El dedicado y el cliente admiten `--command recurso:nombre` y el argumento opcional
`--command-arg texto` junto con `--resources`. El comando queda en cola al arrancar.
Para consultar la altura del marcador de atraque, inicia el puerto con
`--command harbor-beacon:inspect`. Los comandos se ejecutan en el proceso que los
encola y comparten el presupuesto del resto de callbacks Lua.

## Funciones exportadas

`exports.declare(name, fn)` comprueba que `fn` sea una función y registra el nombre.
Un nombre duplicado produce un error. El recurso debe definir `on_export` y
despachar la operación. El motor conserva el nombre y delega la llamada en ese
callback. Hay un ejemplo en la [referencia de Lua](LUA_API.md).


`exports.provide(name)` registra hasta ocho funciones accesibles a recursos que
declaran esa dependencia directa. `exports.call(target, name, value)` devuelve
`true` al encolar una llamada. El recurso destinatario ejecuta
`on_export(caller, name, value)` y puede devolver un booleano, un número finito
o hasta 128 bytes de texto. El emisor recibe
`on_export_result(provider, name, value)`. Si la función no devuelve un valor
compatible, el resultado es `nil`.

El gestor entrega la llamada y su respuesta en ticks posteriores. Las colas
son acotadas y pertenecen al recurso, igual que los mensajes locales. La respuesta
se descarta si el emisor ya se detuvo o si su cola está llena.

## Persistencia de recursos

Inicia el dedicado con `--resources` y `--resource-db ruta.sqlite` para habilitar la
tabla `storage` en los recursos de servidor. Cada recurso tiene su propio espacio de
claves. Las claves siguen la sintaxis de los nombres de recursos. Los valores aceptan
booleanos, números finitos y hasta 128 bytes de texto.

| Función | Operación |
|---|---|
| `storage.get(key)` | Lee un valor |
| `storage.put(key, value)` | Inserta o actualiza un valor |
| `storage.put_pair(keyA, valueA, keyB, valueB)` | Guarda dos claves distintas en la misma transacción y devuelve un solo identificador. Un proveedor sin transacciones rechaza el par completo con `nil`. |
| `storage.erase(key)` | Elimina una clave |
| `on_storage_result(id, status, value)` | Recibe la respuesta en un tick posterior |

La respuesta `committed` confirma las dos escrituras. Una respuesta incierta exige consultar ambas claves antes de decidir si se reintenta. Las lecturas anteriores del script quedan fuera de la transacción. Para evitar actualizaciones perdidas, serializa los cambios sobre las mismas claves.

Cada operación devuelve un identificador como texto o `nil` si la entrada es inválida
o la cola está llena. El resultado usa `ok` para una lectura, `missing` para una clave
ausente, `stored` al guardar, `removed` al eliminar, `quota` al alcanzar el límite de claves
y `error` si falla el acceso a SQLite. Cada recurso admite 128 claves y hasta ocho solicitudes
pendientes. El valor del callback está presente en una lectura correcta.

```lua
local balanceRequest

function on_start()
    balanceRequest = storage.get("balance")
end

function on_storage_result(id, status, value)
    if id == balanceRequest and status == "ok" then
        console.info("Saldo al arrancar: " .. value)
    end
end
```

SQLite ejecuta las operaciones en un hilo de E/S con consultas preparadas. Lua recibe los
resultados en el hilo del dedicado. Usa un archivo separado del estado, la configuración y
las invitaciones. Al cerrar ordenadamente, el dedicado completa las solicitudes aceptadas.

## Opciones de cada recurso

El operador configura `resourceSettings` en el JSON del servidor. Cada recurso carga al
iniciar el grupo que coincide con su nombre. El grupo admite hasta 16 claves de hasta
32 caracteres, con la misma sintaxis que los nombres de recursos. Los números son finitos
y el texto admite hasta 128 bytes. El dedicado acepta hasta ocho grupos de opciones.

| Función | Resultado |
|---|---|
| `settings.number(key)` | Número de la configuración o `nil` |
| `settings.flag(key)` | Valor booleano de la configuración o `nil` |
| `settings.text(key)` | Texto de la configuración o `nil` |

Las lecturas respetan el tipo escrito en JSON. Usa un valor por defecto en Lua cuando la
clave falte. Para distinguir `false` del valor por defecto, comprueba el resultado contra `nil`.
[Configurar el puerto](RESOURCES.md).

## Trabajo cooperativo

`threads.create(función)` devuelve un ID local o `nil` si la entrada es inválida
o ya hay 16 tareas. En una tarea, `threads.wait(segundos)` suspende la ejecución
entre 0 y 60 segundos simulados. Cero cede hasta otro tick. El entorno conserva
variables locales y funciones capturadas. Se reanudan hasta cuatro tareas por
tick en turno rotativo tras los temporizadores. Las tareas creadas durante
esa fase esperan al siguiente turno. Comparten el límite de ejecución del
recurso y se descartan al detenerlo.

`threads.cancel(id)` retira una tarea pendiente o suspendida de la VM actual.
Devuelve `false` si ya terminó, si se canceló antes o si intenta cancelarse
a sí misma. Una escritura SQLite aceptada sigue su propio ciclo. Una recarga
descarta la entrega a la generación anterior sin deshacer el guardado.

## Temporizadores

`timers.after(seconds, callback)` programa una sola llamada tras un intervalo de entre
0,01 y 60 segundos de simulación. Devuelve un identificador local al recurso o `nil`
si el retardo está fuera de rango o los 16 temporizadores de la VM están ocupados.
`timers.cancel(id)` devuelve `true` si canceló un temporizador pendiente.

`timers.now()` devuelve los segundos simulados desde la carga de esta VM.
El reloj se actualiza al inicio del tick. Si un tick largo supera varios plazos,
se atiende primero el más antiguo y se respeta el orden de registro en los empates.

El dedicado ejecuta los temporizadores vencidos después de `on_tick(dt)`. Cada VM puede
procesar hasta cuatro vencimientos por tick dentro del mismo presupuesto de ejecución.
Los restantes siguen pendientes para el siguiente tick. Al detener el recurso se liberan
sus temporizadores junto con la máquina Lua.

Un fallo de inicio se informa al operador. Un fallo de ejecución detiene el script, elimina
sus objetos y deja el servidor activo. Al cerrar el servidor también se eliminan los objetos
del script.

### Callbacks entre recursos

`callbacks.call(proveedor, método, valor, función)` devuelve false si no se
puede encolar la solicitud. El proveedor debe ser una dependencia directa
que haya publicado el método. Hasta ocho solicitudes pendientes por VM.
La función recibe (proveedor, estado, valor) una vez, en un turno posterior.
El estado es `ok` incluso para false, o `no_result` con nil si falta un
resultado válido. Cada respuesta dispone de espacio reservado y se coteja
por ID, proveedor y método. El cierre de la VM cancela sus solicitudes.
Los exports sin callback siguen usando on_export_result.

### Estado replicado por recurso

`state.get(clave)` consulta la última copia o nil. En servidor,
`state.set(clave, valor)`, `state.subscribe(id, clave)` y
`state.unsubscribe(id, clave)` devuelven un booleano. El servidor debe
autorizar al suscriptor antes de llamar subscribe con una sesión vigente.
Admite ocho claves de hasta 24 caracteres y 64 pares sesión/clave por VM.
El prefijo de red `vimpbag_` se reserva para estas copias. Se envía el
último valor al suscribir y al cambiar, agrupando escrituras del turno.
Comparte el cupo de ocho envíos por turno y reintenta envíos rechazados.
La baja corta las actualizaciones futuras. El cliente conserva la última
copia hasta cerrar su VM. No se deben replicar secretos.

### Recarga en el anfitrión

Con el hilo de aplicación entre turnos, `ResourceManager::reload(root, selected)`
prepara el grupo completo indicado y sus dependencias. Incluye en selected
todos los recursos que deben seguir ejecutándose. El arranque provisional
rechaza red saliente y almacenamiento, por lo que estas operaciones deben
esperar al primer tick. Los registros de diagnóstico permanecen visibles.
Si falla el inicio, se recuperan las VM anteriores con sus colas y objetos.
Al confirmar se liberan las VM previas, sus objetos y suscripciones, y se
descartan respuestas SQLite de otra generación. Es una operación local
del anfitrión. No hay comando remoto de recarga.

### Manejadores por tema

`events.add(tema, función)` devuelve un ID local o nil. Admite ocho altas
por VM. La función recibe origen, tema y valor en orden de registro antes
del manejador global. Para red se requiere además net.listen. El origen
es el nombre de recurso para eventos locales y la sesión decimal para red.
`events.remove(id)` devuelve true solo al retirar una función. Las altas
durante la entrega esperan al evento siguiente y las bajas son inmediatas.

### Consulta de sesiones

`players.get(i)` enumera desde 1 hasta players.count(). Devuelve el ID
decimal y nombre público. `players.name(id)` y `players.ping(id)` reciben
el texto decimal sin ceros iniciales. Devuelven nil si no existe la
sesión. La latencia en ms es el último viaje de ida y vuelta confirmado
por el servidor para esa sesión. Hasta la primera muestra devuelve nil.

## Matriz técnica de Lua del bloque 2

Los números corresponden a S10 de la [lista verificada](https://github.com/ROCLIC/VIMP/blob/main/docs/BLOCK_02_CHECKLIST.md).
La equivalencia describe comportamiento observable mediante la API de VIMP.
La sintaxis, la carga de recursos y los tipos de retorno son propios.

| Criterio | Operación de VIMP | Ámbito y diferencia observable |
|---|---|---|
| 25 | net.listen | Red negociada, ocho temas por VM |
| 26 | events.add | Local y red declarada, devuelve ID local |
| 27 | events.remove | Baja inmediata por ID, false si ya salió |
| 28 | events.emit | Solo a dependencia directa, un valor tipado y entrega diferida |
| 29 | net.send | Cliente a sesión de servidor `"0"` |
| 30 | net.send | Servidor a una sesión decimal por llamada |
| 31 | commands.listen y commands.run | Argumento de texto único, ejecución local o por anfitrión |
| 32 | threads.create | Tarea cooperativa, sin hilo del sistema |
| 33 | threads.wait | Segundos simulados, reanudación en turno posterior |
| 34 | timers.after | Una activación diferida por ID cancelable |
| 35 | exports.provide y exports.call | Resolución por recurso y método, resultado asíncrono |
| 36 | players.get | Identificador decimal de sesión, sin identificadores externos |
| 37 | players.count y players.get | Índices de 1 a N de la lista del turno |
| 38 | players.name | Nombre público por ID, nil al salir |
| 39 | players.ping | RTT confirmado en ms o nil |
| 40 | world.get_position | Tres coordenadas del adaptador simulado |
| 41 | world.set_position | Solo entidades propias, resultado booleano |
| 42 | world.exists | Vigencia de un handle local dentro de la cuota |
| 43 | world.spawn_vehicle | Vehículo simulado, sin modelo comercial |
| 44 | world.remove | Retira la entidad propia e invalida el handle |
| 45 | world.owner | Sesión con control actual o servidor, sin transferir autoridad |
| 46 | state.get, set, subscribe y unsubscribe | Estado por recurso, altas autorizadas en servidor, copia de solo lectura |

Sección 25–39 y 46 aplicable al runtime y al transporte de VIMP.
Las consultas de sesiones usan el censo que entrega el anfitrión.
Sección 40–45 verificada exclusivamente en el mundo simulado del servidor.

### Reproducción de la matriz

Con el preset de Windows MinGW configurado desde la raíz del repositorio, ejecutar

```powershell
cmake --build --preset windows-mingw --parallel 4
& .\build\windows-mingw\bin\vimp-tests.exe '--gtest_filter=ScriptRuntime.*:ResourceTest.*:Protocol.RoundTripsBoundedValuesInReliableResourceEvents:NetworkTest.LuaNetworkRoundTrip*:NetworkTest.ReplicatesBag*:NetworkTest.LuaOwnerTracks*:NetworkTest.PingPongMeasuresBothDirections' --gtest_repeat=5 --gtest_fail_fast
ctest --preset windows-mingw -R 'resource-profile|resource-storage' --output-on-failure
```

El resultado cubre las operaciones descritas y sus casos probados. La matriz
no acredita compatibilidad universal de scripts ni ejecución dentro de GTA VI.
