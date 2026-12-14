# Bloque 1 · Auditoría y procedencia

## 01. Misión principal

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S01-01 | Desarrollar VIMP en su repositorio oficial | VERIFIED | [Historial de VIMP](https://github.com/ROCLIC/VIMP/commits/main/) |
| S01-02 | Aplicar ingeniería de C++23, Rust, motores multijugador, red, sistemas distribuidos, mundo abierto, Lua, seguridad, optimización, infraestructura, roleplay, pruebas y rendimiento según el área revisada | IN_PROGRESS | Las áreas abiertas requieren el catálogo S04-19 y la evaluación técnica de S05. [Inventario de VIMP](BLOCK_STATUS.md) |
| S01-03 | Identificar prácticas útiles y empezar mejoras propias hacia una plataforma de roleplay a gran escala | IN_PROGRESS | Depende del catálogo S04-19 y de las decisiones de S05. La validación de escala está registrada en S25. [Corrección propia](VERIFICATION_REPORT.md#cierre-del-dedicado-en-windows) |
| S01-04 | Fijar el objetivo de superar por capacidad técnicamente alcanzable y sus criterios de comparación | VERIFIED | [Objetivo y criterios](VERIFICATION_REPORT.md#objetivos-y-criterios). Su demostración final se comprueba en S32 y S34 |

## 02. Método de trabajo

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S02-01 | Trabajar directamente sobre VIMP con cambios utilizables, compilación, pruebas y correcciones comprobadas | VERIFIED | [Corrección de cierre](https://github.com/ROCLIC/VIMP/commit/8ae9723e05377c8eee45b18a0598891f2f6ae24f) · [Compilación y pruebas](https://github.com/ROCLIC/VIMP/actions/runs/49215839127) |
| S02-02 | Resolver decisiones reversibles y justificadas dentro del alcance autorizado. Continuar por requisitos tras cada validación sin aprobación o instrucciones rutinarias | VERIFIED | [Corrección y prueba](https://github.com/ROCLIC/VIMP/commit/8ae9723e05377c8eee45b18a0598891f2f6ae24f) · [Criterio de reanudación](NEXT_ACTIONS.md) |
| S02-03 | Investigar cada fallo, diseñar y aplicar la corrección, repetir pruebas y verificar regresiones antes de continuar | VERIFIED | [Reproducción y regresión del cierre](VERIFICATION_REPORT.md#cierre-del-dedicado-en-windows) |
| S02-04 | Repartir revisiones independientes cuando haya agentes disponibles y contrastar sus resultados con evidencia funcional | VERIFIED | [Segunda revisión y hallazgos](VERIFICATION_REPORT.md#auditoría-independiente) |
| S02-05 | Registrar bloqueos técnicos, restricciones de licencias o permisos, operaciones destructivas o irreversibles que requieren autorización y límites de ejecución. Continuar el trabajo independiente del bloque hasta su cierre verificable | VERIFIED | [Restricciones de incorporación](VERIFICATION_REPORT.md#procedencia) · [Inventario abierto y reanudación](NEXT_ACTIONS.md) |
| S02-06 | Reanudar el requisito pendiente después de cada incremento y pasar de bloque al superar su control completo | VERIFIED | [Proceso de cierre](BLOCK_STATUS.md#control-de-finalización) · [Regresiones del control](VERIFICATION_REPORT.md#pruebas-de-la-puerta-de-calidad) |
| S02-07 | Utilizar herramientas y recursos autorizados y revisar el resultado del trabajo delegado | VERIFIED | [Resultados de compilación y pruebas](VERIFICATION_REPORT.md#compilación-integración-y-regresiones) · [Revisión delegada](VERIFICATION_REPORT.md#auditoría-independiente) |

## 03. Simulación e integración futura

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S03-01 | Desarrollar y probar esta fase de forma independiente del videojuego, sus ports y sus versiones. Mantener fuera de la fase la conexión, modificación e integración interna | VERIFIED | [Contrato y alcance del adaptador](ADAPTER.md) · [Pruebas de la rama base](https://github.com/ROCLIC/VIMP/actions/runs/49215839127) |
| S03-02 | Evaluar capacidades de referencia con alcance independiente de cualquier acceso a un port o entorno del videojuego | VERIFIED | [Alcance de la revisión](VERIFICATION_REPORT.md#alcance-de-la-auditoría) |
| S03-03 | Usar un adaptador independiente con contrato previsto para una futura integración autorizada | VERIFIED | [Contrato de IGameAdapter](../adapters/interface/game_adapter.hpp) · [Arquitectura](ADAPTER.md) |
| S03-04 | Validar el mundo y su ciclo de entidades mediante simulación | VERIFIED | [Adaptador simulado](../adapters/mock/mock_game_adapter.cpp) · [Integración de red](../tests/network_tests.cpp) |
| S03-05 | Ejecutar clientes de prueba sin interfaz y bots de carga | VERIFIED | [Bots](../tests/load_bots.cpp) · [Mediciones](BENCHMARK_RESULTS.md) |
| S03-06 | Usar un entorno gráfico de demostración cuando el requisito dependa de la representación | VERIFIED | [Alcance de esta etapa y decisión de demostración](VERIFICATION_REPORT.md#objetivos-y-criterios) · [Prueba de interfaz del launcher](../tests/launcher_smoke.py) |
| S03-07 | Validar los recorridos funcionales con pruebas de integración | VERIFIED | [Suites registradas en CMake](../CMakeLists.txt) · [CI de la rama base](https://github.com/ROCLIC/VIMP/actions/runs/49215839127) |
| S03-08 | Ejercitar condiciones de red controladas y registrar el alcance de cada laboratorio | VERIFIED | [Pruebas de transporte](../tests/network_tests.cpp) · [Resultados de carga](BENCHMARK_RESULTS.md) |

## 04. Auditoría técnica

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S04-01 | Obtener las revisiones actuales de las dos referencias principales | VERIFIED | [Revisiones contrastadas](VERIFICATION_REPORT.md#alcance-de-la-auditoría) |
| S04-02 | Fijar y registrar cada hash de revisión analizado | VERIFIED | [Revisiones revisadas](VERIFICATION_REPORT.md#alcance-de-la-auditoría) |
| S04-03 | Inspeccionar los archivos fuente relevantes por módulo | IN_PROGRESS | La auditoría tiene evidencia fuente en áreas prioritarias. Completar recorrido por módulo y registrar alcance |
| S04-04 | Inspeccionar arquitectura, límites e interfaces entre componentes | IN_PROGRESS | Matriz de áreas disponible. Completar el inventario de módulos y fronteras |
| S04-05 | Revisar dependencias directas y transitivas relevantes | IN_PROGRESS | [Inventario de VIMP](../THIRD_PARTY_NOTICES.md). Falta reconciliar manifiestos, locks y módulos de las revisiones externas |
| S04-06 | Inspeccionar los contratos y versiones de los protocolos | VERIFIED | [Cobertura y alcance examinados](VERIFICATION_REPORT.md#alcance-de-la-auditoría) |
| S04-07 | Revisar transporte, sesiones, pérdida y latencia en los recorridos inspeccionados | VERIFIED | [Cobertura y alcance examinados](VERIFICATION_REPORT.md#alcance-de-la-auditoría) |
| S04-08 | Identificar algoritmos, supuestos, límites y escenarios de validación | IN_PROGRESS | Hay hallazgos para relevancia e interpolación. Completar el análisis por módulo |
| S04-09 | Inventariar módulos y responsabilidades de todas las revisiones | IN_PROGRESS | Árboles completos capturados. Falta terminar el cruce de responsabilidades y funcionalidades por módulo en S04-19. [Alcance](VERIFICATION_REPORT.md#alcance-de-la-auditoría) |
| S04-10 | Revisar pruebas, el comportamiento que comprueban y evidencia de ejecución o de inspección | IN_PROGRESS | Existe contraste en red, recursos y compilación. Completar la cobertura por módulo |
| S04-11 | Inspeccionar los benchmarks disponibles y documentar configuraciones, métricas, resultados y comparabilidad | IN_PROGRESS | [Escenarios propios](BENCHMARK_RESULTS.md). Completar el contraste de documentación y herramientas en las revisiones fijadas. La ejecución de comparativos posteriores figura en S25 y S32 |
| S04-12 | Inspeccionar sistemas de compilación, empaquetado y CI de cada revisión | IN_PROGRESS | Ya se contrastaron flujos de compilación. Queda completar configuración y artefactos por plataforma y distinguir prueba de empaquetado |
| S04-13 | Revisar el historial y explicar cambios relevantes desde la última base | IN_PROGRESS | Se identificó el avance upstream entre revisiones. Falta trazar los cambios por módulo |
| S04-14 | Contrastar documentación técnica con código y pruebas | IN_PROGRESS | Falta completar la correspondencia para cada módulo del inventario |
| S04-15 | Inspeccionar hojas de ruta y separar compromisos documentados de entregas | PENDING | Localizar los planes vigentes por revisión y anotar su relación con S04-20 |
| S04-16 | Inspeccionar configuraciones y valores predeterminados por componente | PENDING | Catalogar perfiles, ejemplos, límites y opciones de compilación |
| S04-17 | Inspeccionar implementaciones experimentales y registrar su evidencia de madurez | PENDING | Catalogar experimentos con revisión fijada y clasificar sus resultados |
| S04-18 | Sustentar los hallazgos con código, pruebas y procesos de compilación además de documentación | VERIFIED | [Método y alcance](VERIFICATION_REPORT.md#alcance-de-la-auditoría) |
| S04-19 | Identificar todas las funcionalidades por revisión y componente | IN_PROGRESS | Árboles completos y primera clasificación por directorio. Continuar el catálogo funcional por módulos con las dimensiones S04-03 a S04-17. [Alcance](VERIFICATION_REPORT.md#alcance-de-la-auditoría) |
| S04-20 | Clasificar cada función como verificada, parcial, experimental, simulada, documentada, ausente o no verificable | IN_PROGRESS | La matriz previa clasifica capacidades principales. Aplicar todas las categorías al catálogo S04-19 |
| S04-21 | Aplicar a VIMP la misma profundidad y escala en la rama revisada | IN_PROGRESS | [Mapa inicial de VIMP](BLOCK_STATUS.md). Faltan inventario exhaustivo y cruce de evidencia simétrica con S04-19 |
| S04-22 | Convertir brechas verificadas en mejoras de VIMP inmediatamente después de auditarlas | IN_PROGRESS | [Primera prueba de recuperación de red](https://github.com/ROCLIC/VIMP/commit/cdfa82ad75011f78b0c9b149c04d4a63a23d2ed4). Completar inventario y vincular sus resultados a mejoras |
| S04-23 | Mantener una matriz que identifique brechas concretas, alcance comparable y prioridades para igualar y superar cada capacidad | IN_PROGRESS | Depende de S04-19 a S04-21. Señalar los escenarios que deben comprobarse para una conclusión de rendimiento |

## 05. Reutilización y adaptación

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S05-01 | Revisar las implementaciones de las dos referencias principales, la auxiliar y bibliotecas abiertas relevantes | IN_PROGRESS | Se revisaron áreas de red, recursos y compilación. Registrar candidatos concretos por área del catálogo S04-19 |
| S05-02 | Analizar en detalle el funcionamiento y el contexto de cada candidato | IN_PROGRESS | Falta una ficha por candidato con algoritmo, supuestos, llamadas y pruebas |
| S05-03 | Verificar la licencia del archivo, el componente y sus dependencias por revisión | IN_PROGRESS | [Procedencia actual de VIMP](../THIRD_PARTY.md). Ampliar el examen por archivo de los candidatos externos |
| S05-04 | Determinar compatibilidad con la licencia de VIMP para cada candidato y registrar la decisión de incorporación directa o implementación propia | IN_PROGRESS | La licencia general de VIMP está pendiente de declaración. Registrar por candidato si la incorporación directa es viable y cómo satisfacer el requisito funcional |
| S05-05 | Evaluar calidad técnica y mantenimiento de cada candidato | PENDING | Requiere fichas concretas S05-02, pruebas y revisión de consumo y complejidad |
| S05-06 | Revisar vulnerabilidades y fallos arquitectónicos de candidatos desde una perspectiva defensiva | PENDING | Requiere candidatos con límites conocidos y revisión de flujos de datos y entradas |
| S05-07 | Registrar la decisión de reutilizar con licencia compatible o implementar de forma independiente | IN_PROGRESS | [Decisión de procedencia actual](../THIRD_PARTY.md). Completar por candidato de S05-01 |
| S05-08 | Adaptar las mejoras elegidas a los contratos y dependencias de VIMP | IN_PROGRESS | [Arquitectura vigente](ARCHITECTURE.md). Demostrar la integración por candidato seleccionado |
| S05-09 | Optimizar las mejoras incorporadas con una línea base y carga comparable | IN_PROGRESS | [Mediciones en VIMP](BENCHMARK_RESULTS.md). Registrar el alcance por adaptación individual |
| S05-10 | Integrar pruebas automatizadas por mejora incorporada | IN_PROGRESS | [Suites actuales](../CMakeLists.txt). Vincular cada práctica adaptada a su caso de prueba |
| S05-11 | Medir los resultados de cada adaptación en el mismo escenario antes y después del cambio | IN_PROGRESS | [Benchmarks propios](BENCHMARK_RESULTS.md). Depende de la selección y de escenarios reproducibles por adaptación |
| S05-12 | Conservar atribuciones, avisos y obligaciones de material incorporado y respetar la autorización del titular para cualquier cambio de licencia de VIMP | VERIFIED | [Receta y aviso conservados](../THIRD_PARTY.md) · [Licencia de la receta](../cmake/vcpkg-ports/LICENSE.txt) |
| S05-13 | Evaluar C++23 o una interfaz segura y mantenible para candidatos Rust con ventajas demostrables | PENDING | Completar S05-01 y documentar alternativas de arquitectura para cada candidato pertinente |
| S05-14 | Introducir Rust solo si la evaluación justifica una ventaja frente a la solución en C++23 | VERIFIED | [Compilación de VIMP](../CMakeLists.txt) · [Decisión de implementación](VERIFICATION_REPORT.md#procedencia) |
| S05-15 | Excluir de incorporaciones vulnerabilidades, errores arquitectónicos y dependencias innecesarias | PENDING | Requiere auditoría defensiva y decisión registrada en S05-05 y S05-06 |
| S05-16 | Excluir código incompatible, propietario sin permiso, específico del videojuego o incompatible con la distribución | VERIFIED | [Política y alcance de la incorporación revisada](VERIFICATION_REPORT.md#procedencia) |
| S05-17 | Implementar de forma independiente con conceptos generales y especificaciones permitidas cuando la reutilización directa quede impedida | VERIFIED | [Decisión y ejemplos comprobables en VIMP](VERIFICATION_REPORT.md#procedencia) |
| S05-18 | Mantener el registro con origen, licencia, revisión, archivos y modificaciones | VERIFIED | [Registro de procedencia](../THIRD_PARTY.md) |

## Controles de cierre

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| G01 | Todos los requisitos originales están identificados y las dependencias están registradas | TESTING | Contraste de la lista con los cinco apartados y la revisión independiente |
| G02 | Archivos creados y modificados y dependencias revisadas | TESTING | Revisar el incremento de control y el inventario completo de auditoría |
| G03 | Compatibilidad de licencias y procedencia comprobadas | IN_PROGRESS | Depende de S05-03 y S05-04 y de las decisiones registradas por candidato |
| G04 | Compilaciones aplicables satisfactorias para la revisión de cierre | TESTING | Base verificada en Windows y Ubuntu. Falta cerrar el alcance completo del bloque |
| G05 | Todas las pruebas aplicables pasan en la revisión de cierre | TESTING | [CI de la línea base](https://github.com/ROCLIC/VIMP/actions/runs/49215839127). Pendiente de la revisión de cierre |
| G06 | Integración, estabilidad y pruebas de regresión comprobadas | TESTING | [CI de la línea base](https://github.com/ROCLIC/VIMP/actions/runs/49215839127). Ampliar con pruebas asociadas a requisitos abiertos |
| G07 | Revisión defensiva de seguridad y estabilidad completada | PENDING | Depende de S05-06 y del catálogo de superficies de la revisión |
| G08 | Rendimiento medido cuando corresponda, con protocolo y alcance explícitos | PENDING | Depende de S04-11, S04-23 y S05-11 |
| G09 | Documentación actualizada para el alcance completo | TESTING | Inventario actual en revisión. Faltan evidencias de requisitos abiertos |
| G10 | Evidencias rastreables por tarea y revisión registradas | IN_PROGRESS | [Informe de verificación](VERIFICATION_REPORT.md). Vincular evidencia para cada fila abierta antes del cierre |
| G11 | Auditoría independiente final superada | FAILED | La segunda revisión identificó brechas abiertas. Repetir la auditoría después de resolverlas. [Hallazgos](VERIFICATION_REPORT.md#auditoría-independiente) |
| G12 | Informe de cierre completo y coherente con los resultados | IN_PROGRESS | [Informe de verificación](VERIFICATION_REPORT.md) |
