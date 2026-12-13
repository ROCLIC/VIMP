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

Usa `check <carpeta> --world-capacity 1024` para probar recursos con mayor
capacidad de entidades en el mundo simulado. El espacio disponible depende de las
entidades ya presentes en el escenario. La comprobación se ejecuta localmente en
el adaptador simulado. La réplica a cada cliente tiene sus propios límites.

El contrato público de esta Alpha comprende el [manifiesto y el ciclo de vida](RESOURCES.md)
y la [API Lua](SCRIPTING.md). La versión del SDK se consulta con `vimp-resource --version`.
Los recursos válidos de 0.0.8 conservan el mismo manifiesto y API en 0.0.9. La interfaz
interna de C++ se reserva al motor durante la Alpha.

## Inventario estático para migraciones

Usa `vimp-resource audit` para revisar un manifiesto Lua local antes de preparar su
`resource.json` de VIMP.

```powershell
.\bin\vimp-resource.exe audit .\recursos\mi_recurso\fxmanifest.lua
```

El comando analiza texto sin ejecutar Lua ni escribir archivos. Reconoce directivas con
cadenas literales o listas de cadenas y admite comentarios de línea y de bloque. Compara
los puntos de entrada con las reglas de VIMP, comprueba el tamaño de los scripts y busca
las dependencias directas en carpetas hermanas con un `resource.json` regular. El
manifiesto analizado admite hasta 32 KiB. Cada script candidato admite hasta 64 KiB.

`[MAP]` indica una correspondencia estructural. `[REVIEW]` identifica ajustes como
varios scripts por lado, comodines, dependencias ausentes, archivos de interfaz o
exports declarados. Una expresión dinámica detiene la lectura y conserva las
declaraciones literales leídas hasta ese punto. El resultado devuelve `0` si la
estructura es candidata, `2` si requiere revisión manual y `1` ante un error de acceso
o tamaño. Usa `check` y `check-client` con el recurso adaptado para probar su
comportamiento y sus dependencias transitivas.
