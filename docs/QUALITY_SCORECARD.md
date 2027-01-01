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

Los nombres de prueba omiten el prefijo `vimp-`. Los nombres de documentos se refieren a esta carpeta. La tabla incluye la [segunda revisión](DEVELOPMENT_PROGRESS.md#segunda-revisión-de-los-quince-sistemas) y el [seguimiento de la medición](DEVELOPMENT_PROGRESS.md#seguimiento-de-la-medición-completa).

| Sistema | Nota actual | Nota objetivo | Evidencia | Pendiente |
|---|---:|---:|---|---|
| 1 Core | 7 | 10 | ITNDMRV · tests, InvalidTickRate, RepeatedSinkFailuresStillFlushAndRecover, ARCHITECTURE, dedicated-tick-profile a 30 Hz | [Supervisor validado en Harbor](BENCHMARK_RESULTS.md#core-01-y-supervisor). [Seis horas locales](BENCHMARK_RESULTS.md#core-01-seis-horas-de-harbor) superadas con 21 finales tardíos. Faltan S, L y P con carga representativa, fallo prolongado de E/S y aceptación del entorno objetivo |
| 2 UDP | 7 | 10 | ITNDMRV · tests, pérdida total y reintento, NETWORKING, transport-conditions | WAN y autenticación del extremo. Cruce limitado a una sesión básica |
| 3 Protocolo | 7 | 10 | ITNDMRV · protocol-tests, tramas truncadas, PROTOCOL, wire-bench, negociación entre builds | Cruzar dos versiones distintas que soporten compresión y ampliar el corpus |
| 4 Entidades | 7 | 10 | ITNDMRV · tests, persistent state, restauración y reemplazo, ADAPTER, entity-bench | Referencias huérfanas bajo concurrencia y migración de mundos |
| 5 Sincronización | 7 | 10 | ITNDMRV · state-properties, vistas de 16/64/256, NETWORKING, view-jobs | [Convergencia local](validation/udp-convergence-9f69e31.json) entre clientes y contraste con el servidor en NetworkTest.MixedClientsRecoverAuthoritativePositionsAfterReplacementDuringLoss. Falta WAN y carga de comunidad |
| 6 Adaptadores | 6 | 10 | ITNDMR · AdapterContract, rechazo de giro sin movimiento parcial, ADAPTER, proveedor mínimo | Conformidad externa y comparación con proveedores autorizados |
| 7 Lua | 7 | 10 | ITNDMRV · lua-matrix, 100 reinicios, dos eventos tras fallos, LUA_API | [RSS y memoria Lua](validation/lua-restarts-0caf95e.json) medidos en dos builds. Faltan atribución nativa, recursos externos y migración de estado |
| 8 Recursos | 7 | 10 | ITNDMRV · repository-smoke, activación interrumpida, resource-failure-smoke, SDK | Carga con recursos externos y recuperación tras pérdida de alimentación |
| 9 SDK | 7 | 10 | ITNDMRV · sdk-quickstart instalado, sdk-editor, SDK, API en lado incorrecto | Cruces de cliente y servidor con f6d5885 verificados. Faltan proyectos externos y cobertura de API completa |
| 10 Launcher | 7 | 10 | ITNDMRV · preview-contract, launcher-update, reanudación y conservación del perfil temporal, LAUNCHER | Firma de distribución, revisión del instalador y equipo limpio |
| 11 Directorio | 7 | 10 | ITNDMRV · directory-contract, rotación por destino y latido caducado, DIRECTORY | Verificación independiente del destino y recuperación distribuida |
| 12 Panel | 7 | 10 | ITNDMRV · managed-smoke, reinicio denegado sin auditoría, panel-browser, PANEL | Recuperación tras caída y sesiones concurrentes de operadores remotos |
| 13 Cuentas | 7 | 10 | ITNDMRV · directory-contract, dos sesiones revocadas y una ajena preservada, DIRECTORY | Pruebas multidispositivo en red y recuperación pública |
| 14 Persistencia | 7 | 10 | ITNDMRV · storage-tests, lote SQLite interrumpido y restaurado, RECEIPT_CAPACITY | Validar volúmenes de producción y recuperación tras fallos de infraestructura |
| 15 QA y documentación | 6 | 10 | ITNDRV · version-matrix, rechazo sin referencia, COMPATIBILITY_MATRIX, cruces 0.1.9 a 0.1.11, CI de 8d5b63e | Ampliar versiones y ensayos prolongados con escenarios de comunidad |

En [56b8372](DEVELOPMENT_PROGRESS.md#evolución-de-ingeniería--fase-1), Core pasa de 5 a 6 por R. UDP y protocolo pasan de 5 a 7 por R y V. El alcance V es conexión, movimiento, snapshots y cierre con 0.1.10 en ambos sentidos. No acredita reanudación ni todas las extensiones entre versiones. La puntuación de los otros doce sistemas se mantiene. G11 queda pendiente.

En `f8482cd` entidades y sincronización pasan de 5 a 6 por R. Adaptadores pasa de 3 a 5 por N y R. Lua pasa de 4 a 6 por M y R. Recursos, directorio, panel y cuentas pasan de 4 a 5 por R. SDK pasa de 5 a 6 por R. QA pasa de 4 a 5 por V, acotado a la matriz bidireccional. El resto conserva su nota. El perfil temporal del launcher y el lote sintético de SQLite cubren solo una parte de sus condiciones R. Ningún sistema acredita S, L o P.

En `8d5b63e`, QA pasa de 5 a 6 por R. La [CI, recuperación y documentación](VALIDATION.md#segundo-ciclo-de-ci) coinciden en la misma revisión. El [ensayo local de seis rondas](BENCHMARK_RESULTS.md#evolución-2--seis-rondas-en-el-puerto) satisface sus límites internos. La muestra inicial de ticks y la carga local uniforme limitan su alcance. Se conserva L pendiente.

Se conservan las [actas anteriores](BLOCK_STATUS.md). Sus totales corresponden a alcances distintos. Ninguna nota acredita rendimiento por Internet ni integración con un juego.

Launcher pasa de 4 a 5 por R. La prueba de [empaquetado](DEVELOPMENT_PROGRESS.md#control-de-empaquetado-portable) cubre el fallo de manifiesto de f6d5885 y el rechazo de una salida incompleta. Falta probar en un equipo limpio y obtener firma de producción. Core conserva 6, pues ya tenía R.

Adaptadores y Recursos pasan de 5 a 6 por M. Se midieron [lotes de entidades](validation/adapter-windows.json) y [tiempo y memoria por recurso](validation/harbor-resource-profile.json). Las [sesiones bajo carga](validation/harbor-soak-1907f1e.json) cumplen el presupuesto local. No se asigna L sin un ensayo representativo de actividad sostenida de una comunidad. Los [cruces](validation/fragment-traffic.json) refuerzan V sin duplicar el punto.

Launcher, Directorio, Panel y Cuentas pasan de 5 a 6 por M con los [ensayos locales](BENCHMARK_RESULTS.md#servicios-locales-y-launcher). Persistencia pasa de 5 a 6 por R al comprobar desde otra conexión que dos transferencias simultáneas no gastan dos veces un mismo saldo en SQLite. No acredita la equivalencia de copias de seguridad entre motores.

SDK pasa de 6 a 7 por V. El [cruce de diagnósticos](SDK.md#comprobación-cruzada) con la vista previa f6d5885 pasó en ambos sentidos para tres casos del servidor. Son dos distribuciones 0.1.11. La 0.1.10 carece del comando profile utilizado.

Persistencia pasa de 6 a 7 por V. [Recuperación con dos distribuciones anteriores de 0.1.11](RESOURCES.md#recuperación-entre-distribuciones) en Windows. Por separado, [CI de 24682c9](https://github.com/ROCLIC/VIMP/actions/runs/52501002724) recuperó 131 valores de SQLite en PostgreSQL, MySQL y MariaDB con igualdad exacta de la copia portable. No se puntúa dos veces.

La [prueba de dos horas](BENCHMARK_RESULTS.md#dos-horas-de-harbor) acredita los umbrales locales del dedicado. Queda abierto el pico de 1,274 s. La prueba UDP confirma el retorno del tráfico, sin comparar el estado final de las entidades. Conservamos las notas de Core, UDP, sincronización, Lua, recursos y QA hasta verificar actividad representativa de comunidad.

Lua y Recursos pasan de 6 a 7 por V en Windows. [Contratos cruzados con f6d5885](RESOURCES.md#compatibilidad-entre-distribuciones). Lua acredita cuatro sesiones entre cliente y servidor de distribuciones distintas con eventos y estado. Recursos acredita paquetes firmados, uso de caché, actualización y reversión en ambos sentidos. No se acredita WAN, migración en caliente ni revisión independiente.

Launcher, Directorio y Cuentas pasan de 6 a 7 por V. [Cruces locales de Windows](DEVELOPMENT_PROGRESS.md#perfiles-directorio-y-cuentas-entre-distribuciones) con f6d5885 para preferencias del launcher y 514c99c para copias del directorio y cuentas. Cada punto cubre un contrato distinto. No se asigna S, L ni P por estos resultados.

Panel pasa de 6 a 7 por V con [ambos cruces en Chromium](DEVELOPMENT_PROGRESS.md#panel-entre-distribuciones) entre servicios y binarios de desarrollo y 514c99c. No acredita operadores remotos concurrentes.

Core, Entidades y Sincronización pasan de 6 a 7 por V en los [cruces con 514c99c](DEVELOPMENT_PROGRESS.md#compatibilidad-de-ciclo-de-vida-y-vehículos). El alcance respectivo es el ciclo de vida supervisado, la recuperación de la flota y las posiciones de ocupantes durante la marcha. El bloqueo reproducible por consola tiene prueba de regresión. El pico original de archivo sigue sin causa confirmada.

La [segunda sesión de dos horas](BENCHMARK_RESULTS.md#repetición-de-dos-horas-con-perfilado) supera los controles de Harbor. Se mantienen las notas por sistema. Quedan por explicar 153,9565 ms en un tick y falta actividad representativa de comunidad para L.
