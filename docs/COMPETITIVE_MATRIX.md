# Matriz de evaluación técnica de VIMP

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
