# Bloque 1 · Auditoría y procedencia

## 01. Misión principal

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S01-01 | Desarrollar VIMP en su repositorio oficial | VERIFIED | [Historial de VIMP](https://github.com/ROCLIC/VIMP/commits/main/) |
| S01-02 | Aplicar ingeniería de C++23, Rust, motores multijugador, red, sistemas distribuidos, mundo abierto, Lua, seguridad, optimización, infraestructura, roleplay, pruebas y rendimiento según el área revisada | VERIFIED | [Cruce de módulos y entornos](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia) · [Análisis de decisiones y pruebas](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1) |
| S01-03 | Identificar prácticas útiles y empezar mejoras propias hacia una plataforma de roleplay a gran escala | VERIFIED | [Brechas medibles](VERIFICATION_REPORT.md#brechas-priorizadas-de-vimp) · [Implementaciones y métricas de las fichas](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1). La validación de escala está registrada en S25 |
| S01-04 | Fijar el objetivo de superar por capacidad técnicamente alcanzable y sus criterios de comparación | VERIFIED | [Objetivo y criterios](VERIFICATION_REPORT.md#objetivos-y-criterios). Su demostración final se comprueba en S32 y S34 |

## 02. Método de trabajo

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S02-01 | Trabajar directamente sobre VIMP con cambios utilizables, compilación, pruebas y correcciones comprobadas | VERIFIED | [Corrección de cierre](https://github.com/ROCLIC/VIMP/commit/8ae9723e05377c8eee45b18a0598891f2f6ae24f) · [Compilación y pruebas](https://github.com/ROCLIC/VIMP/actions/runs/49215839127) |
| S02-02 | Resolver decisiones reversibles y justificadas dentro del alcance autorizado. Continuar por requisitos tras cada validación sin aprobación o instrucciones rutinarias | VERIFIED | [Corrección y prueba](https://github.com/ROCLIC/VIMP/commit/8ae9723e05377c8eee45b18a0598891f2f6ae24f) · [Criterio de reanudación](NEXT_ACTIONS.md) |
| S02-03 | Investigar cada fallo, diseñar y aplicar la corrección, repetir pruebas y verificar regresiones antes de continuar | VERIFIED | [Reproducción y regresión del cierre](VERIFICATION_REPORT.md#cierre-del-dedicado-en-windows) |
| S02-04 | Repartir revisiones independientes cuando haya agentes disponibles y contrastar sus resultados con evidencia funcional | VERIFIED | [Segunda revisión y hallazgos](VERIFICATION_REPORT.md#auditoría-independiente-del-bloque-01) |
| S02-05 | Registrar bloqueos técnicos, restricciones de licencias o permisos, operaciones destructivas o irreversibles que requieren autorización y límites de ejecución. Continuar el trabajo independiente del bloque hasta su cierre verificable | VERIFIED | [Restricciones de incorporación](VERIFICATION_REPORT.md#procedencia) · [Inventario abierto y reanudación](NEXT_ACTIONS.md) |
| S02-06 | Reanudar el requisito pendiente después de cada incremento y pasar de bloque al superar su control completo | VERIFIED | [Proceso de cierre](BLOCK_STATUS.md#control-de-finalización) · [Regresiones del control](VERIFICATION_REPORT.md#pruebas-de-la-puerta-de-calidad) |
| S02-07 | Utilizar herramientas y recursos autorizados y revisar el resultado del trabajo delegado | VERIFIED | [Resultados de compilación y pruebas](VERIFICATION_REPORT.md#compilación-integración-y-regresiones) · [Revisión delegada](VERIFICATION_REPORT.md#auditoría-independiente-del-bloque-01) |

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
| S04-03 | Inspeccionar los archivos fuente relevantes por módulo | VERIFIED | [Inventarios de módulos y cobertura](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia) · [Fuentes de VIMP](BLOCK_01_CATALOG.md) |
| S04-04 | Inspeccionar arquitectura, límites e interfaces entre componentes | VERIFIED | [Cruce de arquitectura y contratos](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia) · [Arquitectura de VIMP](ARCHITECTURE.md) |
| S04-05 | Revisar dependencias directas y transitivas relevantes | VERIFIED | [Resolución observada, manifiestos y locks por revisión](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia) · [Avisos de VIMP](../THIRD_PARTY_NOTICES.md) |
| S04-06 | Inspeccionar los contratos y versiones de los protocolos | VERIFIED | [Cobertura y alcance examinados](VERIFICATION_REPORT.md#alcance-de-la-auditoría) |
| S04-07 | Revisar transporte, sesiones, pérdida y latencia en los recorridos inspeccionados | VERIFIED | [Cobertura y alcance examinados](VERIFICATION_REPORT.md#alcance-de-la-auditoría) |
| S04-08 | Identificar algoritmos, supuestos, límites y escenarios de validación | VERIFIED | [Algoritmos y clases de evidencia](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia) · [Fichas de decisión](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1) |
| S04-09 | Inventariar módulos y responsabilidades de todas las revisiones | VERIFIED | [Árboles y cruce de responsabilidades](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia) |
| S04-10 | Revisar pruebas, el comportamiento que comprueban y evidencia de ejecución o de inspección | VERIFIED | [Ejecución, inspección y alcance por entorno](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia) · [Resultados de VIMP](VERIFICATION_REPORT.md#compilación-integración-y-regresiones) |
| S04-11 | Inspeccionar los benchmarks disponibles y documentar configuraciones, métricas, resultados y comparabilidad | VERIFIED | [Métodos y límites de la inspección](VERIFICATION_REPORT.md#auditoría-de-benchmarks) · [Escenarios propios](BENCHMARK_RESULTS.md). La ejecución de comparativos figura en S25 y S32 |
| S04-12 | Inspeccionar sistemas de compilación, empaquetado y CI de cada revisión | VERIFIED | [Contraste de flujos, empaquetado y herramientas](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia) · [Validación de instalación](VERIFICATION_REPORT.md#procedencia-en-la-instalación) |
| S04-13 | Revisar el historial y explicar cambios relevantes desde la última base | VERIFIED | [Historial por familia y revisiones de entrada](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia) · [Cambios desde la Alpha de VIMP](BLOCK_01_CATALOG.md#configuración-compilación-e-historial) |
| S04-14 | Contrastar documentación técnica con código y pruebas | VERIFIED | [Cruce de documentación y resultados](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia) · [Catálogo de VIMP](BLOCK_01_CATALOG.md) |
| S04-15 | Inspeccionar hojas de ruta y separar compromisos documentados de entregas | VERIFIED | [Cruce de historial y hoja de ruta](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia) · [Plan de VIMP](ROADMAP.md) |
| S04-16 | Inspeccionar configuraciones y valores predeterminados por componente | VERIFIED | [Defaults y configuración por revisión](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia) · [Configuración de VIMP](DEVELOPMENT.md#configuración-del-servidor) |
| S04-17 | Inspeccionar implementaciones experimentales y registrar su evidencia de madurez | VERIFIED | [Simulación, experimentos y límites](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia) · [Auditoría de arneses](VERIFICATION_REPORT.md#auditoría-de-benchmarks) |
| S04-18 | Sustentar los hallazgos con código, pruebas y procesos de compilación además de documentación | VERIFIED | [Método y alcance](VERIFICATION_REPORT.md#alcance-de-la-auditoría) |
| S04-19 | Identificar todas las funcionalidades por revisión y componente | VERIFIED | [Cruce de los catálogos por revisión y módulo](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia) · [Catálogo de VIMP](BLOCK_01_CATALOG.md) |
| S04-20 | Clasificar cada función como verificada, parcial, experimental, simulada, documentada, ausente o no verificable | VERIFIED | [Escala y clases por módulo](BLOCK_01_CATALOG.md) · [Alcances de evidencia cruzados](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia) |
| S04-21 | Aplicar a VIMP la misma profundidad y escala en la rama revisada | VERIFIED | [Catálogo de fuentes, capacidades, pruebas, compilación, configuraciones e historial de VIMP](BLOCK_01_CATALOG.md) |
| S04-22 | Convertir brechas verificadas en mejoras de VIMP inmediatamente después de auditarlas | VERIFIED | [Corrección de procedencia en la instalación](VERIFICATION_REPORT.md#procedencia-en-la-instalación) · [Recuperación de lectura en Windows](VERIFICATION_REPORT.md#lectura-de-estado-en-windows) |
| S04-23 | Mantener una matriz que identifique brechas concretas, alcance comparable y prioridades para igualar y superar cada capacidad | VERIFIED | [Matriz de brechas y criterios verificables](VERIFICATION_REPORT.md#brechas-priorizadas-de-vimp) |

## 05. Reutilización y adaptación

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S05-01 | Revisar las implementaciones de las dos referencias principales, la auxiliar y bibliotecas abiertas relevantes | VERIFIED | [Selección por módulo y bibliotecas con procedencia](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1) · [Cruce de fuentes](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia) |
| S05-02 | Analizar en detalle el funcionamiento y el contexto de cada candidato | VERIFIED | [Cuatro fichas con comportamiento, alcance, implementación y pruebas](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1) |
| S05-03 | Verificar la licencia del archivo, el componente y sus dependencias por revisión | VERIFIED | [Análisis por candidato y alcance de las fuentes](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1) · [Aviso y commit de la receta](../THIRD_PARTY.md) · [Dependencias instaladas](../THIRD_PARTY_NOTICES.md) |
| S05-04 | Determinar compatibilidad con la licencia de VIMP para cada candidato y registrar la decisión de incorporación directa o implementación propia | VERIFIED | [Decisiones de incorporación y límites de compatibilidad](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1) · [Registro de material directo](../THIRD_PARTY.md) |
| S05-05 | Evaluar calidad técnica y mantenimiento de cada candidato | VERIFIED | [Límites, costes y alternativas por candidato](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1) |
| S05-06 | Revisar vulnerabilidades y fallos arquitectónicos de candidatos desde una perspectiva defensiva | VERIFIED | [Revisión de autoridad, entradas, límites y lectura](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1) · [Controles de VIMP](SECURITY.md) |
| S05-07 | Registrar la decisión de reutilizar con licencia compatible o implementar de forma independiente | VERIFIED | [Selección, alternativas y justificación](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1) |
| S05-08 | Adaptar las mejoras elegidas a los contratos y dependencias de VIMP | VERIFIED | [Código e integración por candidato](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1) |
| S05-09 | Optimizar las mejoras incorporadas con una línea base y carga comparable | VERIFIED | [Base, muestras y alcance de las mejoras medibles](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1) · [Escenarios de relevancia](BENCHMARK_RESULTS.md#cuatro-zonas-con-jugadores-en-movimiento) |
| S05-10 | Integrar pruebas automatizadas por mejora incorporada | VERIFIED | [Implementaciones y regresiones por candidato](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1) |
| S05-11 | Medir los resultados de cada adaptación en el mismo escenario antes y después del cambio | VERIFIED | [Comparaciones de relevancia, codificación, instalación y lectura](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1). Se registra el alcance funcional de las capacidades nuevas y el límite de las comparaciones |
| S05-12 | Conservar atribuciones, avisos y obligaciones de material incorporado y respetar la autorización del titular para cualquier cambio de licencia de VIMP | VERIFIED | [Receta y aviso conservados](../THIRD_PARTY.md) · [Licencia de la receta](../cmake/vcpkg-ports/LICENSE.txt) |
| S05-13 | Evaluar C++23 o una interfaz segura y mantenible para candidatos Rust con ventajas demostrables | VERIFIED | [Comparación de alternativas, contratos y toolchains](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1) · [Arquitectura de VIMP](ARCHITECTURE.md) |
| S05-14 | Introducir Rust solo si la evaluación justifica una ventaja frente a la solución en C++23 | VERIFIED | [Compilación de VIMP](../CMakeLists.txt) · [Decisión de implementación](VERIFICATION_REPORT.md#procedencia) |
| S05-15 | Excluir de incorporaciones vulnerabilidades, errores arquitectónicos y dependencias innecesarias | VERIFIED | [Revisión defensiva y decisiones de los candidatos seleccionados](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1) |
| S05-16 | Excluir código incompatible, propietario sin permiso, específico del videojuego o incompatible con la distribución | VERIFIED | [Política y alcance de la incorporación revisada](VERIFICATION_REPORT.md#procedencia) |
| S05-17 | Implementar de forma independiente con conceptos generales y especificaciones permitidas cuando la reutilización directa quede impedida | VERIFIED | [Decisión y ejemplos comprobables en VIMP](VERIFICATION_REPORT.md#procedencia) |
| S05-18 | Mantener el registro con origen, licencia, revisión, archivos y modificaciones | VERIFIED | [Registro de procedencia](../THIRD_PARTY.md) |

## Controles de cierre

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| G01 | Todos los requisitos originales están identificados y las dependencias están registradas | VERIFIED | [Inventario y cruce](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia) · [Control de orden e identificadores](BLOCK_STATUS.md#control-de-finalización) |
| G02 | Archivos creados y modificados y dependencias revisadas | VERIFIED | [Fuentes, dependencias y comportamiento auditados](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia) · [Catálogo trazable](BLOCK_01_CATALOG.md) |
| G03 | Compatibilidad de licencias y procedencia comprobadas | VERIFIED | [Decisiones y licencias de las incorporaciones seleccionadas](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1) · [Avisos instalados](VERIFICATION_REPORT.md#procedencia-en-la-instalación) |
| G04 | Compilaciones aplicables satisfactorias para la revisión de cierre | VERIFIED | [Compilación MSVC y Ubuntu del SHA auditado](https://github.com/ROCLIC/VIMP/actions/runs/49221566738) · [Validación local](VERIFICATION_REPORT.md#compilación-integración-y-regresiones) |
| G05 | Todas las pruebas aplicables pasan en la revisión de cierre | VERIFIED | [CTest, sanitizadores y puerta de cierre del SHA auditado](https://github.com/ROCLIC/VIMP/actions/runs/49221566738) |
| G06 | Integración, estabilidad y pruebas de regresión comprobadas | VERIFIED | [Instalación, invitaciones, launcher y regresiones de red](VERIFICATION_REPORT.md#compilación-integración-y-regresiones) · [CI del SHA auditado](https://github.com/ROCLIC/VIMP/actions/runs/49221566738) |
| G07 | Revisión defensiva de seguridad y estabilidad completada | VERIFIED | [Revisión defensiva de candidatos, límites y alternativas](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1) · [Regresión del control](VERIFICATION_REPORT.md#pruebas-de-la-puerta-de-calidad) |
| G08 | Rendimiento medido cuando corresponda, con protocolo y alcance explícitos | VERIFIED | [Comparaciones locales y límites](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1) · [Configuración y métricas de relevancia](BENCHMARK_RESULTS.md#cuatro-zonas-con-jugadores-en-movimiento) |
| G09 | Documentación actualizada para el alcance completo | VERIFIED | [Catálogo de VIMP](BLOCK_01_CATALOG.md) · [Informe y brechas](VERIFICATION_REPORT.md) · [Configuración y flujo de trabajo](DEVELOPMENT.md) |
| G10 | Evidencias rastreables por tarea y revisión registradas | VERIFIED | [Revisiones, ejecuciones y registros del bloque](VERIFICATION_REPORT.md#compilación-integración-y-regresiones) · [Resultados por candidato](VERIFICATION_REPORT.md#fichas-de-decisión-del-bloque-1) |
| G11 | Auditoría independiente final superada | VERIFIED | `427b39a765d7e38fdf8383f74e0fcf1a1347e2fa` · [Aprobación independiente](VERIFICATION_REPORT.md#auditoría-independiente-del-bloque-01) |
| G12 | Informe de cierre completo y coherente con los resultados | VERIFIED | [Acta de verificación y revisiones publicadas](VERIFICATION_REPORT.md) |
