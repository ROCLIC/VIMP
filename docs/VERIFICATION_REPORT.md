# Informe de verificación de VIMP

## Bloque 1 · revisión de cierre del 14 de diciembre de 2026

**Estado** `BLOCK INCOMPLETE`. **Apartados** 1–5 de los 35 del plan original.
Esta revisión contabiliza **30 de 60 criterios verificados (50 %)**, 23 en curso y
7 pendientes. Los 12 controles de cierre siguen abiertos. El comando
`python scripts/check_blocks.py` obtiene los conteos vigentes desde la lista.
[Requisitos y controles de cierre](BLOCK_01_CHECKLIST.md).

## Objetivos y criterios

VIMP busca superar las capacidades técnicamente alcanzables que identifique la auditoría.
Cada comparación funcional debe fijar la versión, el recorrido y el resultado observable.
Para comparar rendimiento, fijar además carga, transporte, frecuencia de actualización,
duración, unidades y condiciones de red. Las mediciones sostenidas y el resultado
comparativo final se verifican en los [criterios de escala](BLOCK_05_CHECKLIST.md) y
[evaluación](BLOCK_07_CHECKLIST.md).

Las pruebas del mundo, los asientos y la red de esta fase se apoyan en salidas observables
del simulador y clientes propios. El recorrido del launcher sí requiere prueba gráfica
en Windows. La representación del mundo se comprueba cuando una capacidad de presentación
requiere una demo. [Contrato de simulación](ADAPTER.md) · [Prueba del launcher](../tests/launcher_smoke.py).

## Alcance de la auditoría

