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
