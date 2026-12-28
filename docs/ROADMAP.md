# Hoja de ruta

VIMP tiene como destino servidores personalizados y comunidades de roleplay para GTA VI.
La Alpha independiente comprueba el núcleo con un mundo simulado. Cada versión requiere
pruebas y documentación. La capacidad de jugadores se determinará mediante medición.

[Plan de implementación por bloques](IMPLEMENTATION_PLAN.md) · [Matriz de compatibilidad](COMPATIBILITY_MATRIX.md) · [Punto exacto de reanudación](NEXT_ACTIONS.md).

## Evolución de los quince sistemas

[Auditoría de entrada](MASTER_AUDIT.md#revisión-de-evolución) · [criterios y notas](QUALITY_SCORECARD.md) · [registro](DEVELOPMENT_PROGRESS.md) · [validación](VALIDATION.md#evolución-de-ingeniería).

Cada fila define la siguiente entrega y su prueba de aceptación R. Para cerrar un sistema se exigen además los demás controles de la tabla de calidad. Mantener el orden de fases. Las pruebas y la documentación acompañan a cada entrega.

| Fase y sistema | Implementación a conservar y archivos de intervención | Riesgo o dependencia | Entrega y condición de aceptación |
|---|---|---|---|
| 1.1 Core | engine/core/core.cpp y core.hpp, tests/core_tests.cpp | Un callback puede cerrar y reentrar en el bucle | Detener sin invocar más callbacks, contar el tick completado y permitir reinicio tras una excepción |
| 1.2 UDP | engine/networking/ping_tracker.hpp, client/client.cpp, server/server.cpp, tests/transport_conditions.py | GNS admite reordenamiento y se renueva la conexión | Aceptar cada Ping reciente una vez, expirar ante repeticiones, medir caudal y variación de RTT en local |
| 1.3 Protocolo | engine/protocol/protocol.hpp y protocol.cpp, tests/protocol_tests.cpp | Cambio accidental de identificadores | Fijar los 26 valores, mutar cabeceras y cuerpos, mantener sesiones cruzadas con la versión anterior |
| 2.4 Entidades | engine/entities/entity_store.cpp, server/world_checkpoint.cpp | Reuso de identificadores de EnTT | Restaurar, destruir y recrear, comprobar que referencias caducadas nunca actúan sobre otra entidad |
| 2.5 Sincronización | engine/synchronization/world_assembly.cpp e interest.cpp | Dependencia de línea base y visibilidad | Comparar estado final con el servidor en 16, 64 y 256 entidades bajo pérdida y reordenación |
| 2.6 Adaptadores | adapters/interface, adapters/mock/server_provider.cpp | Semántica de coordenadas y capacidades opcionales | Probar arranque, rechazo de capacidad ausente y cierre con el mismo contrato, mantener bloqueada la integración externa |
| 3.7 Lua | engine/scripting/script_runtime.cpp, tests/lua_matrix.py | Presupuestos y presión de memoria | Medir 100 reinicios, aislar un recurso agotado y verificar que otro sigue recibiendo eventos |
| 3.8 Recursos | engine/resources/resource_manager.cpp, sdk/packages.hpp | Mezcla de versiones durante un fallo | Interrumpir una actualización de una dependencia y recuperar un conjunto íntegro verificable |
| 3.9 SDK | sdk/resource_tool.cpp, sdk/manifest_audit.cpp, sdk/editor | Divergencia de diagnósticos | Desde una instalación limpia crear, comprobar y ejecutar un recurso externo. Comparar diagnósticos de CLI y editor para reutilizarlos en Script Studio |
| 4.10 Launcher | launcher/windows_main.cpp, windows_update.cpp, setup/Installation.cs | Distribución sin firma definitiva | Probar actualización interrumpida y recuperación de perfiles en Windows limpio con artefacto revisado |
| 4.11 Directorio | services/directory_store.py y presence_agent.py | Identidad declarada y caducidad | Rechazar presencia antigua y comprobar que cambiar de extremo obliga a verificar de nuevo |
| 4.12 Panel | services/panel_api.py, panel_roles.py, managed_server.py | Escritura sin auditoría o doble ejecución | Simular auditoría inaccesible durante un reinicio y acreditar denegación o recuperación trazable |
| 5.13 Cuentas | services/player_auth.py y operator_auth.py | Revocación y privilegios cruzados | Con dos sesiones, recuperar la cuenta e invalidar ambas sin invalidar otra cuenta |
| 5.14 Persistencia | engine/resources/resource_database.cpp, scripts/resource_backup.py | Contención y confirmación parcial | Interrumpir migración de recibos y restaurar sin duplicar operaciones. Contrastar proveedores bajo idéntico contrato |
| 6.15 QA y guías | tests/compatibility.py, .github/workflows/build.yml, docs/VALIDATION.md | Evidencia antigua o autocruce | Exigir referencia real por versión publicada y contrastar guías, recuperación y CI sobre el mismo cambio |

## Prioridades de la rama principal

La [auditoría de expansión](EXPANSION_AUDIT.md) dio lugar a la licencia y a una serie de incrementos en las doce fases. La reproducción de NUI en Windows identificó dos fallos de cierre ya corregidos. Consulta el [estado y trabajo restante](EXPANSION_AUDIT.md#seguimiento-de-la-expansión). S36-05, G11 y G12 siguen abiertos. Consultar la [segunda revisión por fase](DEVELOPMENT_PROGRESS.md#segunda-revisión-de-los-quince-sistemas) para los riesgos pendientes.

1. Mantener la [matriz de pruebas](BLOCK_08_CHECKLIST.md) en Windows y Linux. Comparar las mediciones de carga con escenarios prolongados en equipos separados antes de recomendar una frecuencia.
2. Validar la operación distribuida con identidades de confianza, recuperación de datos y seguimiento de incidentes. La publicación en dos directorios cubre la presencia.
3. Probar un canal de actualizaciones con claves de producción bajo custodia del operador. Definir cómo admitir, revisar y revocar editores antes de abrir el catálogo.
4. Validar el adaptador del juego cuando haya una versión de PC compatible y una interfaz autorizada. La [simulación](ADAPTER.md) permite continuar con las pruebas independientes.

La [ventana de recursos en Windows](SDK.md#ventana-nativa-del-sdk-en-windows) se puede iniciar desde el SDK y desde el [launcher preparado](SDK.md#roleplay-local-en-el-launcher). Queda validar su distribución firmada y la experiencia en equipos de usuarios. El [ensayo de capacidad de los recibos](RECEIPT_CAPACITY.md) sitúa la reserva global y la restauración entre los requisitos del archivo de compraventas.

## Estado de la plataforma

El dedicado UDP sincroniza jugadores, vehículos y objetos en el mundo simulado.
El paquete público incluye cliente de consola y launcher de Windows con conexión directa
y directorio. El panel de operador supervisa servidores locales y administra invitaciones.
[Arquitectura](ARCHITECTURE.md) · [Panel](PANEL.md).

El puerto demuestra cómo cargar recursos Lua con dependencias, leer opciones por recurso
y programar acciones a partir de la ocupación. La Alpha 0.1.10 incorpora eventos
por jugador, mensajes entre recursos y búsqueda en el launcher.
[Recursos](RESOURCES.md) · [API Lua](SCRIPTING.md) · [Launcher](LAUNCHER.md).

La rama principal añade scripts de cliente y compartidos, eventos de red con cuotas,
comandos locales, exports y persistencia de recursos en SQLite. El launcher también conserva
favoritos e historial local. Los próximos incrementos contemplan recursos actualizables y más
cobertura de persistencia. El adaptador de GTA VI
deberá comprobarse con interfaces autorizadas y pruebas en el juego.
[Contrato del adaptador](ADAPTER.md) · [Lua de cliente](RESOURCES.md#lua-en-el-cliente).

La [auditoría técnica](TECHNICAL-AUDIT.md) registra las funciones comprobadas y el orden de trabajo.
La relevancia por observador, la recepción por lotes y el analizador de manifiestos de la rama
principal se detallan con sus pruebas en el [progreso de ingeniería](DEVELOPMENT_PROGRESS.md).

## Hitos

| Versión | Alcance | Criterio de salida |
|---|---|---|
| 0.0.1 | Núcleo y servidor dedicado | Compilar, handshake real con dos clientes, RTT, límites y cierre probado |
| 0.0.2 | Protocolo y sesiones avanzadas | Negociación de capacidades, reconexión definida, errores y pruebas de pérdida/latencia |
| 0.0.3 | Sincronización de posiciones | Snapshots autoritativos del mock y límites de frecuencia/tamaño |
| 0.0.4 | Sistema de entidades | EnTT, ciclo de vida, creación/destrucción y referencias generacionales |
| 0.0.5 | Predicción e interpolación | Historial acotado y pruebas deterministas de reconciliación |
| 0.0.6 | Vehículos y objetos simulados | Autoridad, propiedad y actualizaciones de objetos del mock |
| 0.0.7 | Motor Lua | Lua y sol2, límites de ejecución y API documentada |
| 0.0.8 | Sistema de recursos | Manifiestos, dependencias, carga/descarga y aislamiento de fallos |
| 0.0.9 | SDK de desarrolladores | Contratos públicos versionados, ejemplos reales y compatibilidad |
| 0.1.0 | Alpha funcional independiente | Escenario completo con mock, pruebas de carga y distribución reproducible |
| 0.1.1 | Launcher nativo para Windows | Conexión a un servidor por dirección y puerto, entrada validada y ciclo de vida del cliente |
| 0.1.2 | Directorio de servidores | Enrolamiento, presencia con caducidad y consulta desde el launcher |
| 0.1.3 | Panel y autenticación de operadores | Sesiones revocables, registro, presencia y retirada de servidores |
| 0.1.4 | Autenticación por invitación | Identidad de juego y validación al entrar en un servidor protegido |
| 0.1.5 | Operación y preparación del adaptador | Administración local verificable, directorio editable, escenario opcional y paquetes Windows/Linux |
| 0.1.6 | Replicación ampliada | Hasta 64 entidades por estado, recuperación de fragmentos incompletos y compatibilidad con el formato anterior |
| 0.1.7 | Tráfico de sincronización | Menos envíos en reposo, codificación compartida y recuperación tras pérdida con clientes de distintas versiones |
| 0.1.8 | Primer escenario por perfil | Selección de recursos y dependencias, puerto simulado, paquetes con guía de arranque y prueba real del cliente |
| 0.1.9 | Reglas de escenario configurables | Sesiones de jugador en Lua, opciones por recurso y temporizadores comprobados en el puerto |
| 0.1.10 | Eventos de sesión y búsqueda de servidores | Entrega ordenada de entradas y salidas, mensajes entre recursos del puerto y selección estable en el launcher |
| 0.1.11 | Roleplay local y cuentas vinculadas | Launcher portátil, ventana de recursos, servidor temporal y compraventas autenticadas |
| Cuando exista una vía autorizada | Adaptador para GTA VI | Viabilidad técnica y legal verificada, entorno de integración permitido y pruebas verificables |

## Avance 0.1.0 y siguientes incrementos

La versión 0.0.2 implementa negociación de capacidades reales, códigos de error conservados
por el cliente, reconexión con sesión nueva y ventana de 64 muestras de RTT. Incluye pruebas
deterministas de reordenamiento, caducidad, latencia inyectada y pérdida total de paquetes.
La validación por plataforma se registra en `VALIDATION.md`.

La versión 0.0.3 publica snapshots de posiciones autoritativas del adaptador simulado y los
muestra en los clientes. Conserva la compatibilidad con 0.0.2 mediante una capacidad opcional.
La versión 0.0.4 incorpora EnTT y el ciclo de vida de entidades con referencias generacionales.
Los snapshots completos comunican altas y bajas. La 0.0.5 añade interpolación remota y
predicción para un jugador simulado con corrección del servidor. La 0.0.6 añade vehículos
y objetos tipados, sus posiciones compartidas y control de conducción exclusivo.
La 0.0.7 habilita scripts Lua de servidor con acceso acotado a objetos propios. La 0.0.8
carga paquetes con manifiesto y dependencias. La 0.0.9 incluye una herramienta para crear
y ejecutar recursos localmente, con esquema JSON y documentación. La 0.1.0 añade control
manual del mundo simulado y una prueba corta de 16 sesiones en loopback, ocho de ellas
con personajes. Para estimar capacidad sostenida queda pendiente medir CPU, memoria
y colas bajo condiciones de red externas.

El directorio, la autenticación por invitación y la administración local ya tienen flujos
comprobados. La [guía del adaptador](ADAPTER.md) describe el contrato y las pruebas que se
deben repetir al incorporar una integración autorizada. La capacidad sostenida, la
identidad del servidor en redes públicas y la firma de distribución conservan sus propios
criterios de validación.
