# Catálogo técnico de VIMP · bloque 1

La revisión funcional se fija en [`01e2c0b`](https://github.com/ROCLIC/VIMP/tree/01e2c0b06701d103e06862be70ee35f03da1192d).
La [Alpha 0.1.10](https://github.com/ROCLIC/VIMP/releases/tag/v0.1.10-alpha) es la base de
distribución. El catálogo incluye los incrementos posteriores registrados en `main`.
Las referencias a pruebas describen su alcance en loopback, procesos locales o entorno de CI.

**Clases de capacidad.** Verificada indica ejecución con evidencia. Simulada indica ejecución
con entidades y adaptador propios. Parcial indica un recorrido incompleto. Experimental
indica una función de laboratorio con un alcance específico de ese entorno. Documentada
indica una función con descripción pendiente de implementación. Ausente indica ausencia
en el árbol revisado. No verificable indica evidencia insuficiente para la afirmación concreta.
Estas clases describen las capacidades. Los estados de cierre pertenecen a la
[lista del bloque 1](BLOCK_01_CHECKLIST.md).

## Motor, protocolo y simulación

| Capacidad | Clase | Código y evidencia | Alcance y límites |
|---|---|---|---|
| Configuración, ciclo y reloj | Verificada | [Carga y límites](../engine/core/config.cpp) · [Ciclo](../engine/core/core.cpp) · [Pruebas](../tests/core_tests.cpp) | JSON acotado, IPv4 y tiempos validados. El ciclo usa tiempo monotónico |
| Transporte UDP y vida de conexiones | Verificada | [Runtime](../engine/networking/runtime.cpp) · [Dedicado](../server/server.cpp) · [Pruebas](../tests/network_tests.cpp) | Runtime GNS por proceso, recepción por lotes, cierre con drenaje y ventanas de cuota en la aplicación |
| Protocolo binario y negociación | Verificada | [Especificación](PROTOCOL.md) · [Codec](../engine/protocol/protocol.cpp) · [Pruebas](../tests/protocol_tests.cpp) | Protocolo explícito y acotado, versionado y capacidades opcionales. Los casos prueban entradas truncadas y compatibilidad entre formatos |
| Sesión, latencia y reconexión | Verificada | [Cliente](../client/client.cpp) · [Ventana de RTT](../engine/networking/ping_tracker.hpp) · [Pruebas](../tests/network_tests.cpp) | Admisión, plazos, cierre, RTT con reloj local y reasignación de sesión al conectar de nuevo |
| Restauración automática de sesión | Ausente | [Contrato actual](SECURITY.md#identidad-y-transporte) | Se usa una sesión nueva al reconectar |
| Entidades e identificadores | Simulada | [Almacén EnTT](../engine/entities/entity_store.cpp) · [Pruebas](../tests/entity_tests.cpp) | Identificadores generacionales, posición y tipos de objeto, jugador y vehículo |
| Adaptador y escenarios reproducibles | Simulada | [Contrato](../adapters/interface/game_adapter.hpp) · [Escenario](../adapters/mock/mock_scenario.cpp) · [Guía](ADAPTER.md) | El dedicado puede inicializar un mundo vacío o de demostración con recursos propios |
| Adaptador de GTA VI | Documentada | [Contrato](ADAPTER.md) · [Hoja de ruta](ROADMAP.md) | Integración futura condicionada a una vía autorizada y su propia validación |
| Estados fragmentados y recuperación | Simulada | [Ensamblado](../engine/synchronization/world_assembly.cpp) · [Pruebas](../tests/world_assembly_tests.cpp) · [Pérdida en el transporte](../tests/network_tests.cpp) | Una vista se publica cuando queda completa. Una instantánea posterior recupera pérdidas |
| Relevancia espacial y caché de vistas | Simulada | [Selección](../engine/synchronization/interest.cpp) · [Pruebas](../tests/network_tests.cpp) · [Mediciones](BENCHMARK_RESULTS.md) | Cuadrícula, margen de salida y prioridad de entidades controladas dentro del límite negociado |
| Interpolación, predicción y reconciliación | Simulada | [Interpolación](../engine/synchronization/interpolation.cpp) · [Movimiento](../engine/synchronization/motion.cpp) · [Pruebas](../tests/position_tests.cpp) | Posiciones remotas interpoladas con tiempo de llegada. Pasos locales confirmados por el dedicado |
| Flota, conductor y pasajeros | Simulada | [Contrato de asientos](PROTOCOL.md#entrada-salida-y-pasajeros) · [Prueba con clientes](../tests/vehicle_seating_smoke.py) | Cambios de asiento durante la misma sesión. Tres pasajeros por vehículo. Posición compartida, con orientación y velocidad en el trabajo pendiente del bloque 2 |
| Persistencia de posición de flota | Simulada | [Almacén](../server/vehicle_position_store.cpp) · [Pruebas del almacén](../tests/vehicle_position_store_tests.cpp) · [Reinicio del dedicado](../tests/vehicle_fleet_smoke.py) | SQLite guarda coordenadas de vehículos de demostración en segundo plano |
| Terminal y cliente sin interfaz | Verificada | [Entrada de consola](../client/console_input.cpp) · [Prueba CLI](../tests/cli_smoke.py) · [Carga](../tests/load_smoke.py) | Conexión directa, observación y control interactivo del mundo simulado |

## Recursos, herramientas y operaciones

| Capacidad | Clase | Código y evidencia | Alcance y límites |
|---|---|---|---|
| Carga de recursos y dependencias | Verificada | [Gestor](../engine/resources/resource_manager.cpp) · [Pruebas](../tests/resource_tests.cpp) · [Esquema](../sdk/resource.schema.json) | Selección, orden, aislamiento de fallos y paradas de dependientes. El reinicio individual sigue en el bloque 3 |
| Lua de servidor, cliente y compartido | Verificada | [Runtime](../engine/scripting/script_runtime.cpp) · [Pruebas](../tests/script_tests.cpp) · [Puerto simulado](../tests/cli_smoke.py) | VMs por recurso y exposición de funciones por ámbito. Los recursos de cliente y servidor se ejecutan en sus propios procesos |
| Eventos, comandos, exports y temporizadores | Verificada | [API](SCRIPTING.md) · [Pruebas de recursos](../tests/resource_tests.cpp) · [Eventos en red](../tests/network_tests.cpp) | Mensajes tipados, cuotas, temas registrados y operaciones entre dependencias con alcance definido |
| Watchdog y perfil de Lua | Verificada | [Runtime](../engine/scripting/script_runtime.cpp) · [Pruebas](../tests/script_tests.cpp) · [Perfil en el dedicado](../tests/resource_profile_smoke.py) | Límites de memoria e instrucciones y mediciones de ejecución por recurso |
| SQLite de recursos | Verificada | [Trabajador de almacenamiento](../engine/resources/resource_database.cpp) · [Prueba de reinicio](../tests/resource_storage_smoke.py) | Operaciones asíncronas por espacio de nombres. Persistencia de personajes y economía en bloques posteriores |
| Ejemplos de órbita y puerto | Simulada | [Órbita](../examples/resources/orbit/main.lua) · [Manifiesto del puerto](../examples/scenarios/harbor/resources/harbor-beacon/resource.json) · [Prueba CLI](../tests/cli_smoke.py) | Movimiento de objetos y coordinación entre scripts usando el adaptador simulado |
| SDK y análisis de manifiestos | Verificada | [Herramienta](../sdk/resource_tool.cpp) · [Analizador](../sdk/manifest_audit.cpp) · [Prueba](../tests/sdk_smoke.py) | Crear, validar, perfilar y analizar manifiestos de forma estática. La migración general de recursos requiere el bloque 3 |
| Directorio y presencia de servidores | Verificada | [Servicio](../services/directory_server.py) · [SQLite](../services/directory_store.py) · [Agente](../services/presence_agent.py) · [Integración](../tests/directory_smoke.py) | Enrolamiento, consulta, autenticación del anuncio y retirada tras el cierre. El despliegue remoto requiere validar su entorno |
| Panel y supervisión local | Verificada | [Rutas](../services/panel_api.py) · [Supervisor](../services/managed_server.py) · [Interfaz](../services/panel/app.js) · [Pruebas](../tests/managed_smoke.py) | Operadores autenticados, control del dedicado, estado, configuración e invitaciones. Los permisos granulares y moderación están en bloques posteriores |
| Invitaciones al dedicado | Verificada | [Dedicado](../server/join_tickets.cpp) · [Emisor](../services/game_invite.py) · [Integración](../tests/invite_smoke.py) | Modo privado con invitaciones de uso acotado. Se conserva el alcance de confianza definido en la guía |
| Launcher nativo de Windows | Verificada | [Ventana](../launcher/windows_main.cpp) · [Directorio](../launcher/windows_directory.cpp) · [Marcadores](../launcher/windows_bookmarks.cpp) · [Prueba gráfica](../tests/launcher_smoke.py) | Conexión directa, búsqueda del directorio, favoritos, historial e invitaciones |
| Paquetes para Windows y Linux | Parcial | [Reglas de instalación](../CMakeLists.txt) · [Paquete Linux](../scripts/package_linux.sh) · [Alpha pública](https://github.com/ROCLIC/VIMP/releases/tag/v0.1.10-alpha) | Distribución y sumas de verificación disponibles. Firma y actualización gestionada por launcher por verificar |
| Sitio público y publicación | Verificada | [Portada](https://vimp-roclic.pages.dev/) · [Guía del puerto](https://vimp-roclic.pages.dev/puerto/) · [Publicación independiente](https://vimp-roclic.pages.dev/documentacion/portal/) | Descargas y documentación del proyecto. El posicionamiento de búsquedas depende de medición externa |
| Auditoría, marcas y puerta de calidad | Verificada | [Puerta](../scripts/check_blocks.py) · [Marcas](../scripts/check_source_marks.py) · [Regresiones](../tests/block_gate_test.py) | El control comprueba el orden, los estados, las referencias y la revisión del informe independiente. El cierre depende de la evaluación del contenido |
| Laboratorio de carga | Experimental | [Bots](../tests/load_bots.cpp) · [Procesos separados](../tests/load_dedicated.py) · [Mediciones](BENCHMARK_RESULTS.md) | Pruebas locales de sesión y movimiento. Cambian población, duración y carga según el ensayo |
| Capacidad sostenida en Internet | No verificable | [Límites del banco](BENCHMARK_RESULTS.md) · [Criterios de escala](BLOCK_05_CHECKLIST.md) | Requiere repetir escenarios entre máquinas, con pérdida, ancho de banda y métricas de cola controlados |
| NUI de juego, voz de proximidad y sistema de economía | Ausente | [Targets actuales](../CMakeLists.txt) · [Criterios de recursos y voz](BLOCK_03_CHECKLIST.md) · [Criterios de roleplay](BLOCK_04_CHECKLIST.md) | Planificados como entregas independientes con su propio control de entrada y salida |

## Configuración, compilación e historial

- El [perfil del dedicado](../configs/server.json) fija `127.0.0.1:30120`, 32 plazas,
  30 ticks/s, 10 estados/s, heartbeat de 1.000 ms, timeout del cliente de 10.000 ms
  y handshake de 5.000 ms. El [valor de interés](../engine/core/config.hpp) `0` usa
  difusión común. Se habilita explícitamente en escenarios de prueba de relevancia.
- Los [presets](../CMakePresets.json) separan Windows MSVC, Windows MinGW y Linux.
  [CMake](../CMakeLists.txt) usa C++23 y targets de biblioteca separados del ensamblaje
  de ejecutables. La [CI](../.github/workflows/build.yml) compila Windows MSVC y
  Ubuntu, ejecuta las suites, prueba la instalación Linux y ejecuta ASan y UBSan.
- Los [avisos](../THIRD_PARTY_NOTICES.md) distinguen dependencias directas, transitivas y
  de prueba. El [manifest](../vcpkg.json) fija el baseline y la
  [configuración](../vcpkg-configuration.json) registra la receta superpuesta.
- Desde `0.1.10 Alpha`, primero se añadieron [Lua de cliente y eventos](https://github.com/ROCLIC/VIMP/commit/ce8a087)
  y [SQLite por recurso](https://github.com/ROCLIC/VIMP/commit/65aa821), después
  [relevancia](https://github.com/ROCLIC/VIMP/commit/ceac008),
  [persistencia de flota](https://github.com/ROCLIC/VIMP/commit/1d805eb) y
  [asientos durante una sesión](https://github.com/ROCLIC/VIMP/commit/97aa1e4).
  La [hoja de ruta](ROADMAP.md) describe por separado las entregas pendientes.
