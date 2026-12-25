# Bloque 06. Optimización, innovaciones, calidad y documentación

[Revisión de entrada](VERIFICATION_REPORT.md#entrada-del-bloque-06). Los criterios abiertos indican la evidencia exigida. Solo cuenta VERIFIED.

## 26. Optimización profesional

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S26-01 | Perfiles periódicos identifican los cuellos de botella de VIMP y cuantifican el costo de las etapas relevantes | VERIFIED | [Perfil periódico de los ticks](VERIFICATION_REPORT.md#s26-01) |
| S26-02 | La evaluación de multihilo mide rendimiento y consistencia con trabajo concurrente | IN_PROGRESS | Comparación entre ejecución secuencial y concurrente en el mismo escenario |
| S26-03 | La evaluación de planificación por trabajos mide costo de coordinar dependencias y tiempo de ejecución | PENDING | Medición del planificador con trabajos representativos |
| S26-04 | La evaluación de grupos de hilos mide el efecto de reutilizarlos, su latencia de cola y su costo | PENDING | Escenario con tareas cortas y diferentes niveles de concurrencia |
| S26-05 | La evaluación de grupos de memoria mide asignaciones, uso de RAM y tiempo de ejecución | PENDING | Banco de asignaciones con y sin memoria preasignada |
| S26-06 | La evaluación de reutilización de objetos mide el costo del ciclo de vida y verifica que cada objeto se restablece | PENDING | Escenario de creación y retirada repetida de objetos |
| S26-07 | La evaluación de estructuras de datos sensibles a caché mide accesos a memoria y tiempos de recorrido | PENDING | Perfil de acceso a datos con el mismo volumen de entidades |
| S26-08 | La evaluación de ECS mide el costo de actualizar componentes y la escalabilidad de las consultas | PENDING | Escenario de componentes y sistemas con cantidades de entidades reproducibles |
| S26-09 | La evaluación de EnTT mide sus costos y beneficios frente a la implementación vigente de entidades | PENDING | Benchmark equivalente y decisión de arquitectura |
| S26-10 | La evaluación de índices espaciales mide consultas de proximidad y costo de mantener el índice | PENDING | Medición con distribución dispersa y densa de entidades |
| S26-11 | La evaluación de procesamiento por lotes mide rendimiento, latencia y tamaños de lote | PENDING | Comparación con el recorrido por elemento en el mismo escenario |
| S26-12 | La evaluación de asignadores optimizados mide costo y volumen de asignaciones y uso de memoria | PENDING | Perfil de asignación de la carga que motivó el cambio |
| S26-13 | La evaluación sin copia valida propiedad y vida útil de los buffers y mide las copias evitadas | PENDING | Pruebas de vida útil y mediciones de transferencia |
| S26-14 | La evaluación de SIMD se realiza donde el cálculo lo admite y verifica los resultados y la ganancia medida | PENDING | Comparación con resultados escalares y optimizados en hardware compatible |
| S26-15 | La evaluación de compresión adaptativa mide bytes transmitidos, latencia y CPU en perfiles de tráfico diferentes | PENDING | Trazas de red y mediciones por perfil y configuración |
| S26-16 | La evaluación de procesamiento asíncrono mide latencia, acumulación de tareas y consistencia bajo carga | PENDING | Pruebas de saturación y finalización de tareas pendientes |
| S26-17 | Cada optimización importante conserva benchmarks anteriores y posteriores con escenarios y recursos equivalentes | PENDING | Procedimiento reproducible, datos y revisiones comparadas |
| S26-18 | Las técnicas evaluadas se incorporan cuando su beneficio medible justifica el costo de complejidad y mantenimiento | PENDING | Decisiones técnicas respaldadas por perfiles, pruebas y benchmarks |

## 27. Innovaciones exclusivas de VIMP

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S27-01 | El analizador automático identifica recursos incompatibles y señala las causas encontradas | PENDING | Corpus de recursos con diagnósticos esperados |
| S27-02 | Las herramientas de migración adaptan elementos portables de recursos Lua de orígenes previos y verifican el resultado en VIMP | PENDING | Casos de conversión, avisos y carga en el runtime de VIMP |
| S27-03 | El monitor de rendimiento atribuye tiempo y memoria a cada recurso | PENDING | Perfil simultáneo de recursos con cargas diferentes |
| S27-04 | El runtime detecta scripts problemáticos y registra el recurso y la condición observada | PENDING | Prueba con scripts que exceden condiciones configuradas |
| S27-05 | Se pueden configurar y aplicar presupuestos de CPU y memoria por recurso | PENDING | Prueba de límites independientes y efecto sobre recursos vecinos |
| S27-06 | La grabación y reproducción deterministas permiten repetir una sesión y comparar sus estados | PENDING | Grabación fija y verificación automática de la reproducción |
| S27-07 | El diagnóstico de desincronización identifica el momento y las entidades donde difieren los estados autoritativo y observado | PENDING | Escenario con divergencia conocida y diagnóstico reproducible |
| S27-08 | El inspector de entidades muestra en tiempo real el estado y los cambios de una entidad seleccionada | PENDING | Recorrido de inspección durante movimiento y actualización |
| S27-09 | El simulador gráfico de red permite configurar perfiles y visualizar su efecto medido sobre las sesiones | PENDING | Recorrido de simulación con perfiles de latencia y pérdida distintos |
| S27-10 | La visualización de áreas de interés refleja la relevancia que aplica el servidor | PENDING | Comparación de la vista con el conjunto de entidades replicadas |
| S27-11 | El monitor de tráfico atribuye paquetes y bytes a cada jugador | PENDING | Prueba con distintos perfiles de actividad por jugador |
| S27-12 | Se pueden capturar, consultar y comparar snapshots de depuración | PENDING | Capturas de un escenario y verificación de sus diferencias |
| S27-13 | Las herramientas de recuperación restablecen condiciones operativas tras un fallo contemplado | PENDING | Ensayos de fallo y recuperación con estado esperado |
| S27-14 | El actualizador verifica la procedencia e integridad de la actualización y recupera una versión utilizable mediante reversión | PENDING | Recorrido de actualización válida, inválida y fallida |
| S27-15 | El laboratorio automatizado ejecuta perfiles de rendimiento y genera resultados reproducibles | PENDING | Ejecución automatizada y archivos de resultados |
| S27-16 | Una comprobación automática valida la compatibilidad de las versiones declaradas | PENDING | Matriz de versiones y pruebas con clientes y servidores de revisiones diferentes |
| S27-17 | Los informes automáticos de regresión muestran el cambio detectado, la comparación base y el escenario reproducible | PENDING | Ejecución automática con una regresión introducida en un entorno de ensayo |
| S27-18 | Cada innovación de VIMP documenta el problema real que resuelve y la ventaja propia que aporta, con pruebas del resultado | PENDING | Casos de uso, criterios de aceptación y evidencia por innovación |

## 28. Calidad de software

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S28-01 | Las pruebas unitarias comprueban componentes de forma aislada con resultados deterministas | PENDING | Suite unitaria y resultado en CI |
| S28-02 | Las pruebas de integración verifican contratos entre componentes de VIMP | PENDING | Suite de integración y resultados por componente |
| S28-03 | Las pruebas de extremo a extremo completan recorridos de usuario con los ejecutables de VIMP | PENDING | Recorridos automatizados y resultados de proceso |
| S28-04 | Las pruebas de regresión reproducen fallos corregidos y verifican su comportamiento esperado | PENDING | Historial de fallos y pruebas correspondientes |
| S28-05 | Las pruebas de estrés ejercitan límites de carga y comprueban el comportamiento al alcanzar esos límites | PENDING | Perfiles de estrés y métricas del resultado |
| S28-06 | Las pruebas de fuzzing generan entradas acotadas para validar la robustez de los componentes de VIMP y conservan los casos que fallan | PENDING | Configuración, corpus de prueba y reporte de ejecución |
| S28-07 | El análisis estático examina el código del proyecto y registra los hallazgos accionables | PENDING | Configuración analizada e informe por revisión |
| S28-08 | La compilación de pruebas con AddressSanitizer ejecuta los escenarios aplicables y reporta hallazgos | PENDING | CI o informe reproducible de AddressSanitizer |
| S28-09 | La compilación de pruebas con UndefinedBehaviorSanitizer ejecuta los escenarios aplicables y reporta hallazgos | PENDING | CI o informe reproducible de UndefinedBehaviorSanitizer |
| S28-10 | ThreadSanitizer ejecuta las pruebas concurrentes en configuraciones compatibles y se documenta su alcance | PENDING | Soporte de la herramienta, artefactos y resultados por plataforma |
| S28-11 | El informe de cobertura identifica qué código ejercita la suite y qué áreas quedan descubiertas | PENDING | Reporte de cobertura generado a partir de la ejecución publicada |
| S28-12 | CI/CD ejecuta compilaciones, pruebas y los pasos de entrega configurados con resultados trazables | PENDING | Canalizaciones versionadas y evidencias de ejecución |
| S28-13 | Las instrucciones y versiones fijadas permiten reproducir las compilaciones en entornos limpios equivalentes | PENDING | Comparación de artefactos y configuración de compilación |
| S28-14 | Las dependencias tienen versiones controladas y un proceso verificable de incorporación y actualización | PENDING | Manifiestos, archivos de resolución y revisión de cambios |
| S28-15 | Las auditorías defensivas de seguridad registran alcance, hallazgos, correcciones y comprobaciones posteriores | PENDING | Registro de auditorías y pruebas de verificación |
| S28-16 | Las versiones publicadas siguen el esquema semántico y se corresponden con revisiones identificables | PENDING | Etiquetas, artefactos y política de versiones de VIMP |
| S28-17 | El changelog enumera cambios comprobables por versión y los identifica con sus entregas | PENDING | Revisión del changelog frente a etiquetas y commits |
| S28-18 | Los componentes declarados multiplataforma compilan y pasan las comprobaciones aplicables en Windows y Linux | PENDING | Matriz por componente, plataforma y resultado de compilación |
| S28-19 | Los reportes conservan los errores y fallos reales, con justificación y seguimiento para cualquier exclusión de pruebas | PENDING | Revisión de configuración, resultados fallidos y cambios de CI |
| S28-20 | El cierre de una tarea exige comportamiento real y evidencia de aceptación, y mantiene pendientes los stubs, mocks presentados como funcionalidad, TODO e implementaciones vacías | PENDING | Revisión de código y evidencia funcional por tarea cerrada |

## 29. Documentación profesional

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S29-01 | La documentación de arquitectura describe módulos, límites y dependencias que se pueden rastrear en el código | PENDING | Diagrama, decisiones y revisión de dependencias |
| S29-02 | La documentación del protocolo coincide con la codificación, las capacidades y la compatibilidad comprobadas | PENDING | Especificación y pruebas del formato de red |
| S29-03 | La documentación de red describe conexiones, sesiones, transporte y observabilidad implementados | PENDING | Referencia de red y pruebas de conexión |
| S29-04 | La documentación de entidades describe sus tipos, ciclo de vida y operaciones disponibles | PENDING | Referencia de entidades y pruebas de ciclo de vida |
| S29-05 | La documentación de vehículos describe las operaciones, la autoridad y los límites probados | PENDING | Guía de vehículos y escenarios verificados |
| S29-06 | La documentación de sincronización explica alcance, frecuencia y reglas de convergencia | PENDING | Especificación y escenarios reproducibles de sincronización |
| S29-07 | La documentación de Lua describe runtimes, restricciones y APIs observables | PENDING | Referencia Lua y pruebas de scripts |
| S29-08 | La documentación de natives describe firmas, disponibilidad y comportamiento | PENDING | Registro versionado de natives y casos de uso |
| S29-09 | La documentación de recursos explica manifiestos, dependencias y ciclo de vida | PENDING | Esquemas, referencia del gestor y ejemplos |
| S29-10 | La documentación de NUI describe la integración, sus permisos y comportamiento observable | PENDING | Referencia de NUI y recurso de ejemplo |
| S29-11 | La documentación de voz describe la configuración, alcance y modos cuya implementación se ha comprobado | PENDING | Guía de voz y escenarios de operación |
| S29-12 | La documentación de bases de datos describe persistencia, esquemas y operación | PENDING | Guía de persistencia y pruebas de migración y restauración |
| S29-13 | La documentación de seguridad describe controles, permisos y límites vigentes de VIMP | PENDING | Guía de seguridad y pruebas de los controles descritos |
| S29-14 | La documentación del launcher explica instalación, conexión y gestión de servidores | PENDING | Guía del launcher y sus recorridos probados |
| S29-15 | La documentación del directorio de servidores explica registro, consulta y operación | PENDING | Especificación del directorio y pruebas de integración |
| S29-16 | La documentación de administración explica el panel, roles y operaciones habituales | PENDING | Guía del operador y recorridos de administración |
| S29-17 | La documentación del SDK explica sus herramientas, configuración y uso | PENDING | Guía del SDK y proyecto de ejemplo |
| S29-18 | La documentación de instalación permite instalar y arrancar VIMP desde un entorno limpio | PENDING | Instalación reproducida en plataformas compatibles |
| S29-19 | La documentación de configuración identifica opciones, valores predeterminados y restricciones | PENDING | Esquemas y validación de ejemplos de configuración |
| S29-20 | La documentación de desarrollo permite preparar el entorno, compilar y ejecutar pruebas | PENDING | Recorrido de contribución verificado desde una copia limpia |
| S29-21 | La documentación de rendimiento permite repetir mediciones y delimitar las conclusiones | PENDING | Procedimientos, escenarios y datos de los benchmarks |
| S29-22 | La guía de migración de recursos Lua documenta conversiones, incompatibilidades y adaptaciones comprobadas | PENDING | Casos de migración reproducibles y matriz de compatibilidad |
| S29-23 | Los ejemplos de la documentación se pueden ejecutar y producen los resultados descritos | PENDING | Suite o recorrido de validación de ejemplos |
| S29-24 | Cada API pública documenta su comportamiento y estado de implementación en la versión correspondiente | PENDING | Inventario de APIs públicas contrastado con la documentación |
| S29-25 | Los cambios que afectan las áreas documentadas actualizan sus guías y referencias para la versión correspondiente | PENDING | Revisión de cambios funcionales frente a la documentación de entrega |

## 30. Memoria persistente del desarrollo

Los nombres de referencia pueden corresponder a documentos equivalentes ya presentes en el repositorio.

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S30-01 | El repositorio mantiene instrucciones vigentes para el trabajo y la contribución | PENDING | `AGENTS.md` o documento equivalente |
| S30-02 | El repositorio mantiene la matriz de evaluación técnica con sus fuentes y alcance de comparación | PENDING | `docs/COMPETITIVE_MATRIX.md` o documento equivalente |
| S30-03 | El repositorio mantiene el plan de implementación y el orden de los incrementos | PENDING | `docs/IMPLEMENTATION_PLAN.md` o documento equivalente |
| S30-04 | El repositorio conserva un registro de progreso del desarrollo por incremento | PENDING | `docs/DEVELOPMENT_PROGRESS.md` o documento equivalente |
| S30-05 | El repositorio conserva las decisiones de arquitectura y su justificación | PENDING | `docs/ARCHITECTURE_DECISIONS.md` o documento equivalente |
| S30-06 | El repositorio registra la deuda técnica identificada con contexto para resolverla | PENDING | `docs/TECHNICAL_DEBT.md` o documento equivalente |
| S30-07 | El repositorio conserva resultados de benchmarks con configuración y alcance | PENDING | `docs/BENCHMARK_RESULTS.md` o documento equivalente |
| S30-08 | El repositorio mantiene la lista ordenada de próximas acciones | PENDING | `docs/NEXT_ACTIONS.md` o documento equivalente |
| S30-09 | El repositorio mantiene una matriz de compatibilidad por área y versión | PENDING | `docs/COMPATIBILITY_MATRIX.md` o documento equivalente |
| S30-10 | El repositorio mantiene avisos, licencias y procedencia de los componentes de terceros | PENDING | `THIRD_PARTY.md` o documento equivalente |
| S30-11 | Cada tarea completada tiene estado de cierre y referencia a su evidencia | PENDING | Registro de tareas completadas |
| S30-12 | Las tareas pendientes conservan alcance y dependencias identificables | PENDING | Registro de tareas pendientes |
| S30-13 | Las tareas en ejecución conservan el punto de avance para retomarlas | PENDING | Registro de tareas activas |
| S30-14 | Cada bloqueo registra qué impide avanzar y a qué tarea afecta | PENDING | Registro de bloqueos vigentes |
| S30-15 | Cada incremento registra los cambios realizados | PENDING | Entrada de progreso enlazada a su revisión |
| S30-16 | Cada incremento identifica los archivos afectados | PENDING | Registro de progreso y archivos de la revisión |
| S30-17 | Las verificaciones realizadas conservan los resultados y condiciones de ejecución | PENDING | Registros de pruebas y artefactos de CI |
| S30-18 | Los errores observados conservan contexto de reproducción y estado de resolución | PENDING | Registro de errores y correcciones |
| S30-19 | Las decisiones técnicas conservan su contexto y razón de adopción | PENDING | Registro de decisiones actualizado |
| S30-20 | Cada punto de reanudación deja la próxima acción exacta y sus dependencias | PENDING | Entrada de la acción siguiente en el registro de trabajo |
| S30-21 | Cada bloque importante de implementación actualiza los registros afectados dentro del repositorio | PENDING | Historial de revisiones y entradas de seguimiento por bloque |
| S30-22 | Una sesión nueva puede retomar exactamente el último punto registrado después de una interrupción | PENDING | Ensayo de reanudación desde los documentos versionados |
| S30-23 | Al reanudar, la auditoría previa se reutiliza y se reabre únicamente la parte afectada por nueva evidencia o cambios | PENDING | Registro de reanudación con revisiones previas y revisión incremental |

## Controles de cierre

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| G01 | Identificar los requisitos originales y documentar sus dependencias | VERIFIED | [Revisión de entrada](VERIFICATION_REPORT.md#entrada-del-bloque-06) |
| G02 | Revisar archivos modificados, nuevos y dependencias | PENDING | Requiere comprobación sobre la revisión de cierre |
| G03 | Comprobar licencias y procedencia | PENDING | Requiere comprobación sobre la revisión de cierre |
| G04 | Compilar las configuraciones aplicables sobre la revisión de cierre | PENDING | Requiere comprobación sobre la revisión de cierre |
| G05 | Pasar todas las pruebas aplicables de S26 a S30 y las regresiones de S01 a S25 | PENDING | Requiere comprobación sobre la revisión de cierre |
| G06 | Verificar integración, estabilidad y regresiones | PENDING | Requiere comprobación sobre la revisión de cierre |
| G07 | Completar la revisión defensiva de seguridad y estabilidad | PENDING | Requiere comprobación sobre la revisión de cierre |
| G08 | Medir rendimiento con escenarios reproducibles | PENDING | Requiere comprobación sobre la revisión de cierre |
| G09 | Actualizar documentación y contratos | PENDING | Requiere comprobación sobre la revisión de cierre |
| G10 | Vincular evidencias con cada tarea y revisión | PENDING | Requiere comprobación sobre la revisión de cierre |
| G11 | Superar la auditoría independiente del SHA de cierre | PENDING | Requiere comprobación sobre la revisión de cierre |
| G12 | Consolidar y cotejar el acta de cierre | PENDING | Requiere comprobación sobre la revisión de cierre |
