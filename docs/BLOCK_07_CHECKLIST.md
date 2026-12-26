# Bloque 07. Orden de ejecución, evaluación y cierre

[Revisión de entrada](VERIFICATION_REPORT.md#entrada-del-bloque-07). La sección 31 define el orden de las fases. Las secciones 32 a 35 aplican sus criterios transversales al mismo trabajo. El recuento separa los 94 requisitos de los 12 controles.

## 31. Orden de ejecución obligatorio

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S31-01 | La fase 0 audita la revisión actual de VIMP y las referencias técnicas disponibles con revisiones identificables | VERIFIED | [Inventario inicial](VERIFICATION_REPORT.md#entrada-del-bloque-07) |
| S31-02 | La fase 1 corrige los errores prioritarios y la deuda técnica crítica detectada en la auditoría | VERIFIED | [Aislamiento y repetición](VERIFICATION_REPORT.md#foco-del-launcher) |
| S31-03 | La fase 2 verifica la red y el protocolo, incluidas conexiones, negociación y compatibilidad | PENDING | Suite de red y especificación versionada |
| S31-04 | La fase 3 entrega sincronización avanzada del mundo con escenarios de consistencia y recuperación | PENDING | Pruebas de sincronización y métricas reproducibles |
| S31-05 | La fase 4 desarrolla y verifica el ciclo de vida de entidades y el comportamiento de los vehículos | PENDING | Escenarios de entidades y vehículos con estado esperado |
| S31-06 | La fase 5 verifica la ejecución de Lua en cliente y servidor | PENDING | Recursos de prueba para ambos runtimes |
| S31-07 | La fase 6 completa el gestor de recursos y comprueba la compatibilidad progresiva y migración de recursos Lua existentes | PENDING | Matriz de recursos, pruebas del gestor y corpus de migración |
| S31-08 | La fase 7 entrega natives extensibles y el SDK con un recorrido funcional de desarrollo | PENDING | Registro de natives, SDK y recurso de ejemplo ejecutado |
| S31-09 | La fase 8 entrega NUI operativa y verifica la comunicación entre la interfaz y el recurso | PENDING | Recurso NUI de ejemplo y prueba de su ciclo de vida |
| S31-10 | La fase 9 verifica persistencia y bases de datos mediante reinicios y recuperaciones controladas | PENDING | Casos de restauración y conservación de estado |
| S31-11 | La fase 10 verifica voz multijugador entre sesiones de VIMP en escenarios definidos | PENDING | Pruebas de interacción de voz y guía de operación |
| S31-12 | La fase 11 verifica los controles defensivos de seguridad y antitrampas de VIMP | PENDING | Controles documentados y pruebas locales de su funcionamiento |
| S31-13 | La fase 12 verifica el launcher y el directorio de servidores con el recorrido de descubrimiento y conexión | PENDING | Pruebas integradas de registro, búsqueda y conexión |
| S31-14 | La fase 13 entrega los recorridos del panel administrativo con permisos y auditoría | PENDING | Pruebas de operaciones administrativas y registros |
| S31-15 | La fase 14 verifica que el framework modular de roleplay ejecuta sus módulos y contratos documentados | PENDING | Escenario de roleplay y pruebas de módulos |
| S31-16 | La fase 15 verifica publicación, instalación y actualización de recursos distribuidos | PENDING | Recorrido completo del repositorio de paquetes |
| S31-17 | La fase 16 ejecuta pruebas masivas y registra las condiciones y la carga efectiva | PENDING | Informes reproducibles del laboratorio de carga |
| S31-18 | La fase 17 verifica optimizaciones con mediciones anteriores y posteriores | PENDING | Benchmarks comparables y decisiones técnicas |
| S31-19 | La fase 18 valida las innovaciones propias de VIMP con casos de uso y pruebas | PENDING | Criterios de aceptación y resultados por innovación |
| S31-20 | La fase 19 repite la evaluación técnica con las capacidades implementadas y evidencia comparable | PENDING | Auditoría final y matriz técnica actualizada |
| S31-21 | El seguimiento respeta el orden de fases y registra la dependencia técnica que justifica cada reordenamiento | PENDING | Plan de implementación y decisiones de secuencia |
| S31-22 | Los componentes completos se verifican y conservan, y cualquier mejora se comprueba al integrarse con la base existente | PENDING | Auditoría del componente, prueba de su comportamiento previo y validación del cambio |

## 32. Matriz competitiva continua

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S32-01 | La matriz contrasta periódicamente VIMP con las dos referencias técnicas fijadas en la auditoría y registra fecha y alcance | PENDING | Revisiones comparadas y calendario de actualización |
| S32-02 | La valoración 0 corresponde a un área cuya funcionalidad está ausente en la revisión evaluada | PENDING | Inventario de código y comportamiento disponible |
| S32-03 | La valoración 1 corresponde a un área con diseño o prototipo documentado | PENDING | Diseño, prototipo localizable o ambos |
| S32-04 | La valoración 2 corresponde a una implementación parcial cuyo alcance se puede demostrar | PENDING | Código funcional parcial y operaciones aún pendientes |
| S32-05 | La valoración 3 corresponde a una implementación que funciona y cuenta con pruebas | PENDING | Pruebas y resultados de uso de la funcionalidad |
| S32-06 | La valoración 4 corresponde a una implementación madura con optimizaciones medidas | PENDING | Evidencia de operación estable y benchmarks de optimización |
| S32-07 | La valoración 5 exige demostrar una ventaja mediante pruebas comparables | PENDING | Metodología común, resultados reproducibles y alcance de la ventaja |
| S32-08 | Cada puntuación publicada se puede rastrear hasta código, pruebas o benchmarks verificables | PENDING | Referencias por valoración y comprobación de su alcance |
| S32-09 | La matriz registra por separado las ventajas de funcionalidad y las ventajas de rendimiento | PENDING | Criterios funcionales y métricas de rendimiento con resultados propios |
| S32-10 | Las puntuaciones aplican condiciones equivalentes con independencia de la integración con GTA VI o de un port disponible | PENDING | Control de condiciones experimentales y criterios neutrales de evaluación |
| S32-11 | Las comparaciones sin pruebas equivalentes se identifican como no verificables | PENDING | Registro de evidencia faltante o escenarios no equivalentes |

## 33. Criterios de finalización

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S33-01 | El cierre de la misión requiere evidencia de aceptación de todos los objetivos técnicamente alcanzables de la directiva | PENDING | Auditoría final, criterios cerrados y registro de límites técnicos |
| S33-02 | VIMP tiene una arquitectura modular con contratos y dependencias comprobables | PENDING | Diagrama de arquitectura y pruebas de integración |
| S33-03 | La red de VIMP demuestra optimizaciones en escenarios reproducibles | PENDING | Benchmarks de red y resultados de compatibilidad |
| S33-04 | El motor de sincronización mantiene un estado de mundo consistente en los escenarios de aceptación | PENDING | Pruebas de replicación, relevancia y recuperación |
| S33-05 | El sistema de entidades cubre los tipos y las operaciones del ciclo de vida definidos | PENDING | Matriz de entidades y pruebas de operaciones |
| S33-06 | El sistema de vehículos cumple los escenarios definidos de asignación, control y sincronización | PENDING | Pruebas de vehículos con varios clientes |
| S33-07 | Los runtimes Lua de cliente y servidor ejecutan sus recursos y APIs documentados | PENDING | Suite Lua y recursos de ejemplo para ambos lados |
| S33-08 | El ecosistema de recursos permite desarrollar, validar, cargar y operar recursos VIMP | PENDING | Recorrido de un recurso desde su creación hasta su ejecución |
| S33-09 | Se pueden añadir natives de manera extensible mediante contratos versionados | PENDING | Registro de natives y prueba de extensión |
| S33-10 | La compatibilidad progresiva de recursos Lua existentes se demuestra con migraciones verificadas | PENDING | Matriz de compatibilidad y casos ejecutados en VIMP |
| S33-11 | NUI funciona en un recorrido completo de interfaz, mensajes y ciclo de vida | PENDING | Prueba de extremo a extremo de un recurso NUI |
| S33-12 | El sistema de voz cumple los escenarios de comunicación multijugador definidos | PENDING | Pruebas de voz y registro de condiciones |
| S33-13 | La persistencia recupera datos válidos después de reinicios y fallos contemplados | PENDING | Escenarios de restauración y pruebas de integridad |
| S33-14 | Los controles de seguridad y sus límites se validan con pruebas defensivas | PENDING | Matriz de controles y evidencias de ejecución |
| S33-15 | El launcher permite descubrir servidores y completar la conexión en el flujo publicado | PENDING | Prueba de recorrido con el binario distribuido |
| S33-16 | El directorio de servidores acepta y publica instancias válidas y actualiza su estado | PENDING | Pruebas de registro, consulta y caducidad |
| S33-17 | El panel administrativo cumple los recorridos operativos con permisos y trazabilidad | PENDING | Pruebas del panel con roles diferenciados |
| S33-18 | El SDK permite desarrollar, comprobar y empaquetar un recurso utilizando herramientas publicadas | PENDING | Recorrido de desarrollo en un entorno limpio |
| S33-19 | El framework independiente de roleplay ejecuta los módulos previstos sobre VIMP | PENDING | Escenario funcional de roleplay con módulos verificables |
| S33-20 | Las herramientas de distribución publican, verifican, instalan y actualizan recursos | PENDING | Recorrido sobre un repositorio de paquetes |
| S33-21 | Las pruebas automatizadas cubren los criterios de aceptación y publican resultados rastreables | PENDING | Suites registradas y resultados de CI |
| S33-22 | Los benchmarks se reproducen con escenarios, configuración y resultados publicados | PENDING | Repetición verificada de las mediciones |
| S33-23 | La documentación vigente permite instalar, operar y desarrollar sobre VIMP | PENDING | Recorridos reproducidos a partir de las guías |
| S33-24 | Las innovaciones propias resuelven casos de uso definidos y cuentan con pruebas | PENDING | Evidencia funcional y mediciones aplicables por innovación |
| S33-25 | Cada afirmación de ventaja técnica se sustenta en evidencia comparable con la referencia evaluada | PENDING | Auditoría final de comparaciones y fuentes |

## 34. Prohibiciones

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S34-01 | Cada hoja de ruta da paso a trabajo verificable mientras haya tareas autorizadas y alcanzables | PENDING | Historial de implementación posterior a la planificación |
| S34-02 | El trabajo continúa con el siguiente incremento alcanzable después de cada funcionalidad entregada | PENDING | Registro de entregas y reanudación por tarea siguiente |
| S34-03 | Los pasos rutinarios avanzan con la autorización vigente y cada solicitud de aprobación corresponde a una necesidad identificable | PENDING | Registro de dependencias y autorizaciones requeridas |
| S34-04 | Toda eliminación de funcionalidad existente conserva una justificación técnica o de alcance verificable | PENDING | Revisión de cambios y pruebas del comportamiento afectado |
| S34-05 | El desarrollo conserva y mejora la base de VIMP y justifica técnicamente cualquier reemplazo integral | PENDING | Historial de cambios incrementales y decisiones de arquitectura |
| S34-06 | Los benchmarks publicados se corresponden con datos medidos y configuraciones reproducibles | PENDING | Datos, scripts de medición y resultados originales |
| S34-07 | Los resultados de pruebas publicados corresponden a ejecuciones reales y rastreables | PENDING | Reportes de pruebas y artefactos de ejecución |
| S34-08 | Cada resultado comunicado identifica su fuente y el alcance de lo realmente observado | PENDING | Contraste de afirmaciones con evidencia de la revisión |
| S34-09 | La evidencia de simulación se identifica como tal y la evidencia de integración real requiere un recorrido propio comprobado | PENDING | Informes con adaptador, entorno y alcance declarados |
| S34-10 | La reutilización de código cuenta con procedencia y licencia compatibles con su incorporación a VIMP | PENDING | Registro de procedencia, avisos y revisiones de licencia |
| S34-11 | Una funcionalidad se incorpora como disponible cuando puede ejecutar el comportamiento ofrecido | PENDING | Revisión de implementación y prueba de aceptación funcional |
| S34-12 | Los errores observados se registran con contexto y resultado de su investigación | PENDING | Reportes de ejecución y seguimiento de errores |
| S34-13 | Las pruebas configuradas informan el resultado real y cada exclusión conserva una justificación verificable | PENDING | Comparación de configuración de CI, cobertura de pruebas y resultados |
| S34-14 | Cada dependencia nueva cumple una necesidad técnica documentada de VIMP | PENDING | Revisión del manifiesto y justificación del cambio |
| S34-15 | Repositorio, artefactos y registros públicos se verifican para detectar secretos y credenciales antes de publicarlos | PENDING | Verificación de contenido, dependencias de entorno y artefactos de publicación |
| S34-16 | Las operaciones destructivas se ejecutan únicamente con autorización aplicable a su alcance | PENDING | Registro de autorización y de la operación realizada |
| S34-17 | Las declaraciones de superioridad se vinculan a evidencia verificable y comparable | PENDING | Matriz de afirmaciones y evidencia asociada |

## 35. Orden final de ejecución

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S35-01 | Al comenzar la ejecución, la auditoría se inicia de inmediato y conduce al primer incremento de implementación autorizado | PENDING | Registro inicial de auditoría y primera entrega de implementación |
| S35-02 | La auditoría identifica la revisión actual del repositorio de VIMP y las revisiones disponibles de las referencias técnicas | PENDING | Inventario con revisiones y fecha de consulta |
| S35-03 | La comparación identifica qué implementaciones resuelven mejor los problemas evaluados y documenta cómo se comprobó | PENDING | Criterios comunes, revisión técnica y evidencia reproducible |
| S35-04 | Cada solución reutilizada tiene licencia y procedencia verificadas | PENDING | Registro de componentes incorporados y revisión de licencias |
| S35-05 | Las soluciones aprovechadas se adaptan, mejoran e integran mediante los contratos y pruebas de VIMP | PENDING | Cambios de integración y validación sobre la arquitectura existente |
| S35-06 | Se implementan las funcionalidades faltantes que son técnicamente alcanzables | PENDING | Lista de brechas, cambios y criterios de aceptación por funcionalidad |
| S35-07 | Cada incremento pertinente produce una compilación comprobable del proyecto | PENDING | Registros de compilación y revisión exacta |
| S35-08 | Cada incremento ejecuta las pruebas que corresponden a su alcance | PENDING | Reportes de pruebas y escenarios ejecutados |
| S35-09 | Los errores confirmados se corrigen y se vuelve a comprobar el comportamiento afectado | PENDING | Registro de hallazgos, correcciones y nueva ejecución |
| S35-10 | El rendimiento se optimiza con mejoras verificadas mediante mediciones repetibles | PENDING | Benchmarks antes y después, con alcance y entorno |
| S35-11 | La documentación se actualiza para reflejar lo que cambió y cómo se verifica | PENDING | Cambios de documentación asociados al incremento |
| S35-12 | El progreso conserva resultados, cambios, estado y próxima acción | PENDING | Entrada de desarrollo actualizada |
| S35-13 | Tras verificar un incremento, se continúa automáticamente con la siguiente tarea autorizada y alcanzable | PENDING | Historial de avance y transición entre tareas |
| S35-14 | El ciclo de construcción, pruebas, optimización, comparación y mejora se repite hasta cerrar los objetivos alcanzables | PENDING | Historial de iteraciones y auditoría final de objetivos |
| S35-15 | Ante un fallo se investiga, se corrige cuando es viable o se registra el bloqueo, y se continúa con tareas independientes | PENDING | Registro de diagnóstico y avance posterior |
| S35-16 | La ejecución toma las decisiones rutinarias dentro de los permisos y recursos disponibles | PENDING | Historial de acciones, restricciones y decisiones de implementación |
| S35-17 | VIMP conserva una identidad, arquitectura y experiencia de uso propias en las funcionalidades desarrolladas | PENDING | Revisión de arquitectura, procedencia y flujos de usuario |
| S35-18 | La plataforma demuestra calidad profesional, escalabilidad, seguridad, ventajas técnicas medidas y valor para comunidades de roleplay | PENDING | Evidencia de aceptación funcional, carga, seguridad y casos de uso |
| S35-19 | Cada entrega de ejecución incluye el trabajo realizado y su evidencia junto a las acciones planificadas | PENDING | Resultado de la entrega con implementación, pruebas y registro de avance |

## Controles de cierre

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| G01 | Identificar los requisitos originales y documentar sus dependencias | VERIFIED | [Inventario inicial](VERIFICATION_REPORT.md#entrada-del-bloque-07) |
| G02 | Revisar archivos modificados, nuevos y dependencias | PENDING | Revisión final del bloque 7 |
| G03 | Comprobar licencias y procedencia | PENDING | Revisión final del bloque 7 |
| G04 | Compilar las configuraciones aplicables sobre la revisión de cierre | PENDING | Revisión final del bloque 7 |
| G05 | Pasar todas las pruebas aplicables de S31 a S35 y las regresiones de S01 a S30 | PENDING | Revisión final del bloque 7 |
| G06 | Verificar integración, estabilidad y regresiones | PENDING | Revisión final del bloque 7 |
| G07 | Completar la revisión defensiva de seguridad y estabilidad | PENDING | Revisión final del bloque 7 |
| G08 | Medir rendimiento con escenarios reproducibles | PENDING | Revisión final del bloque 7 |
| G09 | Actualizar documentación y contratos | PENDING | Revisión final del bloque 7 |
| G10 | Vincular evidencias con cada tarea y revisión | PENDING | Revisión final del bloque 7 |
| G11 | Superar la auditoría independiente del SHA de cierre | PENDING | Revisión final del bloque 7 |
| G12 | Consolidar y cotejar el acta de cierre | PENDING | Revisión final del bloque 7 |
