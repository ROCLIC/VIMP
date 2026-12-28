# VIMP · Auditoría de expansión, fase 0

## Punto de partida

Revisión `28a6c83638dbd4060086ae2c94195d058049fd31`, sin cambios locales, igual a `origin/main`. Inventario de 460 archivos versionados, 457 legibles como texto. Se contrastaron estructura, puntos de entrada, dependencias, contratos, referencias y pruebas con el [diagnóstico anterior](MASTER_AUDIT.md) y el [registro del bloque 8](BLOCK_08_CHECKLIST.md). El inventario se hizo sobre todo el árbol y la revisión manual por módulo fue selectiva. No es una auditoría legal de titularidad ni una certificación de producción.

La [compilación de entrada](https://github.com/ROCLIC/VIMP/actions/runs/52066706585) terminó correctamente en Windows MSVC y Linux. Las ejecuciones de almacenamiento y recuperación entre sistemas también constaban como correctas. Se contrastó la [evidencia de ScriptGuard](validation/scriptguard-ci.json) con la revisión funcional bf02ee4. Antes del cambio pasaron localmente las pruebas de procedencia instalada, SDK, repositorio y puente NUI (4/4), el control de marcas (278 archivos) y los once casos del verificador de bloques. Se distingue esta comprobación de los resultados históricos.

## Estado por módulo

| Área y evidencia | Estado y límite observado |
|---|---|
| Núcleo, configuración y entidades · `engine/core`, `engine/entities`, `tests/entity_tests.cpp` | Implementados y probados en el mundo simulado. El registro y los ciclos de vida no demuestran compatibilidad con entidades del juego. |
| Adaptadores · `adapters/interface`, `adapters/mock` | Contratos y proveedor simulado implementados. Adaptador oficial bloqueado externamente. Cámara, audio e interfaces del juego quedan sin validar. |
| Dedicado, cliente y red · `server/server.cpp`, `client/client.cpp`, `engine/networking`, `engine/protocol`, `engine/synchronization` | UDP, sesiones, recuperación, interés, movimiento y vehículos probados en laboratorio. La capacidad sostenida y la identidad del servidor en Internet siguen parciales. No se infieren cifras WAN de los bots. |
| Recursos, Lua y herramientas · `engine/resources/resource_manager.cpp`, `engine/scripting/script_runtime.cpp`, `sdk/resource_tool.cpp` | Manifiestos, dependencias, permisos, eventos, exports, límites y CLI implementados. Los límites de Lua no cubren toda la memoria externa y el coste de llamadas nativas. Otros lenguajes tienen diseño documentado, sin motor entregado. |
| ScriptGuard y catálogo · `sdk/guard_core.py`, `sdk/guard_authority.py`, `sdk/scriptguard.py`, `engine/resources/script_guard.cpp` | Cifrado, firmas, concesiones, transferencia, revocación y operación offline probados con identidades de laboratorio. El contrato de pago es solo una interfaz. No hay cobro real, tienda pública ni servicio redundante desplegado. |
| NUI · `sdk/nui_preview.py`, `sdk/nui_host.hpp`, `tests/nui_bridge_smoke.py` | Puente web y ejemplos comprobados fuera del juego. La integración general del navegador en el cliente es parcial. Un fallo histórico de Windows al rechazar un origen no se reprodujo en la entrada. Mantener el rechazo y el tiempo de espera actuales hasta establecer la causa. |
| Voz · `engine/voice`, `tests/voice_tests.cpp` | Opus, mezcla, proximidad y enrutamiento implementados. Salas con permisos completos y sesiones con dispositivos físicos en equipos independientes no acreditadas de extremo a extremo. |
| Personajes y economía · `examples/roleplay/resources`, `tests/roleplay_smoke.py` | Dieciocho módulos de referencia con operaciones Lua y persistencia. La etiqueta de cuenta del ejemplo no autentica al jugador. No constituyen una economía de producción con comercio concurrente verificado. |
| Panel y moderación · `services/panel_roles.py`, `services/panel_api.py`, `services/managed_server.py` | Roles, controles, registros, supervisión y moderación probados. Investigación de casos y operación distribuida completa pendientes de validación. |
| Launcher e identidad · `launcher/windows_main.cpp`, `launcher/windows_update.cpp`, `services/directory_store.py` | Directorio, perfiles, favoritos, recuperación y comprobación de actualizaciones implementados en laboratorio. Faltan custodia de producción y validación entre redes reales. |
| Datos y recuperación · `engine/resources/resource_database.cpp`, `scripts/resource_backup.py`, `.github/workflows/storage.yml` | SQLite y proveedores SQL opcionales con pruebas de contrato. La recuperación entre plataformas usa datos de prueba. Falta medir tiempos sobre infraestructura de destino. |
| Seguridad, carga y compatibilidad · `tests/isolated_udp.sh`, `tests/profile_udp.py`, `tests/compatibility.py` | Ensayos aislados, límites, validación y recuperación disponibles. Protección de infraestructura frente a DDoS y pruebas WAN prolongadas requieren un entorno autorizado. |
| Distribución · `CMakeLists.txt`, `THIRD_PARTY.md`, `tests/install_provenance_smoke.py` | Necesita corrección. La raíz y la instalación no contienen condiciones generales para el código de VIMP. Sí contienen avisos MIT y OFL de terceros. Las licencias de recursos de ScriptGuard no resuelven el permiso de uso del motor. |

## Bloque 8 y primer incremento

**S36-05** exige ejecutar el adaptador sobre una versión de PC compatible por un mecanismo autorizado. Solo existen las interfaces y el proveedor simulado. **G12** exige cerrar y contrastar el informe final con todos los requisitos satisfechos. Sigue pendiente mientras falte S36-05. Los resultados de entrada son 27/28 y 11/12. No se sustituye esta evidencia por una simulación.

Primer incremento recomendado por la decisión del titular y la carencia de distribución detectada en la auditoría anterior: declarar las condiciones del código de VIMP, trasladarlas a cada instalación y probar que los avisos de terceros se conservan byte a byte. Revisar las instrucciones de personalización y las diferencias entre licencias de código, binarios y recursos. Mantener los artefactos históricos y sus hashes. No cambiar protocolo, adaptadores, bases de datos, lógica Lua, credenciales ni versiones de dependencias. Abrir la revisión funcional G11 para el cambio de empaquetado y comprobar el cierre sin alterar los controles anteriores.

Dependencias de compilación y distribución en [avisos de terceros](../THIRD_PARTY_NOTICES.md), `vcpkg.json`, `CMakePresets.json` y `sdk/guard-requirements.txt`. El siguiente diagnóstico técnico recomendado es reproducir el cierre HTTP durante el rechazo NUI en Windows con cuerpos de petición fragmentados, manteniendo los controles de origen y las aserciones del cliente.

## Resultado del incremento de distribución

La versión funcional a8b5416 deja constancia del [permiso comunitario y la reserva del código fuente](../LICENSE.md). Las instalaciones oficiales se pueden usar sin solicitar un permiso individual. Los recursos de autoría independiente conservan su titularidad. El permiso sobre la salida destinada a personalización de los generadores no incluye sus plantillas originales. Las versiones ya distribuidas conservan su historial y las autorizaciones válidas previas. Estos términos expresan las condiciones de uso. No impiden físicamente copiar archivos accesibles.

Se crearon LICENSE.md y este diagnóstico. Se modificaron CMakeLists.txt y tests/install_provenance_smoke.py para instalar y contrastar los avisos originales y validar los enlaces. Se actualizaron README.md, CHANGELOG.md, THIRD_PARTY.md, examples/roleplay/README.md y las guías ALPHA, DEVELOPMENT, PANEL, SDK y SCRIPTGUARD. El cambio de estado queda registrado en MASTER_AUDIT, ROADMAP, BLOCK_STATUS, BLOCK_08_CHECKLIST, DEVELOPMENT_PROGRESS y VERIFICATION_REPORT. No se modificaron binarios publicados, dependencias, formatos, módulos de ejecución ni esquemas de datos.

La compilación incremental de Windows x64 con LLVM-MinGW volvió a configurar CMake sin advertencias nuevas. La regresión local pasó los 52 casos de CTest en 429,61 segundos. Los informes nativos registraron 349 pruebas sin fallos ni omisiones. Tras precisar el alcance comunitario se repitió vimp-install-provenance-smoke y se compararon raíz, instalación y ZIP de desarrollo. Los tres conservan la huella SHA-256 de LICENSE.md, `1d363df34a366cc256b4c2a0949f1ed5d2a623b7e2d623f027684873de8f6db7`. Se contrastaron con la base los archivos MIT, OFL y THIRD_PARTY_NOTICES.md. Desde una instalación nueva se ejecutaron quickstart, check y check-client sobre el recurso temporal piloto. Las validaciones pasaron. También pasaron las pruebas del control de bloques (11/11) y las marcas de 278 archivos. La [revisión funcional](VERIFICATION_REPORT.md#auditoría-independiente-del-bloque-08) cubre el empaquetado. No se midió el rendimiento del servidor de nuevo como criterio de licencia, ya que no cambió su ruta de ejecución.

## Seguimiento de la expansión

Revisión funcional 47e1752 sobre f781dff. Las fases indican el orden de los incrementos. Cubrir una fase con una mejora no implica cerrar todos sus requisitos. El [registro técnico](DEVELOPMENT_PROGRESS.md) identifica archivos, compilaciones, regresiones y pruebas dirigidas. La [revisión independiente](VERIFICATION_REPORT.md#auditoría-independiente-del-bloque-08) cubre esta revisión funcional.

| Fase | Incremento comprobado en Windows | Trabajo restante y alcance |
|---|---|---|
| 1 | 36915d9 · rechazo 403 con cuerpos fragmentados | Mantener los controles del puente y las pruebas de recarga. |
| 2 | dec7ba6 · perfilador de Lua y laboratorio con presupuestos configurables | Ampliar medidas de tiempo nativo, memoria externa y recarga con perfiles reales. |
| 3 | d79094a · liberar una plaza y sincronizar la denegación | Custodia definitiva, operación redundante y validación comercial pendientes. |
| 4 | d0b1d11 · retirar la sesión de la interfaz antes de cerrar Lua | Falta integrar la superficie web y el ciclo de vida completo en el cliente independiente. |
| 5 | 957c42e · listas privadas y revocación durante la reconexión | Exponer gestión operativa y probar dispositivos en equipos distintos. |
| 6 | 106f1e9 · identificador y apariencia por ranura | Conectar el personaje con la identidad autenticada y definir el ciclo de retirada de ranuras. |
| 7 | cd855eb · intercambio de un artículo con escritura atómica de dos carteras | Solo orden local autorizada. Faltan aceptación de ambos usuarios, idempotencia y coordinación entre varios escritores. |
| 8 | 1cbb60a y 7be7aa8 · investigación de auditoría con roles y paginación | Ampliar la tramitación de casos de moderación y los ensayos distribuidos. |
| 9 | d2759e1 · rechazo de directorios ambiguos en el launcher | Falta autenticar el extremo UDP en redes reales y probar la custodia de firmas. |
| 10 | 6b3ab48 · decisiones de denuncias del catálogo | Gestión local. Pendientes la publicación pública de perfiles, el servicio redundante y la conexión con un proveedor comercial. |
| 11 | 683de79 · [métricas del dedicado y de cuatro clientes](validation/expansion-udp-windows.json) | Repetir con más duración, probar redes autorizadas y medir la infraestructura de destino. |
| 12 | 47e1752 · referencia de jugador y vehículo para cámara o escucha | Contrato genérico probado con simulación. Sin implementación ni pruebas de funciones oficiales del juego. |

Se mantiene el protocolo de red. Las ampliaciones de JSON de diagnóstico y de la API Lua son aditivas. Los consumidores C++ deben recompilarse con las cabeceras de esta revisión. Las bases del ejemplo conservan las claves existentes. El historial de denuncias se amplía con una tabla independiente. Ningún ensayo autoriza a extrapolar las cifras locales a Internet.

## Ensayos ampliados

En 89a1415, Windows LLVM-MinGW superó 52 pruebas de CTest en 442,62 segundos. Los [informes del mismo código en CI](https://github.com/ROCLIC/VIMP/actions/runs/52106928439) registraron 51 pruebas de Windows MSVC, 47 de Linux y 4 con sanitizadores. Se cotejaron los 352 casos nativos por configuración sin errores ni omisiones. Pasaron también las comprobaciones de almacenamiento, restauración del directorio y diagnóstico. El paquete de desarrollo local instaló 111 archivos y ejecutó un recurso de ambos lados con un límite de 768 KiB.

Los [resultados locales de Windows](validation/expansion-lab-windows.json) incluyen tres tandas de 128 bots durante 90 segundos y diez de 128 durante seis segundos con procesos de servidor separados entre ensayos. Los 1664 cierres fueron limpios. En ambos ensayos se registraron cero vencimientos del plazo del tick. Los tamaños residentes al vaciar la primera y la última tanda larga fueron de 11,99 y 12,98 MiB. Las muestras de la serie corta oscilaron y terminaron en 13,04 MiB. No se deduce la presencia o ausencia de fugas de estas lecturas.

El ensayo de 600 segundos mantuvo cuatro clientes locales en movimiento con diez cortes y 35 ms de demora en cada sentido. El mayor RTT p95 por cliente fue 120,1 ms. La diferencia de CPU de cero de esa prueba es inconcluyente. En un ensayo independiente de un minuto, el tiempo de proceso volvió a marcar cero con 831 195 432 ciclos medidos. La revisión b2f50c9 incorpora ese contraste sin convertir ciclos a segundos. En otra comprobación de 60 segundos con clientes quietos, el indicador de avance de tiempo fue falso y se midieron 497 536 020 ciclos. No se mezclan mediciones entre ejecuciones.

## Segundo incremento de identidades, ventas y NUI

El estado de entrada y la tabla anterior son históricos. En f65ab9f el dedicado reconoce cuentas asociadas explícitamente por el operador y el cliente de referencia puede seleccionar personajes propios. Las invitaciones anteriores conservan el acceso de invitado. La venta de una unidad exige sesiones verificadas y términos coincidentes, con comparación de las carteras, autorizaciones y última secuencia. El [contrato de persistencia](RESOURCE_SYSTEM.md) cubre las condiciones de escritura.

Se ejercitó el [flujo de roleplay](../examples/roleplay/README.md) con clientes de consola y dos sesiones de Chromium en Windows. El navegador externo comunica con el cliente activo por un canal local. Quedan pendientes la ventana nativa integrada, el aprovisionamiento automático de vínculos, la validación en redes externas, las claves de producción y la integración oficial del juego. La [revisión de G11](VERIFICATION_REPORT.md#auditoría-independiente-del-bloque-08) no certifica producción.

## Ventana de recursos del SDK

El ensayo local de Windows abrió una vista WebView2 independiente conectada por el puente existente a un cliente autenticado. La recarga mantuvo la secuencia y el cierre controlado produjo una desconexión en el dedicado. Se mantienen las pruebas de Chromium externo. El anfitrión local se compila con el paquete de desarrollo verificado y el runtime instalado. La [guía del SDK](SDK.md#ventana-nativa-del-sdk-en-windows) detalla el alcance. El [launcher de desarrollo](SDK.md#roleplay-local-en-el-launcher) ya permite abrir la ventana para una cuenta vinculada en el mismo equipo. Siguen pendientes la distribución firmada y la integración autorizada del juego.
