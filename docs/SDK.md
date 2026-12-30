# SDK de recursos de VIMP

El editor indica el lado admitido cuando se escribe el nombre completo de una API exclusiva del otro lado. Es una sugerencia basada en el catálogo. Ejecuta `check` o `check-client` para validar el recurso en el runtime. La prueba del editor compara ambos resultados con un recurso temporal instalado desde la plantilla paired.

El despliegue verifica el conjunto completo antes de sustituir `active.json`. Si falla la sustitución, conserva la versión activa anterior y permite reintentar. Una versión ya preparada puede quedar sin activar. El ensayo de fallo inyecta un error de escritura en la sustitución final, sin simular el verificador ni el runtime.

Puedes usar los paquetes oficiales, configurar servidores y crear y compartir recursos propios. La [licencia de VIMP](../LICENSE.md) reserva a ROCLIC los permisos sobre el código fuente del proyecto.

Para publicar Lua con acceso por licencia, consulta [ScriptGuard](SCRIPTGUARD.md). Los recursos tradicionales siguen utilizando las herramientas que se describen aquí.

`vimp-resource` crea y comprueba recursos Lua de servidor y cliente. Usa el mismo cargador Lua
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

## Perfil de ejecución Lua

`profile` mide los recursos de servidor con el adaptador simulado. `profile-client`
mide los recursos con los puntos de entrada y los límites del cliente. Ambos ejecutan
10 ticks de forma predeterminada y aceptan `--ticks` entre 1 y 300.

```powershell
.\bin\vimp-resource.exe profile .\resources --ticks 120
.\bin\vimp-resource.exe profile-client .\resources
```

Para ensayar los límites de Lua antes de desplegar, ejecuta `vimp-resource profile resources --budgets server.json --ticks 120` o usa `profile-client`. Se valida el archivo completo con el lector del servidor y solo se importa el mapa no vacío `resourceBudgets`. Usa una configuración separada para cada lado si varían los recursos. Una entrada desconocida detiene la carga. Los demás recursos mantienen sus límites predeterminados. La opción no cambia el servidor, el orden de arranque ni los permisos. El informe de cada recurso incluye sus límites efectivos en `budget`. Los ciclos de CPU de Windows y los nanosegundos de Linux no son intercambiables.

También se admite `resource_lab.py diagnose resources --budgets server.json` y la propiedad opcional `"budgets":"server.json"` en cada caso de una suite local. La ruta de la suite se resuelve dentro de su directorio. El diagnóstico registra la ruta y la huella SHA-256 de la configuración en `budget_sha256` y detecta cambios entre el inicio y el final del ensayo. Conserva las rutas de los informes en privado.

El comando emite un informe JSON por la salida estándar. El campo `ticks` indica
los ticks solicitados al gestor. Cada entrada de `resources` contiene el nombre,
el estado `active` y su propio recuento `ticks` de llamadas al runtime. El reparto
del presupuesto entre recursos puede producir recuentos distintos.

| Campo por recurso | Medición |
|---|---|
| `tick_wall_ns` | Tiempo transcurrido acumulado en las llamadas al runtime, en nanosegundos |
| `max_tick_wall_ns` | Mayor duración observada de una llamada, en nanosegundos |
| `lua_heap_bytes` | Memoria viva registrada por el asignador de Lua, en bytes |
| `lua_peak_heap_bytes` | Pico de memoria registrado por ese asignador, en bytes |

El tiempo incluye callbacks y operaciones del anfitrión, medidos con un reloj
monotónico. Si el watchdog detiene un recurso, el gestor sigue ejecutando los
recursos sanos. La entrada detenida conserva las mediciones y el pico de memoria,
queda con `active: false` y reporta cero bytes vivos. La lista `failures` recoge
el nombre y el motivo. El código de salida es `0` al completar el perfil sin fallos
y `1` si se registra un fallo. Un error de carga o de argumentos puede aparecer
como `[FATAL]` por la salida de error.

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
más de 16 scripts por lado, comodines, dependencias ausentes, archivos de interfaz o
exports sin entrada local válida. Una expresión dinámica detiene la lectura y conserva las
declaraciones literales leídas hasta ese punto. El resultado devuelve `0` si la
estructura es candidata, `2` si requiere revisión manual y `1` ante un error de acceso
o tamaño. Usa `check` y `check-client` con el recurso adaptado para probar su
comportamiento y sus dependencias transitivas.

## Migración local de recursos Lua

Con el SDK de la rama principal y una carpeta de origen llamada clock, ejecutar

```powershell
vimp-resource audit fuentes/clock/fxmanifest.lua
vimp-resource migrate fuentes/clock/fxmanifest.lua convertidos
vimp-resource check convertidos
vimp-resource check-client convertidos
```

