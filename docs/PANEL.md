# Panel de administración

En **Actividad reciente → Auditoría de acceso y operaciones**, pulsa **Investigar** para consultar el historial conservado. Los filtros de operador, ámbito y operación son exactos. El resultado admite un código HTTP o 0 para respuestas pendientes. **Ver anteriores** recorre páginas de 50 por identificador descendente. **Volver al directo** recupera la vista de las últimas 80 operaciones. Se mantienen como máximo 10 000 registros. Las consultas también dejan rastro y requieren el permiso de auditoría. Los filtros no se copian al historial. La consulta `POST /v1/admin/audit/search` exige sesión, origen y CSRF. Admite `operator`, `scope`, `operation`, `result` y el cursor exclusivo `before`. No congela el historial mientras se consulta.

Puedes usar los paquetes oficiales, configurar servidores y crear y compartir recursos propios. La [licencia de VIMP](../LICENSE.md) reserva a ROCLIC los permisos sobre el código fuente del proyecto.

El panel muestra las entradas del directorio, su presencia y el último recuento de jugadores.
Permite registrar, editar, ocultar, retirar y renovar tokens. **Actividad reciente** muestra
los cambios del directorio y las solicitudes de operación de cada cuenta.

Desde la raíz del paquete, crea la cuenta local del operador. La herramienta pide
la contraseña sin ponerla en los argumentos del comando.

```powershell
python .\services\directory_server.py --database .\directory.sqlite operator roclic
python .\services\directory_server.py --database .\directory.sqlite serve --admin-origin http://127.0.0.1:30201
```

Abre `http://127.0.0.1:30201/panel` e inicia sesión. En **Registrar servidor**,
introduce el identificador, nombre visible, IPv4 y puerto. Al registrar la entrada,
el panel muestra el token del agente una vez. Pásalo al agente como indica la
[guía del directorio](DIRECTORY.md).

Ocultar una entrada la retira de la lista pública sin detener el servidor. Al renovar
el token debes actualizar su agente. El panel rechaza cambios hechos sobre una revisión
antigua de la entrada para conservar el trabajo de otro operador.

## Supervisar un servidor local

Desde el paquete de Windows, configura el servicio con la ruta del JSON del servidor dedicado.
El proceso se inicia desde la sección **Servidor dedicado** del panel.

```powershell
python .\services\directory_server.py --database .\directory.sqlite serve --admin-origin http://127.0.0.1:30201 --manage-config .\configs\server.json
```

El panel muestra el estado del proceso, su PID, las plazas ocupadas y sus últimos 120 mensajes.
**Detener** solicita un cierre ordenado. **Reiniciar** espera a que se cierre la instancia
anterior antes de iniciar la siguiente. Si el proceso falla, el panel conserva el código de
salida y deja disponible el registro para diagnosticarlo.

