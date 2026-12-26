# Bloque 06. Optimización, innovaciones, calidad y documentación

[Revisión de entrada](VERIFICATION_REPORT.md#entrada-del-bloque-06). Los criterios abiertos indican la evidencia exigida. Solo cuenta VERIFIED.

## 26. Optimización profesional

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S26-01 | Perfiles periódicos identifican los cuellos de botella de VIMP y cuantifican el costo de las etapas relevantes | VERIFIED | [Perfil periódico de los ticks](VERIFICATION_REPORT.md#s26-01) |
| S26-02 | La evaluación de multihilo mide rendimiento y consistencia con trabajo concurrente | VERIFIED | [Consistencia multihilo](VERIFICATION_REPORT.md#s26-02) |
| S26-03 | La evaluación de planificación por trabajos mide costo de coordinar dependencias y tiempo de ejecución | VERIFIED | [Dependencias de selección](VERIFICATION_REPORT.md#s26-03) |
| S26-04 | La evaluación de grupos de hilos mide el efecto de reutilizarlos, su latencia de cola y su costo | VERIFIED | [Reutilización y cola](VERIFICATION_REPORT.md#s26-04) |
| S26-05 | La evaluación de grupos de memoria mide asignaciones, uso de RAM y tiempo de ejecución | VERIFIED | [Memoria de las vistas](VERIFICATION_REPORT.md#s26-05) |
| S26-06 | La evaluación de reutilización de objetos mide el costo del ciclo de vida y verifica que cada objeto se restablece | VERIFIED | [Reciclaje de entidades](VERIFICATION_REPORT.md#s26-06) |
| S26-07 | La evaluación de estructuras de datos sensibles a caché mide accesos a memoria y tiempos de recorrido | VERIFIED | [Disposición en memoria](VERIFICATION_REPORT.md#s26-07) |
| S26-08 | La evaluación de ECS mide el costo de actualizar componentes y la escalabilidad de las consultas | VERIFIED | [Consultas por componente](VERIFICATION_REPORT.md#s26-08) |
| S26-09 | La evaluación de EnTT mide sus costos y beneficios frente a la implementación vigente de entidades | VERIFIED | [Coste de EnTT](VERIFICATION_REPORT.md#s26-09) |
| S26-10 | La evaluación de índices espaciales mide consultas de proximidad y costo de mantener el índice | VERIFIED | [Índice espacial](VERIFICATION_REPORT.md#s26-10) |
| S26-11 | La evaluación de procesamiento por lotes mide rendimiento, latencia y tamaños de lote | VERIFIED | [Lotes de observadores](VERIFICATION_REPORT.md#s26-11) |
| S26-12 | La evaluación de asignadores optimizados mide costo y volumen de asignaciones y uso de memoria | VERIFIED | [Asignador de vistas](VERIFICATION_REPORT.md#s26-12) |
| S26-13 | La evaluación sin copia valida propiedad y vida útil de los buffers y mide las copias evitadas | VERIFIED | [Propiedad de mensajes](VERIFICATION_REPORT.md#s26-13) |
| S26-14 | La evaluación de SIMD se realiza donde el cálculo lo admite y verifica los resultados y la ganancia medida | VERIFIED | [Cálculo vectorial](VERIFICATION_REPORT.md#s26-14) |
| S26-15 | La evaluación de compresión adaptativa mide bytes transmitidos, latencia y CPU en perfiles de tráfico diferentes | VERIFIED | [Compresión y transferencia](VERIFICATION_REPORT.md#s26-15) |
| S26-16 | La evaluación de procesamiento asíncrono mide latencia, acumulación de tareas y consistencia bajo carga | VERIFIED | [Cola asíncrona](VERIFICATION_REPORT.md#s26-16) |
| S26-17 | Cada optimización importante conserva benchmarks anteriores y posteriores con escenarios y recursos equivalentes | VERIFIED | [Comparativa integral](VERIFICATION_REPORT.md#s26-17) |
| S26-18 | Las técnicas evaluadas se incorporan cuando su beneficio medible justifica el costo de complejidad y mantenimiento | VERIFIED | [Decisión de optimización](VERIFICATION_REPORT.md#s26-18) |

## 27. Innovaciones exclusivas de VIMP

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S27-01 | El analizador automático identifica recursos incompatibles y señala las causas encontradas | VERIFIED | [Análisis por archivo y línea](VERIFICATION_REPORT.md#s27-01) |
| S27-02 | Las herramientas de migración adaptan elementos portables de recursos Lua de orígenes previos y verifican el resultado en VIMP | VERIFIED | [Conversión ejecutable](VERIFICATION_REPORT.md#s27-02) |
| S27-03 | El monitor de rendimiento atribuye tiempo y memoria a cada recurso | VERIFIED | [Perfiles aislados](VERIFICATION_REPORT.md#s27-03) |
| S27-04 | El runtime detecta scripts problemáticos y registra el recurso y la condición observada | VERIFIED | [Desactivación de scripts](VERIFICATION_REPORT.md#s27-04) |
| S27-05 | Se pueden configurar y aplicar presupuestos de CPU y memoria por recurso | VERIFIED | [Cuotas por recurso](VERIFICATION_REPORT.md#s27-05) |
| S27-06 | La grabación y reproducción deterministas permiten repetir una sesión y comparar sus estados | VERIFIED | [Sesiones reproducibles](VERIFICATION_REPORT.md#s27-06) |
| S27-07 | El diagnóstico de desincronización identifica el momento y las entidades donde difieren los estados autoritativo y observado | VERIFIED | [Diagnóstico por observador](VERIFICATION_REPORT.md#s27-07) |
| S27-08 | El inspector de entidades muestra en tiempo real el estado y los cambios de una entidad seleccionada | VERIFIED | [Inspector en directo](VERIFICATION_REPORT.md#s27-08) |
| S27-09 | El simulador gráfico de red permite configurar perfiles y visualizar su efecto medido sobre las sesiones | VERIFIED | [Simulador gráfico](VERIFICATION_REPORT.md#s27-09) |
| S27-10 | La visualización de áreas de interés refleja la relevancia que aplica el servidor | VERIFIED | [Interés recibido](VERIFICATION_REPORT.md#s27-10) |
| S27-11 | El monitor de tráfico atribuye paquetes y bytes a cada jugador | VERIFIED | [Tráfico por jugador](VERIFICATION_REPORT.md#s27-11) |
| S27-12 | Se pueden capturar, consultar y comparar snapshots de depuración | VERIFIED | [Consulta de capturas](VERIFICATION_REPORT.md#s27-12) |
| S27-13 | Las herramientas de recuperación restablecen condiciones operativas tras un fallo contemplado | VERIFIED | [Recuperación del dedicado](VERIFICATION_REPORT.md#s27-13) |
| S27-14 | El actualizador verifica la procedencia e integridad de la actualización y recupera una versión utilizable mediante reversión | VERIFIED | [Reversión del launcher](VERIFICATION_REPORT.md#s27-14) |
| S27-15 | El laboratorio automatizado ejecuta perfiles de rendimiento y genera resultados reproducibles | VERIFIED | [Laboratorio repetible](VERIFICATION_REPORT.md#s27-15) |
| S27-16 | Una comprobación automática valida la compatibilidad de las versiones declaradas | VERIFIED | [Matriz de binarios](VERIFICATION_REPORT.md#s27-16) |
| S27-17 | Los informes automáticos de regresión muestran el cambio detectado, la comparación base y el escenario reproducible | VERIFIED | [Alertas de regresión](VERIFICATION_REPORT.md#s27-17) |
| S27-18 | Cada innovación de VIMP documenta el problema real que resuelve y la ventaja propia que aporta, con pruebas del resultado | VERIFIED | [Utilidad de las herramientas](VERIFICATION_REPORT.md#s27-18) |

## 28. Calidad de software

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S28-01 | Las pruebas unitarias comprueban componentes de forma aislada con resultados deterministas | VERIFIED | [Pruebas unitarias](VERIFICATION_REPORT.md#s28-01) |
| S28-02 | Las pruebas de integración verifican contratos entre componentes de VIMP | VERIFIED | [Contratos de integración](VERIFICATION_REPORT.md#s28-02) |
| S28-03 | Las pruebas de extremo a extremo completan recorridos de usuario con los ejecutables de VIMP | VERIFIED | [Recorridos con binarios](VERIFICATION_REPORT.md#s28-03) |
| S28-04 | Las pruebas de regresión reproducen fallos corregidos y verifican su comportamiento esperado | VERIFIED | [Pruebas de regresión](VERIFICATION_REPORT.md#s28-04) |
| S28-05 | Las pruebas de estrés ejercitan límites de carga y comprueban el comportamiento al alcanzar esos límites | VERIFIED | [Estrés con movimiento](VERIFICATION_REPORT.md#s28-05) |
| S28-06 | Las pruebas de fuzzing generan entradas acotadas para validar la robustez de los componentes de VIMP y conservan los casos que fallan | VERIFIED | [Generación acotada y reproducción](VERIFICATION_REPORT.md#s28-06) |
| S28-07 | El análisis estático examina el código del proyecto y registra los hallazgos accionables | VERIFIED | [Análisis estático](VERIFICATION_REPORT.md#s28-07) |
| S28-08 | La compilación de pruebas con AddressSanitizer ejecuta los escenarios aplicables y reporta hallazgos | VERIFIED | [Memoria nativa con ASan](VERIFICATION_REPORT.md#s28-08) |
| S28-09 | La compilación de pruebas con UndefinedBehaviorSanitizer ejecuta los escenarios aplicables y reporta hallazgos | VERIFIED | [Comportamiento indefinido con UBSan](VERIFICATION_REPORT.md#s28-09) |
| S28-10 | ThreadSanitizer ejecuta las pruebas concurrentes en configuraciones compatibles y se documenta su alcance | VERIFIED | [Concurrencia con TSan](VERIFICATION_REPORT.md#s28-10) |
| S28-11 | El informe de cobertura identifica qué código ejercita la suite y qué áreas quedan descubiertas | VERIFIED | [Cobertura por línea](VERIFICATION_REPORT.md#s28-11) |
| S28-12 | CI/CD ejecuta compilaciones, pruebas y los pasos de entrega configurados con resultados trazables | VERIFIED | [Automatización y entrega](VERIFICATION_REPORT.md#s28-12) |
| S28-13 | Las instrucciones y versiones fijadas permiten reproducir las compilaciones en entornos limpios equivalentes | VERIFIED | [Compilación repetida](VERIFICATION_REPORT.md#s28-13) |
| S28-14 | Las dependencias tienen versiones controladas y un proceso verificable de incorporación y actualización | VERIFIED | [Resolución de dependencias](VERIFICATION_REPORT.md#s28-14) |
| S28-15 | Las auditorías defensivas de seguridad registran alcance, hallazgos, correcciones y comprobaciones posteriores | VERIFIED | [Auditoría del laboratorio](VERIFICATION_REPORT.md#s28-15) |
| S28-16 | Las versiones publicadas siguen el esquema semántico y se corresponden con revisiones identificables | VERIFIED | [Histórico de versiones](VERIFICATION_REPORT.md#s28-16) |
| S28-17 | El changelog enumera cambios comprobables por versión y los identifica con sus entregas | VERIFIED | [Correspondencia del historial](VERIFICATION_REPORT.md#s28-17) |
| S28-18 | Los componentes declarados multiplataforma compilan y pasan las comprobaciones aplicables en Windows y Linux | VERIFIED | [Matriz de plataformas](VERIFICATION_REPORT.md#s28-18) |
| S28-19 | Los reportes conservan los errores y fallos reales, con justificación y seguimiento para cualquier exclusión de pruebas | VERIFIED | [Incidencias visibles](VERIFICATION_REPORT.md#s28-19) |
| S28-20 | El cierre de una tarea exige comportamiento real y evidencia de aceptación, y mantiene pendientes los stubs, mocks presentados como funcionalidad, TODO e implementaciones vacías | VERIFIED | [Aceptación funcional](VERIFICATION_REPORT.md#s28-20) |

## 29. Documentación profesional

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S29-01 | La documentación de arquitectura describe módulos, límites y dependencias que se pueden rastrear en el código | VERIFIED | [Grafo de módulos](VERIFICATION_REPORT.md#s29-01) |
| S29-02 | La documentación del protocolo coincide con la codificación, las capacidades y la compatibilidad comprobadas | VERIFIED | [Tablas de red](VERIFICATION_REPORT.md#s29-02) |
| S29-03 | La documentación de red describe conexiones, sesiones, transporte y observabilidad implementados | VERIFIED | [Sesiones y contadores](VERIFICATION_REPORT.md#s29-03) |
| S29-04 | La documentación de entidades describe sus tipos, ciclo de vida y operaciones disponibles | VERIFIED | [Ciclo de entidades](VERIFICATION_REPORT.md#s29-04) |
| S29-05 | La documentación de vehículos describe las operaciones, la autoridad y los límites probados | VERIFIED | [Asientos y autoridad](VERIFICATION_REPORT.md#s29-05) |
| S29-06 | La documentación de sincronización explica alcance, frecuencia y reglas de convergencia | VERIFIED | [Convergencia](VERIFICATION_REPORT.md#s29-06) |
| S29-07 | La documentación de Lua describe runtimes, restricciones y APIs observables | VERIFIED | [Referencia Lua](VERIFICATION_REPORT.md#s29-07) |
| S29-08 | La documentación de natives describe firmas, disponibilidad y comportamiento | VERIFIED | [Registro nativo](VERIFICATION_REPORT.md#s29-08) |
| S29-09 | La documentación de recursos explica manifiestos, dependencias y ciclo de vida | VERIFIED | [Gestor y manifiesto](VERIFICATION_REPORT.md#s29-09) |
| S29-10 | La documentación de NUI describe la integración, sus permisos y comportamiento observable | VERIFIED | [Puente de interfaz](VERIFICATION_REPORT.md#s29-10) |
| S29-11 | La documentación de voz describe la configuración, alcance y modos cuya implementación se ha comprobado | VERIFIED | [Voz en loopback](VERIFICATION_REPORT.md#s29-11) |
| S29-12 | La documentación de bases de datos describe persistencia, esquemas y operación | VERIFIED | [Almacenamiento y recuperación](VERIFICATION_REPORT.md#s29-12) |
| S29-13 | La documentación de seguridad describe controles, permisos y límites vigentes de VIMP | VERIFIED | [Fronteras de confianza](VERIFICATION_REPORT.md#s29-13) |
| S29-14 | La documentación del launcher explica instalación, conexión y gestión de servidores | VERIFIED | [Gestión de servidores](VERIFICATION_REPORT.md#s29-14) |
| S29-15 | La documentación del directorio de servidores explica registro, consulta y operación | VERIFIED | [Registro y presencia](VERIFICATION_REPORT.md#s29-15) |
| S29-16 | La documentación de administración explica el panel, roles y operaciones habituales | VERIFIED | [Permisos del panel](VERIFICATION_REPORT.md#s29-16) |
| S29-17 | La documentación del SDK explica sus herramientas, configuración y uso | VERIFIED | [Proyecto de ejemplo](VERIFICATION_REPORT.md#s29-17) |
| S29-18 | La documentación de instalación permite instalar y arrancar VIMP desde un entorno limpio | VERIFIED | [Instalación limpia](VERIFICATION_REPORT.md#s29-18) |
| S29-19 | La documentación de configuración identifica opciones, valores predeterminados y restricciones | VERIFIED | [Opciones del servidor](VERIFICATION_REPORT.md#s29-19) |
| S29-20 | La documentación de desarrollo permite preparar el entorno, compilar y ejecutar pruebas | VERIFIED | [Preparación del entorno](VERIFICATION_REPORT.md#s29-20) |
| S29-21 | La documentación de rendimiento permite repetir mediciones y delimitar las conclusiones | VERIFIED | [Repetición del perfil](VERIFICATION_REPORT.md#s29-21) |
| S29-22 | La guía de migración de recursos Lua documenta conversiones, incompatibilidades y adaptaciones comprobadas | VERIFIED | [Conversión de Lua](VERIFICATION_REPORT.md#s29-22) |
| S29-23 | Los ejemplos de la documentación se pueden ejecutar y producen los resultados descritos | VERIFIED | [Ejemplos ejecutados](VERIFICATION_REPORT.md#s29-23) |
| S29-24 | Cada API pública documenta su comportamiento y estado de implementación en la versión correspondiente | VERIFIED | [Inventario de contratos](VERIFICATION_REPORT.md#s29-24) |
| S29-25 | Los cambios que afectan las áreas documentadas actualizan sus guías y referencias para la versión correspondiente | VERIFIED | [Revisión de guías](VERIFICATION_REPORT.md#s29-25) |

## 30. Memoria persistente del desarrollo

Los nombres de referencia pueden corresponder a documentos equivalentes ya presentes en el repositorio.

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S30-01 | El repositorio mantiene instrucciones vigentes para el trabajo y la contribución | VERIFIED | [Normas de contribución](VERIFICATION_REPORT.md#s30-01) |
| S30-02 | El repositorio mantiene la matriz de evaluación técnica con sus fuentes y alcance de comparación | VERIFIED | [Evaluación técnica](VERIFICATION_REPORT.md#s30-02) |
| S30-03 | El repositorio mantiene el plan de implementación y el orden de los incrementos | VERIFIED | [Plan ordenado](VERIFICATION_REPORT.md#s30-03) |
| S30-04 | El repositorio conserva un registro de progreso del desarrollo por incremento | VERIFIED | [Progreso por incremento](VERIFICATION_REPORT.md#s30-04) |
| S30-05 | El repositorio conserva las decisiones de arquitectura y su justificación | VERIFIED | [Decisiones justificadas](VERIFICATION_REPORT.md#s30-05) |
| S30-06 | El repositorio registra la deuda técnica identificada con contexto para resolverla | VERIFIED | [Límites y seguimiento](VERIFICATION_REPORT.md#s30-06) |
| S30-07 | El repositorio conserva resultados de benchmarks con configuración y alcance | VERIFIED | [Configuración de los bancos](VERIFICATION_REPORT.md#s30-07) |
| S30-08 | El repositorio mantiene la lista ordenada de próximas acciones | VERIFIED | [Secuencia de reanudación](VERIFICATION_REPORT.md#s30-08) |
| S30-09 | El repositorio mantiene una matriz de compatibilidad por área y versión | VERIFIED | [Compatibilidad por revisión](VERIFICATION_REPORT.md#s30-09) |
| S30-10 | El repositorio mantiene avisos, licencias y procedencia de los componentes de terceros | VERIFIED | [Procedencia y avisos](VERIFICATION_REPORT.md#s30-10) |
| S30-11 | Cada tarea completada tiene estado de cierre y referencia a su evidencia | VERIFIED | [Estados y pruebas](VERIFICATION_REPORT.md#s30-11) |
| S30-12 | Las tareas pendientes conservan alcance y dependencias identificables | VERIFIED | [Dependencias pendientes](VERIFICATION_REPORT.md#s30-12) |
| S30-13 | Las tareas en ejecución conservan el punto de avance para retomarlas | VERIFIED | [Punto en ejecución](VERIFICATION_REPORT.md#s30-13) |
| S30-14 | Cada bloqueo registra qué impide avanzar y a qué tarea afecta | VERIFIED | [Seguimiento de bloqueos](VERIFICATION_REPORT.md#s30-14) |
| S30-15 | Cada incremento registra los cambios realizados | VERIFIED | [Registro de cambios](VERIFICATION_REPORT.md#s30-15) |
| S30-16 | Cada incremento identifica los archivos afectados | VERIFIED | [Inventario por cambio](VERIFICATION_REPORT.md#s30-16) |
| S30-17 | Las verificaciones realizadas conservan los resultados y condiciones de ejecución | VERIFIED | [Condiciones de prueba](VERIFICATION_REPORT.md#s30-17) |
| S30-18 | Los errores observados conservan contexto de reproducción y estado de resolución | VERIFIED | [Historial de incidencias](VERIFICATION_REPORT.md#s30-18) |
| S30-19 | Las decisiones técnicas conservan su contexto y razón de adopción | VERIFIED | [Contexto de decisiones](VERIFICATION_REPORT.md#s30-19) |
| S30-20 | Cada punto de reanudación deja la próxima acción exacta y sus dependencias | VERIFIED | [Próximo paso inequívoco](VERIFICATION_REPORT.md#s30-20) |
| S30-21 | Cada bloque importante de implementación actualiza los registros afectados dentro del repositorio | VERIFIED | [Incrementos enlazados](VERIFICATION_REPORT.md#s30-21) |
| S30-22 | Una sesión nueva puede retomar exactamente el último punto registrado después de una interrupción | VERIFIED | [Reanudación limpia](VERIFICATION_REPORT.md#s30-22) |
| S30-23 | Al reanudar, la auditoría previa se reutiliza y se reabre únicamente la parte afectada por nueva evidencia o cambios | VERIFIED | [Auditoría incremental](VERIFICATION_REPORT.md#s30-23) |

## Controles de cierre

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| G01 | Identificar los requisitos originales y documentar sus dependencias | VERIFIED | [Revisión de entrada](VERIFICATION_REPORT.md#entrada-del-bloque-06) |
| G02 | Revisar archivos modificados, nuevos y dependencias | VERIFIED | [Inventario del bloque](VERIFICATION_REPORT.md#inventario-del-bloque-06) |
| G03 | Comprobar licencias y procedencia | VERIFIED | [Licencias y procedencia](VERIFICATION_REPORT.md#procedencia-del-bloque-06) |
| G04 | Compilar las configuraciones aplicables sobre la revisión de cierre | VERIFIED | [Compilaciones x64](VERIFICATION_REPORT.md#matriz-final-del-bloque-06) |
| G05 | Pasar todas las pruebas aplicables de S26 a S30 y las regresiones de S01 a S25 | VERIFIED | [Matriz y resultados por prueba](validation/S30-final.json) |
| G06 | Verificar integración, estabilidad y regresiones | VERIFIED | [Integración y estabilidad](VERIFICATION_REPORT.md#alcance-de-aceptación-del-bloque-06) |
| G07 | Completar la revisión defensiva de seguridad y estabilidad | VERIFIED | [Revisión defensiva](VERIFICATION_REPORT.md#alcance-de-aceptación-del-bloque-06) |
| G08 | Medir rendimiento con escenarios reproducibles | VERIFIED | [Series alternadas](BENCHMARK_RESULTS.md#control-ampliado-en-ventanas-de-veinte-segundos) |
| G09 | Actualizar documentación y contratos | VERIFIED | [Referencias comprobadas](INTERFACES.md) |
| G10 | Vincular evidencias con cada tarea y revisión | VERIFIED | [Inventario de cambios y evidencias](VERIFICATION_REPORT.md#alcance-de-aceptación-del-bloque-06) |
| G11 | Superar la auditoría independiente del SHA de cierre | VERIFIED | [Auditoría independiente](VERIFICATION_REPORT.md#auditoría-independiente-del-bloque-06) `2588d26c72ff9d48531a5b60695a0f9686b28c85` |
| G12 | Consolidar y cotejar el acta de cierre | VERIFIED | [Acta de cierre](VERIFICATION_REPORT.md#acta-de-cierre-del-bloque-06) |
