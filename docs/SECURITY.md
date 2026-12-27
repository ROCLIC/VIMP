# Seguridad de la versión 0.1.10

## Identidades y ventas de referencia

El permiso explícito `accounts` permite consultar identificadores persistentes de los participantes. Concédelo solo a recursos propios de confianza. Protege el archivo de vínculos, la clave privada de invitación y los datos del directorio. Los vínculos y la base de roleplay deben recuperarse juntos. La emisión de invitaciones usa sesión autenticada y la vigencia máxima de las nuevas credenciales es de 30 segundos. Ante una revocación urgente, corta además la sesión de juego abierta. El transporte y la custodia de credenciales requieren validación independiente antes de exponer el servicio a Internet.

El [ejemplo de intercambio](../examples/roleplay/README.md) exige oferta y aceptación coincidentes. Cada vendedor conserva solo su última secuencia durable. La autorización para enviar el lote se evalúa antes de ponerlo en la cola de almacenamiento. Una desconexión posterior no revierte un pago ya enviado. Los datos y el dinero son de simulación.

El servidor escucha en `127.0.0.1` por defecto. El objetivo de esta entrega es desarrollo y
validación de la infraestructura. La prueba de carga de esta entrega cubre sesiones breves
en loopback. La operación pública requiere validar el despliegue y la capacidad sostenida.

## Controles implementados