Para publicar automáticamente el estado, registra primero la entrada en el directorio y añade
`--manage-entry <id>`. El supervisor será el encargado de esa entrada. Puedes activar un escenario
vacío con `--manage-world empty`, cargar recursos con `--manage-resources <carpeta>` o añadir una
[clave de invitaciones](INVITATIONS.md) con `--manage-join-key <archivo>`. En servidores privados
supervisados, el panel permite emitir una invitación para un jugador.
Para probar la replicación ampliada en una instancia local, añade `--manage-world-capacity 64`.
Con `interestRadius` habilitado en el JSON del servidor, `--manage-world-capacity` admite hasta
1024 entidades simuladas. [Reglas de relevancia por observador](PROTOCOL.md#relevancia-por-observador).

Las mediciones Lua periódicas aparecen en el registro del mismo panel si el dedicado
carga recursos con `--manage-resources` y su JSON configura `resourceProfileIntervalMs`.
[Perfilado durante una sesión](RESOURCES.md#medir-recursos-durante-una-sesión).

Con el mundo `demo`, añade `--manage-demo-vehicles 2 --manage-vehicle-db flota.sqlite`
al comando de arranque del panel. Los controles de inicio y reinicio mantienen la
cantidad configurada y reutilizan el mismo almacenamiento. El panel muestra cuántos
vehículos tiene la demo y si la persistencia está habilitada.
[Flota de prueba y recuperación](ADAPTER.md#flota-de-prueba-y-recuperación).

En Linux, ejecuta el mismo servicio con rutas Unix desde la raíz del paquete. Para desarrollar
desde el repositorio, añade `--manage-bin <directorio-de-binarios>`. Las rutas de la configuración,
recursos y clave se eligen al arrancar el servicio.

El proceso supervisado cierra al perder el archivo temporal que mantiene activo el supervisor
o al vencer el plazo de 15 segundos desde su última renovación. Una limpieza normal queda
reflejada inmediatamente en el directorio si vinculaste una entrada.

## Cuenta y acceso remoto

Para cambiar una contraseña, repite el comando `operator` con la misma cuenta. El
cambio revoca sus sesiones. **Cerrar sesión** revoca la sesión actual. Las contraseñas
se almacenan como verificadores scrypt con sal individual y las sesiones vencen en una hora.

Para acceso remoto, configura un origen HTTPS y su certificado en el servicio o en un
proxy HTTPS conectado al servicio por loopback. El proxy debe reenviar el encabezado
`Host` del origen configurado. El panel comprueba el origen y un token CSRF antes de
autorizar cambios. Su cookie de sesión usa `HttpOnly`, `SameSite=Strict` y `Secure`
cuando el origen es HTTPS.

Al volver a iniciar sesión con la misma cuenta y la cookie actual, el panel renueva la sesión en una transacción. Invalida la cookie anterior, entrega un nuevo valor CSRF y establece una nueva duración de una hora. Las credenciales se verifican antes de sustituir la sesión.

## Suspensiones de acceso privado

Con `--manage-entry` y `--manage-join-key` configurados, el panel muestra los controles de acceso. La acción requiere sesión de operador, origen y CSRF válidos. El servidor determina el ámbito desde la entrada administrada. `POST /v1/admin/managed/moderate` admite `{"action":"ban","name":"Visitante","seconds":3600}` o `{"action":"unban","name":"Visitante"}`. El límite es de 1024 sanciones activas por entrada y de un año por sanción. Se guardan en la base del directorio. Retirar definitivamente la entrada elimina sus sanciones.

Se usa el nombre ASCII firmado en la invitación, ignorando mayúsculas y espacios extremos. El operador debe controlar la emisión de invitaciones y alias. La identidad no identifica un dispositivo ni vincula otras cuentas. El dedicado privado consulta la base local en solo lectura con `--moderation-db` y `--ban-scope`, que el gestor proporciona automáticamente. Protege el archivo y ejecuta ambos procesos en un entorno local de confianza. Cada 250 ms un trabajador actualiza la lista. La aplicación cierra sesiones afectadas y sus reservas al recibir la actualización. Las nuevas invitaciones consultan la base directamente. Si el lector pierde acceso se pausan admisión y reanudación hasta recuperar una lectura válida.

## Resumen operativo

El resumen de la instancia muestra el estado supervisado del dedicado, el tiempo activo medido con reloj monotónico, la ocupación, el anuncio de presencia y la última muestra. Al perder la conexión con el panel se marca el resumen sin datos. Las consultas autenticadas se actualizan cada cinco segundos mientras la página está visible. Para repetir el recorrido completo instala Playwright para Python en un entorno de pruebas y ejecuta `python tests/panel_browser.py --bin-dir build/windows-mingw/bin --browser RUTA_DE_CHROMIUM` con un navegador de pruebas. Usa puertos locales temporales y una cuenta efímera.

## Sesiones del servidor

El supervisor habilita `--panel-control 1` con su arrendamiento en un directorio temporal de uso exclusivo. La comunicación se limita a una orden pendiente de hasta 1024 bytes y un informe de estado. Un trabajador publica la plantilla de jugadores cada medio segundo. Las acciones se aplican en el hilo del motor. Aísla el directorio temporal bajo la cuenta del servicio y evita compartirlo con otros usuarios.

La lista privada de jugadores permite expulsar a una sesión sin suspender la cuenta. La petición incluye la generación del proceso y la sesión, y requiere confirmación del dedicado. Una generación obsoleta o una sesión inexistente devuelve 409. Los operadores creados con `operator lector --role viewer` pueden consultar la lista. El servidor rechaza sus operaciones de escritura.

## Recursos y consola

El panel presenta los recursos cargados del dedicado y su estado. Iniciar y reiniciar usan la activación del gestor de recursos de VIMP. Al detener un módulo se detienen también sus dependientes activos. Se pide confirmación antes de cada cambio. La consola admite únicamente comandos de recursos registrados con el formato `nombre:comando` y un argumento imprimible de hasta 128 bytes UTF-8. La respuesta confirma la entrega a la cola del motor. La salida se actualiza cada segundo mientras la ventana esté visible. La auditoría del comando registra su nombre y omite el argumento.

## Reinicio y configuración

Se puede programar, modificar o cancelar un reinicio del proceso en curso con un retraso de 1 a 604800 segundos. El supervisor calcula el plazo con reloj monotónico, muestra la hora prevista y registra la ejecución. La programación pertenece a ese arranque y se descarta al terminar el proceso.

Con el dedicado detenido, abre **Configuración de la instancia**. Ajusta nombre, plazas, frecuencia, instantáneas por segundo o nivel de registro. El panel conserva los demás campos y valida el archivo provisional mediante `vimp-server --config ruta --validate-config 1` antes de reemplazar la configuración. Una revisión antigua requiere volver a abrir el formulario. Los valores se aplican en el siguiente arranque.

## Roles y permisos

El alta local `operator nombre --role viewer` concede consulta. El rol moderator incorpora expulsión, baneos e invitaciones. El rol operator incorpora control de procesos, recursos y registros. El rol admin incluye gestión de cuentas y el resto de permisos del panel. Los operadores anteriores conservan su acceso administrativo. Al renovar una contraseña sin indicar rol se conservan sus permisos.

En **Roles y permisos** un administrador asigna roles a otras cuentas y puede conceder o revocar capacidades individuales. La administración de roles está reservada a admin. Asignar un rol sustituye las excepciones particulares. El servicio consulta los permisos en cada solicitud, incluso si la sesión ya estaba iniciada.

## Varias instancias

Con el panel autenticado cambia `--manage-config` por `--manage-instances instancias.json`. Admite entre 1 y 16 entradas ya inscritas en el directorio. Las rutas relativas parten del archivo de instancias. Usa puertos distintos que coincidan con las inscripciones y separa archivos de configuración y persistencia. Ejemplo de dos instancias locales con recursos compartidos de solo lectura.

```json
[
  {"entry":"puerto","config":"puerto.json","resources":"resources","join_key":"puerto.key"},
  {"entry":"sierra","config":"sierra.json","resources":"resources","world":"empty"}
]
```

El selector recarga la interfaz para descartar formularios y órdenes de la instancia previa. El encabezado `X-VIMP-Instance` designa el destino de cada escritura supervisada en este modo. La consulta inicial de `managed` devuelve el listado y, por defecto, la primera instancia. Los roles abarcan todas las instancias del mismo panel. Usa directorios separados cuando los responsables tengan que ser distintos.

## Qué se mide y qué se guarda

- El resumen calcula mensajes recibidos por segundo y bytes de fragmentos del mundo encolados por segundo, con el intervalo de muestreo real, y suma la memoria Lua de los recursos en KiB. La alerta de ocupación se evalúa con el estado vivo de cada instancia y se apaga por debajo del umbral. El valor inicial es 90 %.
- En el servidor privado, Moderación muestra los nombres de invitación suspendidos y su vencimiento para esa instancia. La lista excluye suspensiones vencidas. La autorización sigue dependiendo de la invitación.
- La consola permite filtrar hasta 120 líneas por texto o por número de orden, por ejemplo `#12`. El registro puede incluir texto emitido por recursos. Evita imprimir claves, invitaciones o datos sensibles.
- Actividad muestra 40 operaciones recientes de un historial de 1000. Auditoría conserva hasta 10000 entradas y muestra 80. Guarda operador, destino, acción, hora y resultado HTTP sin cuerpos ni tokens. El código 202 indica aceptación y el resultado del proceso se comprueba en el resumen. Una operación interrumpida antes de registrar el resultado queda pendiente.
- La lectura autorizada del historial, los registros y las suspensiones genera las entradas `overview/audit/read`, `managed/logs/read` y `managed/bans/read`. El sondeo agrupa los accesos por minuto, sesión, acción y ámbito. La hora indica el último acceso y `xN` cuenta las consultas. El panel no expone el identificador de agrupación.
- El permiso de configuración cubre el umbral y las copias. Detén la instancia y abre **Configuración de la instancia** para crear o restaurar una copia del JSON completo. VIMP conserva hasta 64 contenidos distintos por archivo en una carpeta privada contigua con sufijo `.backups`. Al restaurar comprueba la huella, la revisión y la validación del dedicado. Protege la carpeta bajo la cuenta del supervisor. La copia excluye las bases de datos, las claves externas y los recursos.

## Cómo comprobar una orden tras reiniciar un recurso

El estado «Activo» puede ser el mismo antes y después del reinicio. Espera la respuesta correcta a la acción solicitada en `managed/resource` y comprueba que corresponde al arranque del dedicado que estás administrando. La consola devuelve el número de la orden aceptada en `managed/command`. El registro muestra por separado el acuse del supervisor y la salida de Lua. Ambos pueden llegar en distinto orden.

En Windows, el lector cierra `request.json` antes de interpretar la orden. Si un lector impide sustituir el archivo, el supervisor reintenta únicamente la publicación de la misma secuencia durante un máximo de 150 ms dentro del plazo de tres segundos. Vuelve a comprobar la generación antes de cada intento. Una orden publicada queda a la espera de su acuse y nunca se reenvía automáticamente.

| Señal | Qué comprobar |
|---|---|
| HTTP 429 | Límite de solicitudes o de intentos de inicio de sesión |
| HTTP 503 y `NOT PUBLISHED` | Fallo al publicar el archivo en el directorio del supervisor |
| HTTP 409 y `REJECTED` | Recurso activo, nombre del comando y registro del manejador Lua |
| HTTP 409 y `UNCONFIRMED` | Falta el acuse. Comprueba el resultado antes de repetir una orden con efectos |
| `command harbor:echo OK` sin texto de Lua | La cola aceptó la orden. Comprueba `on_command`, nivel de registro, permiso de lectura y filtro de la consola |


## Actualización de la lista de servidores

La renovación del token devuelve también la revisión confirmada de la entrada. El panel actualiza los controles antes de abrir el diálogo del token. Si llega tarde una lectura anterior a la última escritura, el panel descarta su resultado. Una edición simultánea de otro operador conserva la protección de conflictos por revisión.


## Prueba web automatizada

Configura CMake con `-DVIMP_PANEL_BROWSER_TEST=ON`. El entorno de integración instala `playwright==1.59.0` y ejecuta `python -m playwright install chromium --only-shell`. En local puedes indicar el ejecutable con `-DVIMP_PANEL_BROWSER:FILEPATH=ruta`. CTest registra `vimp-panel-browser` y levanta servicios temporales exclusivamente en la interfaz local.

La prueba exige la política de scripts del panel sin evaluación dinámica de texto. En el caso de rotación de credenciales retiene la respuesta de resumen mediante una promesa y publica una señal temporal en el DOM de la página de ensayo. Comprueba la revisión usada en la baja mientras la respuesta sigue retenida y verifica la retirada de la señal al liberarla. El servicio desplegado no genera esa señal.

La autorización de un reinicio pendiente se vuelve a evaluar al vencer el plazo. Si se revoca el permiso de procesos, el supervisor cancela el reinicio y registra la denegación.

## Operaciones HTTP del panel en desarrollo

El [controlador](../services/panel_api.py) implementa las rutas siguientes bajo `/v1/admin/`. Las acciones del navegador requieren el origen configurado. Después de iniciar sesión, las escrituras exigen la cookie de sesión y una cabecera `X-VIMP-CSRF` con el valor recibido para esa sesión. El servidor revisa los [permisos efectivos](../services/panel_roles.py) en cada operación. Las rutas managed requieren un supervisor configurado para operar sobre el dedicado.

| Método y ruta relativa | Resultado y condiciones |
|---|---|
| POST login, GET session, POST logout | Abrir sesión, obtener nombre y CSRF, cerrar y retirar cookie. |
| GET servers, GET overview | Ver entradas, incluidas las desconectadas, y resumen. El permiso audit habilita actividad y auditoría. |
| GET security | Historial de seguridad con audit. |
| GET permissions, POST permissions | Ver y modificar permisos con roles. |
| POST enroll, edit, rotate, remove | Alta, edición, renovación de credencial o baja con directory. Editar y rotar exigen revisión vigente. Guardar en privado el token devuelto. |
| GET managed | Estado de la instancia. Logs con logs y suspensiones con moderate en la entrada privada. |
| GET managed/config, POST managed/config | Consultar configuración y copias, guardar ajustes con config. |
| POST managed/backup, managed/threshold | Crear o restaurar copia, o ajustar el umbral de ocupación del 1 al 100 % con config. |
| POST managed/action, managed/schedule | Iniciar, detener o reiniciar y programar reinicio con process. Una respuesta 202 indica aceptación. Confirmar el estado posterior con GET managed. |
| POST managed/resource | Con resources, enviar generation, resource y action igual a start, stop o restart. Esperar la nueva publicación de estado. |
| POST managed/command | Con console, enviar generation, name con formato `recurso:comando` y argument de hasta 128 bytes. La secuencia confirma encolado. Comprobar el efecto en el registro. |
| POST managed/kick | Con kick, expulsar por generation e identificador de sesión positivo. |
| POST managed/moderate, managed/invite | Con moderate, suspender o readmitir en una entrada privada. Con invite, emitir una invitación temporal. |

Ante 401, recuperar la sesión. Con 403, revisar origen, CSRF y permisos antes de reintentar. Si el comando devuelve 409 con `unconfirmed`, revisar estado y registro antes de repetir una operación con efectos. Ver [comprobación tras reiniciar](#cómo-comprobar-una-orden-tras-reiniciar-un-recurso).

## Dedicated process telemetry

The managed overview adds optional `metrics.cpu_cores`, `metrics.rss_bytes` and `metrics.peak_rss_bytes`. CPU is process CPU seconds per elapsed second on a monotonic clock. Values above one represent concurrent CPU use. The worker uses Windows process counters or Linux getrusage and /proc/self/statm. The first CPU observation, unavailable counters and interrupted connections display a dash. Each process starts a fresh meter. Process resident memory includes the runtime and native allocations. The Lua KiB value describes the resource heaps. File I/O and meter sampling stay off the simulation thread.

On 26 December the Release build passed the five Core cases, seven managed and panel suites, and two load regressions. Browser checks require numeric CPU, current and peak resident memory and clearing the display if the overview cannot be reached.

## Private access list

En **Acceso al servidor privado** añade los nombres de las invitaciones y pulsa **Activar lista**. El servidor expulsará a quienes queden fuera. Una lista activa vacía impide entrar a todos. Puedes desactivarla sin perder los nombres. Cada entrada privada administra su propia lista. Una suspensión vigente siempre prevalece. Un nombre aprobado todavía necesita su invitación.

The existing `moderate` permission controls reading and writing the list. `POST /v1/admin/managed/moderate` accepts exactly `{"action":"restrict"}` or `{"action":"unrestrict"}` for policy changes and `{"action":"allow","name":"Harbor"}` or `{"action":"disallow","name":"Harbor"}` for membership. The service resolves the scope from the managed instance. Duplicate operations return 409. Writes use the existing CSRF checks and transactional audit trail. The private managed snapshot includes `allowlist.enabled` and sorted `allowlist.players` for moderators. Access reads share the existing moderation audit event `managed/bans/read`.

Open the directory database with the current service before starting the dedicated reader. The migration adds two tables and keeps existing entries unrestricted. A scope accepts up to 1024 distinct names, trimmed and case-folded in printable ASCII.

## Acuse de comandos

El servidor avisa al hilo de archivos en cuanto tiene una muestra para publicar. Si no hay una muestra nueva, el hilo sigue comprobando el archivo de solicitudes en intervalos de 50 ms. El supervisor conserva el identificador de secuencia, el plazo y la comprobación de generación. Para un comando de Lua, la aceptación significa que el recurso recibió el evento en su cola. El efecto del comando se debe comprobar por separado. Ver [mediciones locales](BENCHMARK_RESULTS.md#servicios-locales-y-launcher).
