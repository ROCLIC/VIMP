# Panel de administración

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
