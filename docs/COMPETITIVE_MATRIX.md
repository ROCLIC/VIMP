# Matriz de evaluación técnica de VIMP

## Evaluación del bloque 7

**26 de diciembre de 2026.** [Revisiones de entrada](VERIFICATION_REPORT.md#entrada-del-bloque-07) · [Datos por ejecución y huellas de binarios](validation/S32-loopback.json) · [Aceptación funcional](BLOCK_07_EVIDENCE.md).

Se conservan dos referencias de laboratorio, A y B, con revisiones fijas. Sus nombres y los inventarios externos se mantienen en el archivo de auditoría privado. El 14 de diciembre se midió el [escenario inicial](validation/s07-31-udp-loopback.csv) en VIMP `5295495` y se registraron las dos referencias. El 26 se cotejaron las implementaciones disponibles y se repitió el ensayo con VIMP `149d6b3`. En cada revisión que cambie transporte o sincronización y antes de cada entrega, repetir ambos perfiles y conservar la revisión, condiciones, distribuciones y anomalías. Si cambian las referencias, volver a medir los tres sistemas.

### Escala de evidencia

| Valor | Requisito |
|---|---|
| 0 | Ausencia confirmada en la revisión y alcance evaluados. |
| 1 | Diseño o prototipo documentado. |
| 2 | Implementación parcial con un recorrido demostrable y límites identificados. |
| 3 | Funciona en el escenario y pasa sus pruebas. |
| 4 | Funcionamiento consolidado con regresiones y optimización medida. |
| 5 | Ventaja demostrada en una métrica concreta mediante ensayos comparables. |
| NV | Sin evidencia equivalente. No recibe valor numérico. |

La escala es la misma para las tres revisiones. La disponibilidad de un port o la integración con un videojuego no aporta puntos ni resta valor. La nota del producto propio se respalda en sus pruebas. `NV` en una referencia impide decidir una ventaja entre productos en esa fila. No se suman notas ni se deduce un ganador global.

### Funcionamiento

| Alcance probado | VIMP | A | B | Fuente |
|---|---:|---:|---:|---|
| Cuatro sesiones inmóviles, entrada y salida en dos perfiles | 3 | 3 | 3 | [18 pruebas](validation/S32-loopback.json) |
| Arquitectura e interfaces del adaptador | 3 | NV | NV | [Contratos](INTERFACES.md) y [pruebas](../tests/core_tests.cpp) |
| Red, negociación, rechazo y recuperación | 4 | NV | NV | [Motor](BLOCK_07_EVIDENCE.md#motor) y [coste](validation/S31-wire.csv) |
| Vistas, fragmentos e interés | 4 | NV | NV | [Validación de la selección](../tests/interest_bench.cpp) y [perfil completo](validation/S31-tick.json) |
| Entidades y ciclo de vida | 3 | NV | NV | [Generaciones](../tests/entity_tests.cpp) |
| Vehículos, asignación de asientos y autoridad | 3 | NV | NV | [Flota](../tests/vehicle_fleet_smoke.py) y [viajeros](../tests/vehicle_seating_smoke.py) |
| Lua en ambos extremos | 3 | NV | NV | [Ejecución](../tests/script_tests.cpp) |
| Recursos, cuotas y recuperación | 3 | NV | NV | [Gestión](../tests/resource_tests.cpp) |
| Migración del subconjunto admitido | 3 | NV | NV | [Recorrido convertido](../tests/migrated_resource_smoke.py) |
| Natives y SDK | 3 | NV | NV | [Versionado](../tests/native_tests.cpp) y [paquete](BLOCK_07_EVIDENCE.md#recurso-desde-cero) |
| NUI y mensajería | 3 | NV | NV | [Interfaz](../tests/nui_demo_smoke.py) |
| Persistencia | 3 | NV | NV | [Recuperación](../tests/resource_storage_smoke.py) |
| Voz | 3 | NV | NV | [Códec](../tests/voice_tests.cpp) y [sesiones](../tests/network_tests.cpp) |
| Seguridad y autorización | 3 | NV | NV | [Límites](SECURITY.md) y [entrada](../tests/invite_smoke.py) |
| Launcher y conexión | 3 | NV | NV | [Entrega pública](BLOCK_07_EVIDENCE.md#entrega-pública) |
| Directorio | 3 | NV | NV | [Publicación](../tests/directory_smoke.py) |
| Panel | 3 | NV | NV | [Operación en navegador](../tests/panel_browser.py) |
| Roleplay modular | 3 | NV | NV | [Contratos](../tests/roleplay_smoke.py) |
| Distribución | 3 | NV | NV | [Ciclo del repositorio](../tests/repository_smoke.py) |
| Carga, medición y automatización | 3 | NV | NV | [Escalones](BLOCK_07_EVIDENCE.md#escala) y [fases](validation/S31-phases.json) |
| Diagnóstico de réplicas | 3 | NV | NV | [Inspector](../tests/inspector_browser.py) |

Las tres implementaciones completaron el objetivo de sesión. A ordena eventos fiables y conserva poses por entidad. B incorpora tiempo de pose individual en vistas divididas. Son soluciones adecuadas para aceptar actualizaciones independientes. VIMP exige una vista válida antes de reemplazar la anterior, lo que protege la coherencia de conjuntos de entidades y asientos. Se mantiene este contrato, probado en [ensamblado](../tests/world_assembly_tests.cpp). No se ha medido una ventaja funcional entre las tres estrategias.

### Rendimiento comparable

Cuatro procesos cliente y un servidor por turno en Windows x64, Release, loopback IPv4. Objetivo de publicación de hasta 20 Hz. VIMP usa un mundo vacío, 16 plazas, tick de 100 Hz y clientes interactivos sin entrada durante 6700 ms. A reproduce dos puntos nulos en los segundos 0 y 12. B usa centro, radio y velocidad nulos. Ambos clientes de referencia duran siete segundos. Los programas ejecutan sus políticas normales de actualización.

Para repetir, inicia un relé UDP por cliente y espera al servidor. Desde el inicio del bombeo de los cuatro relés usa reloj monotónico, conserva dirección y tamaño de cada carga antes de reenviarla y cuenta la ventana [1,25 s, 5,25 s). En el segundo perfil retrasa cada entrega 35 ms y descarta entradas en [2,75 s, 2,90 s) en ambos sentidos. Termina a los 7,8 s. Verifica el saludo y salida de los cuatro clientes y contrasta altas y bajas del servidor. Alterna VIMP/A/B, B/A/VIMP y VIMP/A/B. En cada ronda ejecuta primero el perfil base y después el perturbado. Las [capturas resumidas](validation/S32-loopback.json) permiten recalcular las medianas. Para volver a ejecutar las referencias se necesitan los binarios y el arnés externos identificados por sus huellas.

| Perfil | Sistema | Mediana subida en bytes | Mediana bajada en bytes | Mediana del total por ensayo | Valor para tráfico ofrecido |
|---|---|---:|---:|---:|---:|
| Base | VIMP | 1983 | 26402 | 28385 | 5 |
| Base | A | 25720 | 63616 | 89336 | 3 |
| Base | B | 16176 | 44531 | 60657 | 3 |
| Perturbado | VIMP | 1930 | 26867 | 28866 | 5 |
| Perturbado | A | 25720 | 63616 | 89336 | 3 |
| Perturbado | B | 16176 | 47498 | 63624 | 3 |

El total se calcula antes de obtener la mediana. Se cuentan bytes de carga útil UDP, incluidos los descartados por el relé. Las tres implementaciones completaron las sesiones en los seis ensayos de cada una. La mayor muestra de VIMP (28 965 bytes) quedó por debajo de la menor de ambas referencias (60 320 bytes). Solo se valora con 5 el menor tráfico ofrecido para **cuatro participantes inmóviles**. VIMP mantiene la posición sin enviar órdenes de movimiento en reposo. Las referencias siguen transmitiendo poses. Los formatos y cadencias efectivas difieren. Coste por mensaje equivalente, CPU, calidad perceptiva, tráfico con movimiento, capacidad de un mundo y latencia relativa se mantienen en NV.

## Historial del bloque 6

La comparación usa la [Alpha publicada](TECHNICAL-AUDIT.md), la [entrada del bloque](VERIFICATION_REPORT.md#entrada-del-bloque-06) y cambios de la rama principal. Las cifras proceden de pruebas propias. Un resultado de laboratorio solo permite comparar las condiciones y revisiones indicadas.

| Pregunta técnica | Referencia | Resultado y criterio de decisión |
|---|---|---|
| ¿Cuánto cuesta elegir entidades? | 17,11 µs por consulta densa antes del cambio | [8,89 µs con 1921588](VERIFICATION_REPORT.md#s26-18). Se conserva el conjunto de entidades del barrido y el orden por ID. |
| ¿Mejora el tick completo? | p95 de 9,93 y 28,46 ms con 500 y 1024 clientes | [8,05 y 21,62 ms](VERIFICATION_REPORT.md#s26-17). La repetición alternada también reduce el tick. El RTT requiere seguimiento independiente. |
| ¿Conviene repartir trabajo? | 512 vistas en serie, mediana 4151,6 µs | [Banco de trabajadores](VERIFICATION_REPORT.md#s26-04). La lectura concurrente es viable. Antes de integrarla hay que medir copia, espera y entrega dentro del tick. |
| ¿Vale la pena cambiar el almacén? | [EnTT y vector denso](VERIFICATION_REPORT.md#s26-09) | El vector copia antes, pero carece de validación generacional y componentes opcionales. Se conserva la semántica del almacén. |
| ¿Se puede limitar un recurso concreto? | Watchdog común y perfiles existentes | [Cuotas individuales de VM](VERIFICATION_REPORT.md#s27-05) aíslan tres tipos de fallo y sobreviven a la recarga. |
| ¿Cómo distinguir pérdida de réplica y visibilidad? | El escenario dispone de estado esperado | [Diagnóstico por destinatario](VERIFICATION_REPORT.md#s27-07) y [vista del receptor](VERIFICATION_REPORT.md#s27-10). Se detectan un milímetro y una ausencia deliberada. |
| ¿La revisión interopera con la publicada? | Dos binarios distintos que declaran la misma versión | [Cuatro cruces](VERIFICATION_REPORT.md#s27-16) verifican saludo, movimiento, dos snapshots y salida. Ninguna extrapolación a funciones opcionales. |
| ¿Cómo se recupera la operación? | Un intento de arranque inválido o una instalación alterada | [Supervisor](VERIFICATION_REPORT.md#s27-13) y [reversión del launcher](VERIFICATION_REPORT.md#s27-14) en procesos de ensayo. |

Para repetir las mediciones conserva los perfiles crudos fuera del repositorio y añade solo datos comparables y sin rutas privadas a [validation](validation). Ante diferencias revisa la [metodología](BENCHMARK_RESULTS.md) y registra la decisión con el alcance exacto de la mejora.