El segundo comando crea convertidos/clock con resource.json y los archivos Lua
de entrada. Rechaza destinos existentes o dentro del origen. Se escribe el
manifiesto al final. La migración analiza declaraciones literales sin ejecutar
el recurso. El código 2 pide revisión y el 1 indica error de acceso o conversión.
Ejecuta check y check-client únicamente sobre recursos de confianza revisados.

La capa compartida traduce CreateThread, Wait y SetTimeout, también mediante
Citizen. Wait y SetTimeout reciben milisegundos y usan el reloj simulado.
print acepta un mensaje de texto y aplica la cuota de consola de VIMP.
El SDK conserva los límites de la [VM](SCRIPTING.md). Una conversión exitosa
acredita el formato del recurso. Su comportamiento requiere pruebas por lado.

Cada ámbito admite hasta 16 archivos locales en el orden de sus declaraciones
singulares o plurales. Con varios archivos se usa una función por archivo para
aislar las variables locales y los retornos. El conjunto generado de cada ámbito
debe caber en 64 KiB. Los módulos compartidos se ejecutan antes de cada lado.

Migra primero las dependencias a la misma raíz de destino. migrate comprueba
ahí sus manifiestos y dependencias transitivas sin ejecutar Lua. audit usa las
carpetas hermanas del origen cuando se invoca por separado.

Las directivas export y exports publican funciones globales en cliente.
server_export y server_exports lo hacen en servidor. Se permiten ocho nombres
únicos por lado según las reglas de nombres de VIMP. Cada función recibe un
valor escalar y devuelve un resultado mediante la ruta asíncrona de exports.
Una función ausente, no invocable o duplicada provoca un error al iniciar.

Las directivas file y files incorporan hasta 24 archivos, con un límite
individual de 256 KiB y total de 1 MiB. Se admiten rutas relativas de
hasta 100 caracteres ASCII en minúsculas y cuatro subdirectorios con
extensiones html, css, js, json, txt, png y woff2. Se rechazan enlaces.
En ambos lados, `files.read(ruta)` devuelve los bytes declarados en el
arranque o nil. Solo se deben declarar archivos aptos para el cliente.

### Vista previa de interfaz

Una única ui_page debe seleccionar un HTML declarado en files de un recurso
con entrada de cliente. La conversión guarda la ruta en uiPage. El comando
`vimp-resource inspect-ui convertidos/badge` devuelve la ruta y los bytes
en hexadecimal sin iniciar los scripts. Para probar una página propia ejecuta

```powershell
python sdk/nui_preview.py --tool build/windows-mingw/bin/vimp-resource.exe convertidos/badge
```

Abre la dirección local que imprime y detén el servicio con Ctrl+C. La vista
previa sirve una copia en memoria, usa puerto y ruta efímeros, acepta solo el
Host local de esa instancia y restringe el documento con CSP sandbox.
Usa archivos externos para el JavaScript y CSS de la página. Esta prueba
aislada cubre la carga de la interfaz en navegador. El puente del cliente
se verifica en el apartado 14.

La configuración compartida conserva las tablas Lua del recurso. GetConvar,
GetConvarInt y GetConvarBool leen un ajuste local del tipo solicitado o el
valor predeterminado. GetConvarInt exige que el número sea integral.
RegisterNetEvent, AddEventHandler y RemoveEventHandler usan temas de VIMP.
TriggerEvent despacha en la misma VM en un turno posterior. TriggerServerEvent
y TriggerClientEvent envían un valor escalar con destino de servidor o sesión
decimal, respectivamente. Durante el manejador, source identifica al origen.
Los eventos de red requieren negociación y validación por el receptor.

RegisterCallback(nombre, función) publica un proveedor para dependientes.
La función recibe el recurso de origen y el valor. TriggerCallback(proveedor,
nombre, respuesta, valor) llama a respuesta con el resultado y el estado
ok o no_result. Una petición no aceptada devuelve false y notifica rejected
inmediatamente. Los resultados aceptados se entregan en turnos posteriores.

RegisterCommand(nombre, función, restringido) acepta comandos locales
sin restricción. Los restringidos se rechazan. El manejador recibe 0,
una lista de palabras separadas por espacios o tabuladores y el texto original
con el nombre del comando. No interpreta comillas de shell.

