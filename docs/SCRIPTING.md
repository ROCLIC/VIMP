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

Un fallo de inicio se informa al operador. Un fallo de ejecución detiene el script, elimina
sus objetos y deja el servidor activo. Al cerrar el servidor también se eliminan los objetos
del script.
