# SDK de recursos de VIMP

`vimp-resource` crea y comprueba recursos Lua de servidor. Usa el mismo cargador Lua
y el mismo adaptador simulado que el servidor dedicado. El paquete de distribución
incluye el ejecutable en `bin/` y el esquema del manifiesto en `sdk/resource.schema.json`.

```powershell
.\bin\vimp-resource.exe init .\resources mi_recurso
.\bin\vimp-resource.exe check .\resources
.\bin\vimp-server.exe --config .\configs\server.json --resources .\resources
```

En Linux, ejecuta `./bin/vimp-resource` y `./bin/vimp-server` con rutas relativas
a tu árbol de instalación. Desde un árbol recién compilado, apunta el comando al
directorio `bin/` del preset correspondiente.

`init` escribe `resource.json` y `main.lua`. Si el nombre ya existe, devuelve un
código de error y conserva los archivos. El ejemplo crea un objeto y actualiza su
posición durante `on_tick`. `check` valida todos los manifiestos, resuelve dependencias e
inicia los scripts. Ejecuta diez ticks simulados y devuelve un código distinto de cero
si detecta un error. Para probar comportamientos que aparecen más tarde, ejecuta el
servidor y conecta clientes.

En la rama principal, `vimp-resource check-client <carpeta>` usa el mismo cargador
para los puntos de entrada `clientScript` y sus archivos `sharedScript`. También
ejecuta diez ticks con los límites del cliente. Una prueba con el dedicado y el cliente
permite comprobar los eventos de red.

Usa `check <carpeta> --world-capacity 64` para probar recursos contra un mundo de
capacidad ampliada. El espacio disponible sigue dependiendo de las entidades que
ya existan en el escenario del servidor donde vayas a ejecutar el recurso.

El contrato público de esta Alpha comprende el [manifiesto y el ciclo de vida](RESOURCES.md)
y la [API Lua](SCRIPTING.md). La versión del SDK se consulta con `vimp-resource --version`.
Los recursos válidos de 0.0.8 conservan el mismo manifiesto y API en 0.0.9. La interfaz
interna de C++ se reserva al motor durante la Alpha.