GlobalState expone una vista por recurso sobre [state](SCRIPTING.md#estado-replicado-por-recurso).
El servidor autoriza cada destino con state.subscribe. Las asignaciones del
cliente se ignoran. Para comprobar el resultado de una escritura del servidor
usa state.set. El estado no se comparte entre recursos ajenos.

### Interpretación del informe de migración

| Categoría | Alcance |
|---|---|
| SUPPORTED | Llamada reconocida en el contrato de la capa de compatibilidad |
| PARTIAL | Revisa las restricciones impresas junto al nombre |
| ADAPTER | Depende de una función de juego que requiere integración futura |
| MISSING | Recurso de origen, línea y dependencia que falta |
| CHANGE | Acción recomendada para el archivo o la declaración |
| SECURITY | Operación privilegiada o archivo fuera de política |
| INCOMPATIBLE | Contrato no trasladable directamente al entorno actual |

El análisis léxico enumera la primera llamada directa de cada nombre por archivo.
Omite comentarios y literales. Puede pasar por alto alias, ámbitos locales,
accesos calculados y llamadas dinámicas. Los hallazgos SECURITY e INCOMPATIBLE
impiden la conversión. ADAPTER y PARTIAL son advertencias que requieren
revisión incluso con código de salida 0. El análisis no demuestra seguridad
ni equivale a ejecutar el recurso.

### Matriz de viabilidad de migración

| Caso | Revisión estudiada | Contrato comprobado en VIMP | Adaptación que sigue siendo necesaria | Aplicación completa |
|---|---|---|---|---|
| 1 | 9b3cddc | Comando, consulta de rol y respuesta por proveedor | Perfiles de jugador, patrones, SQL, interfaz y funciones de juego | Sin validar |
| 2 | 03c3fc7 | Consulta de saldo, origen y método ausente | Proveedor de callbacks, espera y módulos externos | Sin validar |
| 3 | 7c49627 y paquete 3.43.2 | Utilidad compartida devuelve true o false a su consumidor | Carga dinámica, depuración y tipos complejos | Sin validar |
| 4 | 770e5b1 | Consumidor autorizado y rechazo por existencias insuficientes | División de módulos, metadatos, interfaz y transacciones | Sin validar |
| 5 | 29dd142 y paquete 2.15.0 | Escritura y lectura asíncrona y recuperación SQLite | Runtime externo, parámetros, dialecto y transacciones | Sin validar |

Para repetir los casos propios 1–4 y el caso de almacenamiento 5 desde la raíz

```powershell
ctest --preset windows-mingw -R '^vimp-(sdk|migrated-resource|resource-storage)-smoke$' --output-on-failure
```

Los [cuatro primeros contratos](https://github.com/ROCLIC/VIMP/blob/main/tests/migration_cases.py) y el
[quinto](https://github.com/ROCLIC/VIMP/blob/main/tests/migrated_resource_smoke.py) usan ejemplos propios.
Los manifiestos y muestras de origen se estudiaron de forma estática.
Para cambiar una fila a compatibilidad completa se exige una revisión
identificada del paquete íntegro, sus dependencias reales y una prueba
reproducible de inicio, operaciones funcionales, errores y reinicio en cada
contexto afectado. Los ejemplos aislados y el análisis estático no cumplen
por sí solos esos requisitos.

## Registro de funciones nativas

Ejecuta `vimp-resource natives` para obtener el catálogo JSON del binario, ordenado por identificador. Cada módulo C++ registra una entrada con identificador entero positivo estable y nombre único. Cada contrato admite hasta ocho argumentos y un resultado. El tipo `number` exige un número finito, `flag` un booleano y `text` una cadena de hasta 128 bytes. Los tipos se comprueban antes de la invocación y al devolver el resultado.

### Llamadas desde Lua

`local valor, error = native.call(id, mayor, menor, ...)` devuelve el valor o `nil` y un código de fallo. Un resultado lógico falso es válido. El contexto y los permisos se toman del anfitrión. `native.call(1, 1, 0)` devuelve el nombre del motor. `native.call(2, 1, 1, 3, 4)` devuelve 5. El contrato 1.1 admite solicitudes 1.0 y 1.1. Las versiones 0.0, 1.2 y 2.0 devuelven `incompatible_version`. El campo `change` describe la revisión. `native.call(3, 1, 0, handle)` consulta un objeto propio en servidor bajo el permiso `world` y el presupuesto de operaciones. Un cliente recibe `wrong_context`. Un servidor sin permiso recibe `permission_denied`.

Para probar el contrato desde un proceso externo, `vimp-resource native-json "[2,1,1,3,4]"` recibe un array plano de hasta 2048 bytes con ID, versión mayor, menor y argumentos. Responde en JSON con `value` o `error`. Este comando usa el contexto de cliente sin privilegios y no ejecuta Lua.

## Ejemplos NUI en TypeScript

Ejecuta `pnpm --dir sdk/nui install --ignore-scripts --frozen-lockfile` antes de configurar CMake para habilitar la prueba opcional `vimp-nui-types-smoke` con Node y un navegador compatible. La variante básica compila solo `counter.ts`. La variante con React añade `react-counter.ts` y las bibliotecas locales en el directorio temporal de prueba. El cliente no requiere esos paquetes. TypeScript 5.9.3 usa Apache-2.0 y React y React DOM 18.3.1 usan MIT. Las bibliotecas no se incluyen en el binario.

### Interfaz con sesión local

Con el dedicado privado de la [guía de personajes](../examples/roleplay/README.md#personajes-de-cuentas-verificadas) ya iniciado, proporciona al proceso de la herramienta una invitación efímera mediante la variable de entorno `VIMP_JOIN_TICKET`. Sustituye el nombre por el de la cuenta autorizada y usa el puerto de ese dedicado.

```powershell
python sdk/nui_preview.py --tool bin/vimp-resource.exe --client bin/vimp-client.exe --bridge --open --port 30120 --name alice examples/roleplay/client/rp
```

La herramienta abre una página local en el navegador predeterminado. El cliente independiente conecta por UDP a 127.0.0.1 y ejecuta el recurso y sus dependencias en la sesión. El proceso HTTP se comunica con ese cliente mediante dos tuberías locales. El programa de inspección y el navegador no reciben la invitación desde esta orden. La dirección temporal permite enviar solicitudes a esa sesión. No la compartas ni la registres. Mantén una sola pestaña por cliente. Al recargar conserva el contador de mensajes. Cierra la herramienta con Ctrl+C para terminar la sesión. Cerrar solo la pestaña no la termina.

La prueba `vimp-nui-live-smoke` requiere Playwright y la opción de CMake `VIMP_PANEL_BROWSER_TEST`. Verifica conexión, recarga, denegación de origen, oferta, aceptación, saldo y cierre desde dos contextos de Chromium. Esta prueba conserva el navegador externo.

### Ventana nativa del SDK en Windows

El SDK ofrece una ventana independiente de Windows para recursos HTML, CSS y JavaScript. El control WebView2 vive en un proceso auxiliar. Se puede usar con el cliente Lua local o con el cliente conectado al dedicado. La superficie dentro del cliente del juego sigue pendiente.

En un equipo de desarrollo autorizado con Windows x64, .NET Framework 4.8 y el runtime WebView2 instalado, guarda el [paquete de desarrollo 1.0.4402.50](https://www.nuget.org/packages/Microsoft.Web.WebView2/1.0.4402.50) en una carpeta privada. Desde la raíz de la instalación, ajusta la ruta del paquete y elige un directorio de salida nuevo.

~~~powershell
$package = "D:\VIMP-lab\microsoft.web.webview2.1.0.4402.50.nupkg"
$destination = "D:\VIMP-lab\ventana"
python -B sdk/nui/build_window.py $package $destination
if ($LASTEXITCODE -ne 0) { throw "No se pudo compilar la ventana" }
$window = Join-Path $destination "vimp-window.exe"
python -B sdk/nui_preview.py --tool bin/vimp-resource.exe --bridge --window $window examples/nui/terminal
~~~

Para usar el ejemplo de roleplay, prepara la invitación efímera del apartado anterior y sustituye el nombre y puerto por los de tu cuenta y dedicado locales.

~~~powershell
python -B sdk/nui_preview.py --tool bin/vimp-resource.exe --client bin/vimp-client.exe --bridge --window $window --port 30120 --name alice examples/roleplay/client/rp
~~~

El preparador comprueba la huella SHA-256 del paquete antes de extraer las bibliotecas y su licencia. Los binarios opcionales se construyen localmente. Usa solo un ejecutable de confianza, controlado por el operador. Una ruta de ejecutable elegida por un recurso le daría acceso a la sesión. La opción de ventana es incompatible con las opciones de navegador, inspección y autoprueba.

La dirección efímera viaja por una tubería. El anfitrión acepta la página local de la sesión y restringe la navegación, las ventanas emergentes, los permisos y las descargas. Usa un perfil temporal privado y mantiene deshabilitados los objetos del anfitrión y la mensajería directa de WebView2. El puente HTTP sigue siendo el único canal de la aplicación con Lua. Consulta las [recomendaciones de seguridad de WebView2](https://learn.microsoft.com/en-us/microsoft-edge/webview2/concepts/security). Ejecuta recursos revisados en un entorno aislado. Los controles de la interfaz no sustituyen al aislamiento del sistema operativo.

Cierra la ventana para finalizar la sesión y liberar el perfil. Si termina el proceso Lua o el cliente, el supervisor retira la ventana y comunica el error. Si se corta la tubería del supervisor, el auxiliar solicita su propio cierre. Una interrupción forzada del supervisor puede dejar el directorio temporal en disco. Ante un error de inicio comprueba el runtime y que las bibliotecas estén junto al ejecutable.

En el árbol de desarrollo, habilita la prueba opcional del runtime con el mismo paquete. El modo habitual de navegador sigue disponible en las demás plataformas.

~~~powershell
cmake --preset windows-msvc "-DVIMP_WEBVIEW2_PACKAGE:FILEPATH=$package"
cmake --build --preset windows-msvc --parallel 4
ctest --preset windows-msvc -R "^vimp-nui-native-window$"
~~~

### Roleplay local en el launcher

El [ZIP portátil de Windows](https://vimp-roclic.pages.dev/descargas/#roleplay) ya incluye el anfitrión y su intérprete. En ese paquete basta con extraer todo y abrir el launcher. La preparación manual siguiente corresponde al árbol de desarrollo.

Prepara una instalación de desarrollo completa y de confianza para Windows x64. Usa el runtime, el compilador y el paquete indicados arriba, junto con Python 3.10 o posterior. Elige un directorio nuevo bajo control del operador. Desde su raíz ejecuta este comando con la ruta del paquete ya definida en $package.

~~~powershell
python -I -S -B sdk/nui/build_window.py $package --launcher
.\bin\vimp-launcher.exe
~~~

La preparación crea *sdk/nui/windows-x64* una sola vez. El fichero *launcher.json* identifica el intérprete local y guarda las huellas SHA-256 del intérprete, dos herramientas de VIMP, el supervisor, los dos puentes JavaScript, el anfitrión, sus tres bibliotecas y los cinco archivos del ejemplo. El launcher comprueba esas huellas en cada apertura y rechaza recursos hermanos de *rp*. El operador debe proteger la instalación, el manifiesto y Python contra escritura de terceros. Estas huellas detectan cambios respecto de la preparación local. Carecen de firma y el control de archivos no protege frente a cambios concurrentes por parte de un usuario con permisos de escritura. Prepara una instalación nueva tras actualizar el SDK o Python. Conserva el manifiesto en ese equipo. El canal de actualización de binarios queda fuera de este flujo.

1. Arranca el [dedicado privado y el directorio con vínculos](../examples/roleplay/README.md#personajes-de-cuentas-verificadas) en el mismo equipo. Usa una cuenta de prueba vinculada.
2. Inicia sesión en el launcher. Elige 127.0.0.1, el puerto UDP del dedicado y **Observar**. Deja vacía la invitación manual. La variable *VIMP_SCRIPTGUARD_CLIENT_RESOURCES* debe estar ausente para este ejemplo.
3. Pulsa **Roleplay local** para abrir la interfaz. **Entrar con cuenta** conserva la consola. Si falta la preparación, solo aparece la opción habitual **Entrar con cuenta local**.
4. Cierra la ventana para volver al launcher. Cerrar la sesión de cuenta, su caducidad o el cierre normal del launcher también solicitan la retirada del cliente y la ventana.

El launcher envía la invitación y el nombre de cuenta al supervisor por una tubería anónima. El supervisor pasa la invitación al cliente en su entorno privado. Los argumentos, la página, el inspector del recurso y WebView2 quedan fuera de esa entrega. Un trabajo de Windows contiene el árbol de procesos. En un cierre solicitado desde el launcher hay hasta 20 segundos para liberar la sesión antes de forzar la retirada. Una terminación abrupta puede dejar un perfil temporal o requerir que el dedicado detecte la desconexión por tiempo de espera. La prueba opcional de WebView2 incluye el flujo del launcher en un escritorio aislado.

### Puente local de prueba

Usa `python sdk/nui_preview.py --tool <vimp-resource> --bridge <carpeta>` con un recurso propio. El modo predeterminado solo presenta archivos. Al activar el puente se inicia un proceso `nui-host` con el cliente Lua de la carpeta seleccionada. Para un HTML situado en la raíz, carga `_vimp/bridge.js` antes de tu JavaScript. Desde una subcarpeta usa la ruta relativa correspondiente.

El script Lua registra hasta ocho temas con `nui.listen("estado")` y define `on_nui_message(owner, topic, value)`. Puede usar `nui.send(topic, value)` para agregar hasta 16 mensajes a la respuesta y devolver un resultado. Desde JavaScript usa `await vimp.request("estado", true)`. Los valores son booleanos, números finitos o textos de hasta 128 bytes. La respuesta incluye `id`, `owner`, `messages` y `value` o `error`. Las llamadas se serializan por sesión. Los mensajes de un callback fallido se descartan, sin revertir cambios previos en variables Lua. El host de prueba atiende solicitudes y no simula ticks del servidor.

### Ventanas y foco

Carga `_vimp/windows.js` en modo puente. Registra hasta ocho paneles separados con `vimpWindows.register(id, elemento)`. Usa `open` o `focus` para activar uno. `update(id, texto)` cambia el contenido de un descendiente `[data-output]` con texto literal. `close(id)` restaura el foco anterior. `suspend()` y `resume()` conservan la pila, mientras que `dispose()` libera los registros. El gestor de cliente puede suspender las peticiones de un recurso con `suspend_interface`. Las ventanas de esta API son paneles dentro de la misma página.

### Control de la vista previa

El manifiesto puede restringir `uiTopics` a ocho nombres únicos. Una lista vacía deniega todo. Si se omite, rige el registro Lua. Son necesarias ambas autorizaciones cuando se especifica. La ruta aleatoria de sesión es privada. El servidor solo escucha en loopback y comprueba Host, ruta y origen opaco del navegador. El origen opaco por sí solo no identifica al visitante. No compartas la URL ni cargues código de terceros sin revisar.

Añade `--inspect` para ver la página, tamaños y SHA-256 sin iniciar el host. Usa `--bridge --test <navegador> --trace` para ejecutar en un perfil temporal y ver por stderr recurso, ID, resultado y número de mensajes. El ejemplo de prueba marca el cuerpo con `data-result="passed"` al terminar. Para depurar, ubica el primer ID con fallo y reproduce el tema en el script local. La traza omite los valores de los argumentos.

Con `PreviewSession` en Python, `reload()` valida una nueva instancia antes de retirar la anterior. Si tiene éxito, abre la nueva URL devuelta. Las variables, solicitudes y ventanas anteriores no se transfieren. Si falla, se conserva la URL original.

### Terminal del puerto

Durante una recarga correcta, las peticiones admitidas por el servidor anterior que aún estén recibiendo el cuerpo al retirarse su sesión reciben HTTP 410 al terminar de enviarlo. La interfaz debe abrir la nueva URL y reiniciar su secuencia. Una recarga fallida mantiene la sesión anterior.

El puente recibe mensajes de hasta 2048 bytes con longitud explícita. Al rechazar un origen, descarta el cuerpo acotado aunque llegue en fragmentos y devuelve HTTP 403 sin invocar a Lua. La lectura del cuerpo tiene un plazo total de tres segundos. Las longitudes duplicadas o la codificación de transferencia se rechazan sin intentar leer un tamaño ambiguo.

Desde la raíz en Windows, ejecuta `python sdk/nui_preview.py --tool build/windows-mingw/bin/vimp-resource.exe --bridge examples/nui/terminal` y abre la URL local mostrada. El ejemplo usa Lua para gestionar inventario, HUD simulado, teléfono local, moderación de avisos, personaje seleccionado, garaje y saldo ficticio. Los datos existen solo durante la sesión de prueba. Para comprobar todas las operaciones abre una sesión nueva y añade `#test` a su URL o ejecuta `ctest --preset windows-mingw -R vimp-nui-demo-smoke`.

## Plantillas y resultados

Usa `vimp-resource init recursos nombre [world|client|paired]`. La plantilla predeterminada `world` genera un objeto animado por el servidor. La variante `client` comprueba que el mundo del servidor no esté expuesto y anuncia su primer tick en el registro del cliente. `paired` incluye ambos scripts. Ejecuta `check recursos` para servidor y `check-client recursos` para cliente. Cada comprobación realiza diez ticks e identifica los recursos que pasaron. Una carpeta existente se conserva.

La ayuda `--help` enumera operaciones y parámetros. El proceso termina con 0 al completar la operación, 1 ante parámetros inválidos o fallos de ejecución y 2 cuando el análisis requiere adaptación manual. Los errores indican el recurso, el lado y la línea para sintaxis Lua o el manifiesto y causa para errores de configuración.

## Depurador de línea

Ejecuta `vimp-resource debug recursos piloto 3` o `debug-client` con raíz, nombre de recurso y línea del script principal del lado seleccionado. La línea se detiene una vez, antes de ejecutarla. En la consola escribe `locals` para ver hasta 32 variables locales del marco actual, `step` para avanzar a la siguiente línea o `continue` para reanudar. Se muestran hasta 128 bytes de cada texto. Evita depurar datos sensibles en terminales compartidas.

El recurso ejecuta el arranque y diez ticks de comprobación con el adaptador simulado. Una línea que nunca se alcanza devuelve error. La herramienta excluye la pausa de inspección del presupuesto de tiempo y mantiene el límite de instrucciones. La sonda se instala solo en el recurso elegido por la CLI.

## Edición y referencia de Lua

Abre `sdk/editor/index.html` en un navegador moderno. El archivo se procesa localmente. Selecciona un script de hasta 64 KiB, elige servidor o cliente, escribe un prefijo y usa Ctrl + Espacio, flechas y Tab. Descarga una copia antes de cerrar. En un editor con soporte de anotaciones Lua añade `sdk/types` a la biblioteca del proyecto. Mantén esas definiciones fuera de los scripts ejecutables del recurso.

La [referencia de Lua](LUA_API.md) contiene las 60 firmas y las funciones nativas. Para actualizarla desde la raíz del repositorio ejecuta `python scripts/lua_reference.py --tool ruta_al_ejecutable`. La opción `--check` verifica documentación, definiciones y catálogo del editor. El generador coteja nombres con los enlaces C++ y toma las firmas Lua de la especificación del generador. Revisa los parámetros de la especificación si cambia una firma del motor. Las funciones nativas proceden del catálogo del ejecutable.

## Ejemplos instalados

| Operación de vimp-resource | Resultado esperado |
| --- | --- |
| `check examples/resources` | orbit |
| `check examples/roleplay/resources --entry rp` | rp y 17 dependencias |
| `check examples/scenarios/harbor/resources` | harbor-layout y harbor-beacon |
| `check-client examples/scenarios/harbor/resources` | harbor-beacon |
| `check-client examples/nui` | terminal 1.0.0 |

Usa `--entry` para seleccionar la raíz de un grafo de dependencias. Las pruebas locales cubren la carga y diez ticks. Para probar persistencia y comandos de rol sobre el servidor ejecuta `vimp-roleplay-smoke` mediante CTest.

## Medición y reproducción

`profile` y `profile-client` incluyen el tiempo de pared por recurso y el consumo del hilo entre el inicio y el final de cada tick. Windows registra ciclos en `thread_cpu_cycles` con QueryThreadCycleTime. Linux registra nanosegundos en `thread_cpu_ns` con el reloj de CPU del hilo. `cpu_samples` cuenta las parejas válidas de lecturas. Los ciclos dependen del equipo y de su frecuencia. Compara recursos de la misma ejecución. El heap mide la memoria asignada por Lua, separada de las reservas del proceso.

`python sdk/resource_lab.py diagnose examples/resources --side server --ticks 12` genera un informe JSON local con versión, plataforma, argumentos reproducibles, huellas SHA-256 de los archivos, estado y métricas o motivo de fallo. Usa `--tool ruta` antes de diagnose con una compilación sin instalar. El diagnóstico rechaza entradas enlazadas o de más de 32 MiB. Revisa rutas y texto de errores antes de compartirlo.

## Primer recurso en una operación

`vimp-resource quickstart recursos piloto paired` crea el manifiesto y ambos scripts, selecciona únicamente el recurso recién creado y comprueba cada lado durante diez ticks. Si ya existe se conserva y la orden falla. El modo por defecto es world.

## Paquetes portables

Para publicar el ejemplo de `quickstart`, añade el campo de primer nivel `"version": "1.0.0"` al objeto existente de `recursos/piloto/resource.json`. Conserva sus scripts y permisos. La plantilla local puede ejecutarse sin este campo. La firma de un paquete distribuible lo requiere. Usa un directorio de trabajo privado, una semilla de firma de 32 bytes generada aleatoriamente fuera del recurso y nombres de salida nuevos.

```text
vimp-resource check recursos
vimp-resource check-client recursos
vimp-resource sign recursos/piloto seed editor.pub piloto.sig
```

En este ejemplo `seed` representa el archivo privado de tu directorio de trabajo. Mantenlo fuera de Git y de los archivos que distribuyas. Si usas el script `sdk/bundle.py` desde el código fuente, añade `--tool` con la ruta absoluta al ejecutable `vimp-resource` instalado. La ruta predeterminada presupone que existe `bin/` junto a `sdk/`.

Con una carpeta versionada y su firma, ejecuta `vimp-resource pack recursos/piloto editor.pub piloto.sig piloto.vimp`. La herramienta verifica primero la clave de confianza y escribe en un archivo nuevo los 64 bytes de firma y la representación canónica VIMP-resource-v1. Para instalar un recurso independiente ejecuta `python sdk/bundle.py piloto.vimp editor.pub destino`. El instalador verifica la firma, los nombres y la igualdad de todos los bytes antes de publicar el destino. Usa una clave pública de procedencia conocida. Mantén la semilla privada fuera del directorio de distribución.

## Pruebas de recursos

Crea un archivo JSON de casos junto a las carpetas de pruebas. Cada raíz contiene recursos VIMP, con comprobaciones Lua en sus callbacks. Los fallos de ejecución en los ticks quedan separados de los errores de carga e inicialización.

```json
[{"name":"órbita","root":"examples/resources","side":"server","ticks":30}]
```

Ejecuta `python sdk/resource_lab.py test casos.json`. Cada caso genera su propio informe. La suite acepta de 1 a 64 casos, devuelve 0 si todos pasan y 1 ante cualquier caso fallido. Los errores del archivo de pruebas devuelven 2.

## Distribución independiente

El paquete instalado incluye `sdk/distribute.py`, `sdk/index.schema.json` y el verificador nativo. La CLI admite `--tool` antes de la operación. Todos los ejemplos usan una carpeta local de publicación, una clave pública obtenida de forma independiente y el paquete firmado del ejemplo anterior.

```powershell
python sdk/distribute.py publish catalogo piloto.vimp editor.pub
python sdk/distribute.py search catalogo piloto
python sdk/distribute.py install instancia editor.pub catalogo --entry piloto
python sdk/distribute.py path instancia
python sdk/distribute.py update instancia editor.pub catalogo --policy compatible
python sdk/distribute.py rollback instancia editor.pub
```

Cada instalación devuelve la ruta del grafo, el nombre de entrada y su archivo `vimp.lock`. Guarda el bloqueo junto con la configuración de despliegue. Pasa la carpeta que devuelve `path` como `--resources` al arrancar el dedicado y selecciona la raíz en su configuración. Los procesos que ya estén ejecutándose conservan el árbol anterior hasta que el operador los reinicie. Un despliegue nuevo conserva los directorios previos. Vigila el espacio libre antes de actualizar.

Para compartir el catálogo de prueba usa `python sdk/distribute.py serve catalogo --port 8090` y sustituye el origen de las consultas por `http://127.0.0.1:8090`. Para un grupo remoto sirve únicamente index.json y los archivos .vimp mediante alojamiento HTTPS de solo lectura. Las redirecciones se rechazan. El servicio local solo escucha en loopback y publica mediante la CLI local. Ninguna operación necesita un servicio central.

### Resolución y confianza

- El índice vimp-index-1 admite 2048 versiones y hasta 1 MiB. El manifiesto firmado fija nombre, versión, dependencias y opcionalmente `requiresVimp`, por ejemplo `">=0.1.10"`. Las versiones de paquete corresponden al subconjunto estable mayor.menor.corrección del motor, con hasta seis dígitos por componente. Las etiquetas preliminares y de compilación se rechazan.
- Una dependencia acepta nombre, versión exacta, mínimo con >= o compatibilidad con ^. En la serie 0 se fija también el menor y en 0.0 la corrección. El resolvedor considera las versiones numéricamente de mayor a menor, retrocede si las restricciones se contradicen y rechaza ciclos. El límite es 24 recursos resueltos y 10000 candidatos examinados.
- `patch` conserva mayor y menor, `compatible` usa ^ y `major` permite cambiar de serie. Se respeta la restricción original de entrada y se evitan degradaciones de las dependencias conservadas. Un bloqueo admite una sola versión por nombre y vincula la huella de la clave pública.
- Para reproducir una instalación con caché compartida usa `install nueva editor.pub catalogo --lock ruta/vimp.lock --cache instancia/cache --offline`. Se verifican nuevamente tamaño, SHA-256, firma y metadatos. Una entrada de caché inválida requiere un origen disponible. Conserva un bloqueo de confianza para impedir cambios de selección en un índice remoto.
- La herramienta avisa sobre permisos implícitos, red junto a persistencia, interfaz web, dependencias abiertas o ausentes y versión de destino omitida. Revisa el código y las advertencias antes de usarlo en producción. Una firma identifica la clave que publicó el contenido. Para validar la ejecución se cargan los scripts firmados en el entorno de prueba del SDK.
- Antes de cambiar el archivo activo se ejecutan las dos comprobaciones del grafo en una carpeta temporal. Un fallo mantiene la selección previa. La reversión reconstruye el grafo anterior desde sus archivos firmados y vuelve a validarlo. Los datos de juego y los cambios de esquema externos al recurso necesitan sus propias copias.

## Runtime compatibility

The [runtime contract](RESOURCE_SYSTEM.md#runtime-contract) defines what the host supplies to a resource. The SDK currently accepts Lua scripts. See the [API](LUA_API.md), [editor types](../sdk/types/vimp.lua) and [manifest schema](../sdk/resource.schema.json).

## Formato de los diagnósticos

Los informes de resource_lab.py llevan `schema_version: 1` tanto en el documento de la suite como en los casos. El campo `version` sigue indicando la versión del ejecutable. Si falta schema_version, el informe es anterior al contrato. Los lectores deben aceptar campos adicionales y rechazar versiones de esquema que desconozcan.

Se conservan los estados passed, failed, load_error y tool_error. Un perfil nativo que no sea JSON válido, omita las mediciones obligatorias, duplique nombres, contradiga el total de ticks solicitado o indique un pico menor que el valor actual se clasifica como tool_error. El campo code pertenece al proceso hijo y puede valer cero en ese caso. El comando de diagnóstico devuelve 1 si el caso no pasa. Los errores de argumentos o de entrada siguen devolviendo 2.

### Comprobación cruzada

Con una vista previa local de confianza extraída y verificada, ejecutar desde la raíz del proyecto en Windows.

~~~powershell
python -B tests/resource_lab.py --tool build/windows-mingw/bin/vimp-resource.exe --reference $preview
~~~

El ensayo cruza el controlador actual y la herramienta anterior, y a la inversa. Verifica un script correcto, un fallo de ejecución y un error de carga del servidor, junto con las huellas de los scripts. También ejecuta estos tres casos con `--side client`, dejando un script de servidor válido para detectar confusiones de lado. El diagnóstico requiere que un recurso activo complete todos los ticks solicitados sin registrar un fallo. Si se informa del número de muestras de CPU, debe ser un entero entre cero y los ticks ejecutados. Un informe incoherente devuelve `tool_error`. El cruce no cubre toda la API de cliente.