- Configuración limitada a 16 KiB; claves, tipos, rangos y duplicados validados.
- IPv4 canónica, puerto no nulo y valores de temporización coherentes.
- Paquetes de hasta 256 bytes, cabecera fija, versión exacta y longitudes comprobadas.
- Cadenas acotadas y sin caracteres de control, para evitar inyección de líneas en logs.
- Rechazo de mensajes en dirección o estado incorrectos y sesiones ligadas a su conexión.
- Capacidades requeridas verificadas antes de asignar sesión; capacidades opcionales desconocidas ignoradas.
- Estados de mundo en dirección servidor a cliente, asociados a sesión y secuencia.
  Los fragmentos caben en el límite de 256 bytes del [protocolo](PROTOCOL.md#mensajes). El cliente guarda un estado incompleto de hasta
  64 entidades y valida su orden antes de publicarlo.
- Cadencia máxima de 20 snapshots por segundo por cliente y búfer de hasta 32 snapshots.
- Cola de movimiento de 32 entradas y control limitado a la entidad asignada por el servidor.
- El servidor autoriza una sola sesión conductora por vehículo y valida el catálogo por sesión.
- Lua carga texto aprobado por el operador. El contexto, el manifiesto y los permisos del anfitrión delimitan el [catálogo de funciones](LUA_API.md). Las operaciones de mundo sobre objetos requieren titularidad.
- Cada script tiene límites de memoria, instrucciones, tamaño y operaciones por llamada.
- Ventana de hasta 64 muestras RTT; PONG duplicados, no solicitados, caducados o sobrescritos no renuevan actividad.
- Límite de plazas que incluye conexiones pendientes de handshake.
- Timeout para conexiones sin saludo y sesiones sin actividad válida.
- Cuotas por conexión y ventana fija de un segundo para mensajes y bytes recibidos.
- Colas GNS por conexión: recepción 32 KiB/128 mensajes; envío 32 KiB; mensaje máximo 256.
- Presupuesto de 256 mensajes recibidos por tick del servidor y 128 por poll del cliente.
- Primer paquete inválido o exceso de cuota provoca cierre; no se acumulan cadenas arbitrarias
  ni un historial ilimitado de mensajes dentro de la aplicación.
- RAII para runtime, sockets y mensajes; cierre con plazos acotados.

La cuota se aplica a bytes VIMP, sin contar cabeceras UDP/GNS. La ventana fija admite una
ráfaga de hasta dos cuotas cerca de su frontera; no es un token bucket. Los límites de colas
no incluyen toda la memoria interna del transporte y no representan un límite global de RAM.
El límite de `maxPlayers` no constituye una capacidad de rendimiento demostrada.

En la rama principal, los eventos de recursos requieren la capacidad negociada y la
sesión de la conexión. Los temas se registran por recurso y cada dirección admite
12 eventos por segundo. Cada VM comparte una cola de 16 entradas entre sus eventos.
El script de cliente se ejecuta en una VM local con el mismo watchdog y sin acceso
a las operaciones de mundo del dedicado. [Eventos del protocolo](PROTOCOL.md#eventos-de-recursos).

## Identidad y transporte

Se usa `IP_AllowWithoutAuth=1` para conexiones IP directas sin autoridad de certificados de
identidad. Se mantiene el transporte de GNS y sus mecanismos criptográficos predeterminados;
la conexión directa carece de certificados de servidor verificados por una autoridad de
VIMP. El modo privado autentica el acceso del jugador mediante invitaciones de un solo
uso y se dirige a entornos de confianza. [Invitaciones de acceso](INVITATIONS.md).

Los identificadores son monotónicos dentro de un objeto Server y no se reutilizan tras una
desconexión. No persisten entre procesos, no son globalmente únicos y no permiten restaurar
una sesión anterior por sí solos. La [reanudación](PROTOCOL.md#reanudación-de-una-sesión) exige una credencial temporal y una reserva válida. Reconectar explícitamente con connect crea una sesión distinta y limpia
su estado anterior. En el modo privado, el nombre debe coincidir con la invitación firmada.
El directorio administra sus propios tokens por servidor. El panel verifica sus credenciales
de operador y protege sus mutaciones con comprobaciones de origen y CSRF. [Panel de administración](PANEL.md).

## Límites pendientes

Quedan pendientes la defensa anti-cheat, la mitigación de DDoS, las cuotas por IP en el
transporte de juego, la reputación, el aislamiento de scripts en procesos y el despliegue de una cadena de firma de producción. El [actualizador de Windows](LAUNCHER.md#canal-de-actualización-para-windows-x64) se prueba con entregas firmadas de laboratorio.
Las conexiones que están negociando dentro de GNS antes del callback siguen sujetas a los
controles internos de esa biblioteca; las cuotas VIMP comienzan cuando la aplicación acepta.
La prueba local de dos clientes no mide resistencia frente a un atacante ni escalabilidad.

Las funciones públicas Server, Client y adaptadores requieren llamadas desde el hilo de
aplicación. Sus referencias deben vivir más que los objetos que dependen de ellas. El orden
usado por los ejecutables es la referencia de composición.

## Evolución

Antes de abrir un servicio a Internet, definir identidad y confianza del servidor, políticas
de exposición y despliegue, control de admisión por origen y supervisión de recursos. Añadir
pruebas probabilísticas de pérdida/reordenamiento, fuzzing con sanitizers y carga sostenida.
Las pruebas deterministas cubren pérdida total, retraso y respuestas reordenadas. La CI de
Linux ejecuta la suite nativa con AddressSanitizer y UndefinedBehaviorSanitizer.
[Informe de validación](VALIDATION.md).

Cualquier adaptador de videojuegos debe utilizar interfaces y materiales autorizados. Este
repositorio no contiene código filtrado, archivos de Rockstar ni ports de juegos.

## Fronteras de autoridad de VIMP

| Entrada | Decisión del servidor | Comprobación local |
|---|---|---|
| Cliente de juego | Control del jugador y asiento actual, simulación y publicación de posiciones | ClientCannotPublishWorldPositions, ActorActionsRequireAnAssignedPlayerOnTheServer, DriverLightsRequireCurrentSeatAndRejectPreviousOwner |
| Voz y estado privado | Permisos de voz revocables y selección de destinatario | VoiceRightsAreIndependentAndRevocable, ReplicatesBagOnlyToAuthorizedSession |
| Lua de cliente o recurso vecino | El gestor limita capacidades y comprueba la dependencia antes de la entrega | ClientScriptRunsCommandsWithNoWorldOrPrivateStorage, RoutesTypedEventsOnlyToDirectDependencies |
| Roleplay de referencia | Comandos reservados al anfitrión, comprobaciones de titularidad, suspensión y turno | vimp-roleplay-smoke |
| Operador web | Sesión del panel y comprobaciones de origen y CSRF en mutaciones | vimp-panel-smoke |
| Publicador de directorio | Credencial emitida para su propio servidor | vimp-directory-smoke |

El modo de juego abierto en loopback admite invitados. Para comprobar la identidad de acceso al juego se usa el modo privado. La configuración de prueba del anfitrión nunca debe exponerse como entrada de red.

### Archivos privados y registros

Usa una carpeta exclusiva de la cuenta de servicio, incluidos los ficheros auxiliares de SQLite, y mantenla fuera de los recursos descargables. El generador de claves y el servicio de directorio crean sus archivos nuevos con DACL protegida para el propietario en Windows y modo 0600 en POSIX. Revisa las ACL de archivos anteriores antes de reutilizarlos. La lectura de la clave rechaza enlaces simbólicos y múltiples enlaces físicos. En POSIX rechaza permisos de grupo o de terceros.

`GET /v1/admin/security` requiere sesión y devuelve hasta 100 grupos recientes entre 512 conservados. Los accesos correctos, cierres, fallos, límites de inicio y rechazos CSRF se agrupan por minuto, evento y actor. Los fallos de autenticación se atribuyen a anónimo. La actividad administrativa de `/v1/admin/overview` mantiene un historial separado y devuelve los últimos 40 cambios con hora Unix, operador, acción y destino. Ninguna de estas rutas necesita registrar contraseñas o tokens.

### Privacidad del cliente de referencia

El cliente de prueba necesita modo interactivo y selección expresa de `--voice-input` para abrir una entrada de voz. La moderación usa la identidad de la invitación dentro de la entrada privada. No se instala un controlador propio ni se necesita un identificador de hardware. En Windows MinGW se revisaron los fuentes propios, la lista de archivos y las importaciones directas con `llvm-readobj --coff-imports`. La referencia a `DeviceIoControl` procede de `libc++.a:operations.cpp.obj` y la de `GetAdaptersAddresses` de `libGameNetworkingSockets_s.a:steamnetworkingsockets_socketthread.cpp.obj`, trazadas con `llvm-nm -A -u`. El alcance es estático sobre esta compilación.

### Cuotas del operador y diagnóstico local

Una dependencia Lua fallida puede detener a quienes la necesitan. Ajusta [las cuotas](SCRIPTING.md#presupuestos-de-recursos-del-dedicado) en el dedicado según la medición del hilo en ese sistema. El límite de CPU se comprueba al retorno del tick y el contador de Lua es cooperativo. Ni el heap ni las operaciones nativas equivalen al consumo completo del proceso.

Usa el [inspector](SCENARIOS.md#inspector-de-sesiones-locales) solo en el equipo de desarrollo. Su URL efímera concede acceso a la sesión. Evita copiarla a registros o compartir el puerto. El servicio exige el host local esperado y el origen exacto para medir. Acepta una medición simultánea y un máximo de 128 bytes por solicitud de medición. Cerrar la consola finaliza el laboratorio según el procedimiento de la guía.

## Player enrollment and recovery

Only the local service operator may issue codes after verifying the user out of band. Follow the [directory procedure](DIRECTORY.md#player-lifecycle). The design uses expiring, single-use, account-bound codes and requires a new login after recovery, following [OWASP recovery guidance](https://cheatsheetseries.owasp.org/cheatsheets/Forgot_Password_Cheat_Sheet.html). Operator accounts and game invitations remain separate. Do not use display names as proof of ownership. A leaked unused code allows setting that account's password during its validity period. Issue a replacement immediately if delivery is uncertain.

## Managed admission policy

Private managed entries can require [list membership](PANEL.md#private-access-list). This filters names bound to valid invitation tickets. The issuing operator must verify who receives the ticket. A display name alone provides no proof of account ownership. Direct connections outside managed private mode do not acquire this protection.

The issuer reads current database rules. The dedicated reader samples bans, allowlist mode and members together every 250 ms plus database and scheduling latency. Enforcement is asynchronous. A committed edit can race admission until the next successful refresh. When the policy changes, the server disconnects newly denied players and expires their suspended sessions. A read failure pauses admission and resume while preserving live connections. A removed scope or missing schema prevents initial policy loading.

## Production review

Scope is defensive engineering and the regression cases in [the evidence index](BLOCK_08_EVIDENCE.md). This review covers application checks and deployment assumptions. It does not certify third-party software or a live public service.

| Boundary | Control and residual exposure |
|---|---|
| Direct multiplayer | [Session and traffic checks](NETWORKING.md) bind inputs to a connection and controlled entity, enforce state and sequence rules, and limit message sizes and rates. An IP connection alone supplies no trusted player or server identity. |
| Invitations and resume | [Invitations](INVITATIONS.md) and short-lived session reservations have distinct validation paths. Invalid and replayed resume credentials are tested. Private allowlisting still depends on secure ticket delivery and asynchronous policy refresh. |
| Player accounts | [PlayerAuth](../services/player_auth.py) uses salted verifiers, expiring grants, throttling, a current-salt check on login and session revocation on recovery. The operator is responsible for verifying the recovery recipient. A compromised delivery channel can expose the grant. |
| Operations | [Panel](PANEL.md) mutations require current permissions and CSRF checks. Audit and diagnostic data need restricted storage. Local database access remains privileged. |
| Resource execution | [Host limits](RESOURCE_SYSTEM.md) constrain scripts, messages and resource ownership. A long native operation is not preempted by the Lua instruction budget. Review packages before allowing execution. |
| Distribution | [Launcher](LAUNCHER.md) verifies its configured update policy and [resource distribution](SDK.md) uses its own trust configuration. The optional [DPAPI workflow](PRODUCTION_OPERATIONS.md#custodiar-una-clave-de-prueba-en-windows) protects a local signing seed at rest. Verification requires a separately trusted public key. An operator with access to the same Windows profile may be able to sign. Test keys establish no trust for a public channel. Protect and rotate production keys outside the repository. |
| Availability | Two separately enrolled [presence destinations](DIRECTORY.md#dos-directorios-independientes) can receive the same public counters. Audit both endpoints before enrollment. The [recovery procedure](DIRECTORY_RECOVERY.md) resets access on a new database. Protect backups and verify account holders before issuing replacement credentials. Test off-host recovery before relying on it. |
