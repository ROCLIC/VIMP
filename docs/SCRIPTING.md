# Scripting Lua de servidor

El operador puede iniciar el servidor con un archivo Lua indicado por ruta. El paquete de
Windows incluye el ejemplo `examples/scripts/orbit.lua`.

```powershell
.\bin\vimp-server.exe --config .\configs\server.json --script .\examples\scripts\orbit.lua
```

El motor evalúa el archivo y llama a `on_start()` si está definida. Después llama a
`on_tick(dt)` en cada tick del servidor. `dt` es el tiempo del servidor en segundos desde
el tick anterior. Las operaciones del script se incorporan a los snapshots del mundo.

| Función | Resultado |
|---|---|
| `world.spawn_object(x, y, z)` | Un identificador local al script o `nil` cuando se alcanza un límite |
| `world.set_position(handle, x, y, z)` | `true` si se actualizó un objeto propio |
| `world.remove(handle)` | `true` si se eliminó un objeto propio |

Las posiciones se expresan en unidades de mundo. La capa de entidades valida coordenadas
finitas dentro de ±1 000 000. Un script puede poseer hasta cuatro objetos. Sus identificadores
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

La rama de desarrollo llama a `on_player_joined(session, name)` tras aceptar una sesión
y a `on_player_left(session, name)` tras cerrarla. Ambos argumentos son texto. El
identificador permite distinguir dos visitas con el mismo nombre y conserva todos sus dígitos.
El dedicado registra ambos eventos aunque una entrada y una salida ocurran entre dos ticks.

Cada VM procesa hasta ocho cambios por tick, en el orden en que los registró el servidor.
El historial conserva los 256 cambios más recientes. Si una VM queda más retrasada, retoma
el historial disponible. `players.get` siempre consulta la lista activa del tick actual,
incluido cuando un callback entrega un evento de un tick anterior.
Al apagar el dedicado, los cambios que sigan pendientes se descartan.

## Mensajes entre recursos

En los recursos de la rama de desarrollo, `events.emit(target, topic, value)` encola un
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

## Temporizadores

`timers.after(seconds, callback)` programa una sola llamada tras un intervalo de entre
0,01 y 60 segundos de simulación. Devuelve un identificador local al recurso o `nil`
si el retardo está fuera de rango o los 16 temporizadores de la VM están ocupados.
`timers.cancel(id)` devuelve `true` si canceló un temporizador pendiente.

El dedicado ejecuta los temporizadores vencidos después de `on_tick(dt)`. Cada VM puede
procesar hasta cuatro vencimientos por tick dentro del mismo presupuesto de ejecución.
Los restantes siguen pendientes para el siguiente tick. Al detener el recurso se liberan
sus temporizadores junto con la máquina Lua.

Un fallo de inicio se informa al operador. Un fallo de ejecución detiene el script, elimina
sus objetos y deja el servidor activo. Al cerrar el servidor también se eliminan los objetos
del script.