El árbol base de VIMP contiene 175 archivos versionados en
[`cdfa82ad75011f78b0c9b149c04d4a63a23d2ed4`](https://github.com/ROCLIC/VIMP/tree/cdfa82ad75011f78b0c9b149c04d4a63a23d2ed4).
Se cotejaron protocolos, detalles de transporte, pruebas, flujos de compilación y documentación.
El registro técnico interno conserva los hashes comprobados con `git ls-remote` el
14 de diciembre, los árboles de archivos y el desglose de evidencias por revisión.

La matriz interna cubre áreas prioritarias. El catálogo exhaustivo, las categorías por
módulo y la trazabilidad de historial, configuraciones y experimentos siguen pendientes.
La auditoría usa las pruebas independientes del videojuego y separa inspección de código,
ejecución funcional y mediciones publicadas. Cualquier comparación de rendimiento requiere
una carga y métricas equivalentes. [Contrato de VIMP](ADAPTER.md) · [Mediciones de VIMP](BENCHMARK_RESULTS.md).

El [catálogo de VIMP](BLOCK_01_CATALOG.md) fija cada capacidad del árbol auditado y
relaciona sus módulos, pruebas, valores de configuración y cambios desde la Alpha pública.

## Cierre del dedicado en Windows

El primer commit del bloque corrige `StatusFile::publish` en el cierre. El cambio reintenta
el reemplazo atómico cuando hay una lectura en curso. La prueba de directorio reprodujo
el fallo con el archivo abierto, comprobó que la corrección publica el estado final y
verificó que el directorio retira el servidor. [Implementación y prueba](https://github.com/ROCLIC/VIMP/commit/8ae9723e05377c8eee45b18a0598891f2f6ae24f).

## Procedencia en la instalación

La instalación anterior omitía `THIRD_PARTY.md` y la licencia de la receta. La regla común
de CMake ahora instala ambos avisos, la licencia y los archivos de referencia usados por
los enlaces relativos. La prueba falló en la instalación de la revisión anterior. Con
la nueva regla, compara los archivos byte por byte y resuelve los enlaces en un prefijo
temporal cuyo nombre contiene espacios. [Regla de instalación](../CMakeLists.txt) · [Regresión](../tests/install_provenance_smoke.py).

## Lectura de estado en Windows

El trabajo MSVC anterior registró un error de acceso al leer `status.json` al emitir
una invitación. La regresión reproduce en Windows una apertura exclusiva del archivo,
libera el bloqueo después del intento fallido y comprueba que el código resultante
permita ingresar al dedicado por UDP. La lectura compartida con el agente de presencia
reintenta los errores de acceso durante una ventana breve. La firma, la identidad y
la vigencia del estado se validan después de leer el archivo. [Fallo en CI](https://github.com/ROCLIC/VIMP/actions/runs/49218192868/job/151413433292) · [Lector](../services/status_file.py) · [Regresión](../tests/invite_smoke.py).

## Compilación, integración y regresiones

| Evidencia | Comando o recorrido | Resultado y revisión |
|---|---|---|
| Windows local | `cmake --build --preset windows-mingw` y `ctest --preset windows-mingw --output-on-failure` | 16 suites, con 126 casos C++ en la suite nativa. Revisión `cdfa82a` y repetición con el incremento de control del 14 de diciembre |
| Windows y Ubuntu | Compilación, CTest y empaquetado según la configuración de cada plataforma | [GitHub Actions en `cdfa82a`](https://github.com/ROCLIC/VIMP/actions/runs/49215839127) terminó con éxito en ambos trabajos |
| Sanitizadores de Ubuntu | Suite nativa con AddressSanitizer y UndefinedBehaviorSanitizer | [Trabajo de Ubuntu en `cdfa82a`](https://github.com/ROCLIC/VIMP/actions/runs/49215839127/job/151405954969), satisfactorio |
| Asientos durante interrupción de transporte | Movimiento, entrada, salida y continuidad de dos sesiones en loopback. Corte simulado de 120 ms y retardo de envío de 40 ms | [Caso de prueba del incremento anterior](https://github.com/ROCLIC/VIMP/commit/cdfa82ad75011f78b0c9b149c04d4a63a23d2ed4). Pasó en la suite de Windows local y en CI |
| Carga | Sesiones, movimiento en cuatro zonas y benchmarks de relevancia | [Escenario, métricas y límites medidos](BENCHMARK_RESULTS.md). Las pruebas locales usan un solo equipo |

Los resultados funcionales anteriores conservan el alcance de su revisión. La puerta del
bloque exige además validar las entregas pendientes y registrar una auditoría final satisfactoria.

## Auditoría de benchmarks

Se inspeccionaron los bancos de las revisiones fijadas y se registraron en la matriz
interna sus herramientas, configuración, métricas y resultados publicados. El banco
de VIMP mide sesiones y movimiento sobre UDP local con bots y el dedicado. Los
escenarios inspeccionados también incluyen perfiles de red simulados y ensayos que
miden exclusivamente el coste por ciclo o paquete. Antes de comparar resultados, hay
que igualar el número de clientes, el movimiento, la duración, las condiciones de
transporte y las unidades. [Herramientas de VIMP](../tests/load_bots.cpp) · [Escenarios medidos](BENCHMARK_RESULTS.md).

## Pruebas de la puerta de calidad

`python scripts/check_blocks.py` validó los siete registros y los 35 apartados.
`python scripts/check_blocks.py --close 1` devolvió 1 porque hay requisitos y controles
pendientes. `--close 2` devolvió 1 porque el bloque activo es el 1. Las siete regresiones
del control pasaron con `python -m unittest discover -s tests -p block_gate_test.py`.
Cubren cierre válido, estados incompletos, evidencia faltante, IDs eliminados o duplicados,
resultado declarado incorrecto, avance con un bloque anterior abierto y aprobación
independiente ligada a la revisión evaluada.
[Implementación](../scripts/check_blocks.py) · [Pruebas](../tests/block_gate_test.py) · [CI](../.github/workflows/build.yml).

## Procedencia

El registro identifica la receta MIT vigente con su commit base, archivos, cambio local
y aviso. VIMP usa C++23 en el núcleo. El filtrado por relevancia y el análisis de manifiestos
usan implementaciones propias sobre sus contratos. El incremento de cierre y este control
se desarrollaron en VIMP. [Registro de procedencia](../THIRD_PARTY.md) · [Relevancia](../engine/synchronization/interest.cpp) · [SDK](SDK.md).

La revisión por archivo y dependencia de las incorporaciones candidatas sigue abierta.
La licencia general de VIMP es una dependencia de la evaluación de compatibilidad para
reutilización directa. [Criterios de procedencia](BLOCK_01_CHECKLIST.md#05-reutilización-y-adaptación).

## Auditoría independiente

La segunda revisión verificó los hashes y la evidencia de CI de VIMP. Identificó como
pendientes el inventario exhaustivo por módulo, la trazabilidad de las categorías y de
los cambios, un banco de pruebas comparable y las fichas de decisión por candidato.
Confirmó los datos de procedencia de la receta existente. Estos hallazgos mantienen
abierto el bloque 1. [Reanudación](NEXT_ACTIONS.md).
