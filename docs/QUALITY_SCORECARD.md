# VIMP · Calidad de ingeniería

Fecha de entrada 28-12-2026 · revisión `e315801` · [plan y responsables técnicos](ROADMAP.md#evolución-de-los-quince-sistemas) · [auditoría](MASTER_AUDIT.md#revisión-de-evolución) · [validación](VALIDATION.md#evolución-de-ingeniería).

## Cómo leer las notas

Cada letra vale un punto acreditado. Sin prueba suficiente se conserva el punto pendiente, incluso si existe código. Una nota mide la evidencia de esta revisión para el alcance indicado. No es un porcentaje de desarrollo ni una autorización de producción.

- **I** Ruta funcional implementada en el componente identificado en el plan.
- **T** Prueba automática del comportamiento en la compilación examinada.
- **N** Prueba negativa o de límite específica ejecutada. Se señala el caso en la tabla.
- **D** Contrato o guía operativa contrastada con esa ruta.
- **M** Medición cuantitativa del sistema con carga y entorno identificados, más allá de la duración de CTest.
- **R** Regresión prioritaria del plan reproducida o invariante fijada, con prueba específica y repetición completa en verde.
- **V** Interoperabilidad con una distribución anterior en las dos direcciones del contrato aplicable, o migración y recuperación de sus datos.
- **S** Revisión independiente de los límites de confianza de la revisión, con evidencias de cierre.
- **L** Ensayo prolongado representativo con presupuesto de errores, memoria y latencia definido de antemano y satisfecho.
- **P** Operación en el entorno objetivo, recuperación practicada y aceptación sin bloqueos abiertos. Requiere los nueve controles anteriores.

## Registro

Los nombres de prueba omiten el prefijo `vimp-`. Los nombres de documentos se refieren a esta carpeta. Los números corresponden a la entrada hasta que se registre otra revisión.

| Sistema | Nota actual | Nota objetivo | Evidencia | Pendiente |
|---|---:|---:|---|---|
| 1 Core | 6 | 10 | ITNDMR · tests, InvalidTickRate, ARCHITECTURE, dedicated-tick-profile a 30 Hz | Revisión independiente y fallos prolongados de los destinos de log |
| 2 UDP | 7 | 10 | ITNDMRV · tests, pérdida total y reintento, NETWORKING, transport-conditions | WAN y autenticación del extremo. Cruce limitado a una sesión básica |
| 3 Protocolo | 7 | 10 | ITNDMRV · protocol-tests, tramas truncadas, PROTOCOL, wire-bench | Cruzar extensiones y compresión, ampliar el corpus de fuzzing |
| 4 Entidades | 5 | 10 | ITNDM · tests, identificadores caducados, ARCHITECTURE, entity-bench | Reuso tras restaurar y referencias huérfanas |
| 5 Sincronización | 5 | 10 | ITNDM · state-properties, duplicados de fragmentos, NETWORKING, view-jobs | Convergencia bajo carga variable y pérdida |
| 6 Adaptadores | 3 | 10 | ITD · tests, scenario-smoke, ADAPTER, proveedor simulado | Conformidad independiente y proveedor autorizado |
| 7 Lua | 4 | 10 | ITND · lua-matrix, límites de ejecución, LUA_API | Medir deriva de memoria y coste por recurso |
| 8 Recursos | 4 | 10 | ITND · resource-lab, resource-failure-smoke, RESOURCE_SYSTEM | Recuperación tras interrumpir una actualización |
| 9 SDK | 5 | 10 | ITNDM · sdk-smoke, repository-smoke, SDK, sdk-quickstart | Proyecto externo y contrato de diagnóstico |
| 10 Launcher | 4 | 10 | ITND · launcher-connect, launcher-update, LAUNCHER, verificación de firma de prueba | Firma de distribución, revisión del instalador y equipo limpio |
| 11 Directorio | 4 | 10 | ITND · directory-contract, directory-smoke, DIRECTORY, control de publicación | Identidad del extremo y recuperación distribuida |
| 12 Panel | 4 | 10 | ITND · panel-browser, panel-rejection, PANEL | Fallo de auditoría durante una operación sensible |
| 13 Cuentas | 4 | 10 | ITND · launcher-account, roleplay-accounts, DIRECTORY, acceso denegado | Revocación entre dispositivos y recuperación pública |
| 14 Persistencia | 5 | 10 | ITNDM · storage-tests, contención, RECEIPT_CAPACITY, receipt-capacity | Migración de recibos y restauración bajo fallos |
| 15 QA y documentación | 4 | 10 | ITND · install-provenance-smoke, version-matrix, VALIDATION, versión incorrecta | Matriz histórica explícita, ensayos largos y documentación de canales |

En [56b8372](DEVELOPMENT_PROGRESS.md#evolución-de-ingeniería--fase-1), Core pasa de 5 a 6 por R. UDP y protocolo pasan de 5 a 7 por R y V. El alcance V es conexión, movimiento, snapshots y cierre con 0.1.10 en ambos sentidos. No acredita reanudación ni todas las extensiones entre versiones. La puntuación de los otros doce sistemas se mantiene. G11 queda pendiente.

Se conservan las [actas anteriores](BLOCK_STATUS.md). Sus totales corresponden a alcances distintos. Ninguna nota acredita rendimiento por Internet ni integración con un juego.
