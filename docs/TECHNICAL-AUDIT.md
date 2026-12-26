# Auditoría técnica de VIMP

**Comparación vigente del bloque 7.** La [matriz técnica](COMPETITIVE_MATRIX.md) recoge las mediciones actuales. Las previsiones y tareas de la auditoría original que sigue se conservan para rastrear su evolución. Consulta la [deuda actual](TECHNICAL_DEBT.md) antes de reabrirlas.

## Punto de partida histórico

**Base revisada** VIMP 0.1.10 Alpha, publicada el 13 de diciembre de 2026.
Cada incorporación debe funcionar a través de las herramientas existentes, incluir una
prueba que la ejecute y documentar sus límites.
[Código de la versión](https://github.com/ROCLIC/VIMP/tree/v0.1.10-alpha) · [Validación de la Alpha](VALIDATION.md).

| Área | Estado comprobado en VIMP 0.1.10 | Cambios posteriores y alcance pendiente |
|---|---|---|
| Transporte y sesiones | El dedicado usa UDP con GameNetworkingSockets. El protocolo 2 negocia capacidades, mide RTT, aplica cuotas y cierra sesiones de forma ordenada | Reconexión automática, sincronización temporal, medición bajo congestión y pruebas sostenidas entre máquinas |
| Replicación y movimiento | El servidor es autoritativo. El mundo simulado tiene jugadores, vehículos y objetos. El cliente interpola entidades y reconcilia su movimiento local | La rama principal añade replicación selectiva por zona y asientos para conductor y pasajeros durante una sesión. Quedan NPC, orientación, velocidad y estados de vehículo ampliados |
| Lua | Máquinas aisladas por recurso, manifiestos, dependencias, eventos locales, temporizadores y mensajes tipados entre dependencias directas | La rama principal añade Lua de cliente y compartido, eventos de red, comandos y exports. Quedan el reinicio individual y los permisos avanzados |
| Watchdog Lua | Cuota de memoria por VM, límite de instrucciones y plazo aproximado. Una excepción detiene el recurso y sus dependientes, libera objetos y deja activos los recursos independientes | La rama principal mide el tiempo por recurso y su memoria desde el SDK y el registro del dedicado. Queda desglosar el costo por llamada al anfitrión |
| Persistencia | El directorio y el panel guardan sus datos en SQLite | La rama principal añade SQLite asíncrono por recurso y recupera la posición de la flota simulada. Queda la persistencia de personajes y del estado ampliado del vehículo |
| Launcher | Conexión directa, directorio, búsqueda con tildes e invitaciones. Conserva la selección visible al filtrar y volver a consultar | La rama principal añade favoritos e historial. Quedan la actualización y verificación de recursos instalables |
| Operación y SDK | El panel supervisa el dedicado local y gestiona el directorio e invitaciones. El SDK genera y valida recursos | Gestión de jugadores y sanciones, permisos por rol, métricas y trazas de recursos |
| Rendimiento | La Alpha cerró limpiamente 64 sesiones en loopback con 61 jugadores en movimiento. La réplica negociada admite 64 entidades por estado completo | Carga de movimiento por escenarios, métricas de CPU, memoria, tráfico y retraso del ciclo |
| Interfaz e integración | El contrato del adaptador funciona con el mundo simulado y separa juego, transporte y herramientas de operador | Interfaz web de juego y una vía autorizada para probar el adaptador en GTA VI en PC |

## Orden de trabajo

1. **Medir sesiones.** La rama principal incluye una prueba de hasta 1.000 clientes en
   loopback con mediciones de RTT, CPU, memoria y tiempo del ciclo. La prueba de movimiento
   sigue siendo independiente. [Método y resultados](BENCHMARK_RESULTS.md).
2. **Ampliar los recursos.** La rama principal incorpora scripts de cliente y compartidos a los
   manifiestos y eventos de red negociados con registro de temas y cuotas. El puerto prueba el recorrido
   de ida y vuelta y consulta el marcador mediante un comando local y un export.
   Quedan las ampliaciones del ciclo de vida y de permisos de los recursos.
   [API Lua](SCRIPTING.md#eventos-de-red).
3. **Guardar datos de los recursos.** La rama principal incorpora un adaptador SQLite
   con alcance por recurso y operaciones asíncronas. La prueba reinicia el dedicado y
   verifica valores de dos recursos con la misma clave.
   [API de persistencia](SCRIPTING.md#persistencia-de-recursos).
4. **Mejorar el launcher.** La rama principal guarda favoritos e historial por usuario y
   reutiliza la búsqueda y la conexión directa. La prueba comprueba ambos al reiniciar
   el launcher. [Guía del launcher](LAUNCHER.md).
5. **Ampliar la simulación y la operación.** La relevancia de entidades y la supervisión de
   la nueva capacidad pasan pruebas de integración. Queda medir movimiento en varias zonas
   activas y en máquinas distintas. [Progreso de ingeniería](DEVELOPMENT_PROGRESS.md).

La preparación para GTA VI se valida contra el [contrato del adaptador](ADAPTER.md).
Las pruebas en el motor simulado cubren la infraestructura y el comportamiento de los recursos.
