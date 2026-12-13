# Banco local de sesiones de VIMP

`vimp-load-bots` crea su propio dedicado en `127.0.0.1` y conecta clientes UDP en
el mismo proceso. Cada cliente completa el saludo, mantiene su sesión durante la
medición y confirma el cierre. El dedicado verifica sesiones distintas y el
banco exige al menos un PONG nuevo por cliente durante la medición. Los bots
utilizan las capacidades básicas de sesión. El escenario representa conexiones
y heartbeats en loopback. [Prueba con personajes en movimiento](ALPHA.md).

Desde la raíz del repositorio en Windows, compila el objetivo y ejecuta una
prueba que mantenga conectados a los 1.000 clientes durante tres segundos.

```powershell
cmake --build --preset windows-mingw --target vimp-load-bots
.\build\windows-mingw\bin\vimp-load-bots.exe --bots 1000 --hold-ms 3000 --disconnect paced --format json
```

En Ubuntu, el ejecutable local está en `build/linux/bin/vimp-load-bots` tras
compilar el objetivo con el preset `linux`. Se admiten de 1 a 1.000 bots y de
2.000 a 30.000 ms de medición. CTest conserva 500 bots, tres segundos y cierre
simultáneo. Por encima de 500, el modo predeterminado `paced` usa lotes de ocho
solicitudes de cierre, separados por al menos 20 ms. `--disconnect burst`
solicita todos los cierres a la vez para medir ese escenario por separado.

## Cómo leer la salida JSON

| Campo | Medición |
|---|---|
| `connect_elapsed_ms`, `hold_elapsed_ms`, `disconnect_elapsed_ms` | Duraciones reales de conexión, medición y cierre, con el reloj monotónico |
| `rtt_ms` | Una muestra por cliente, la última respuesta PONG aceptada. Percentiles 95 y 99 por rango más próximo |
| `server_poll_ms` | Duración de cada llamada a `Server::poll` durante la medición. Incluye el procesamiento de red del servidor y se mide antes del sondeo de los clientes y de la pausa |
| `server_polls_per_second` | Número de llamadas a `Server::poll` por segundo transcurrido durante la medición |
| `client_pongs`, `server_pongs` | Respuestas de heartbeat aceptadas por clientes y servidor durante la medición |
| `server_received_messages`, `server_receive_calls` | Mensajes devueltos por el transporte y llamadas de recepción del servidor, incluidas las llamadas vacías, durante la medición |
| `process_cpu_ms` | Tiempo de CPU de todo el proceso transcurrido durante la medición. Incluye los clientes y los hilos del transporte. Puede quedar por debajo de la resolución del contador en cargas pequeñas |
| `process_peak_resident_bytes` | Pico de memoria residente del proceso hasta terminar la medición, incluido el arranque |

Windows consulta los contadores del proceso con las API del sistema. Linux usa
`getrusage(RUSAGE_SELF)`. Cuando un contador no está disponible, su valor es
`null`. [Tiempo de CPU en Windows](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-getprocesstimes) · [Memoria en Windows](https://learn.microsoft.com/en-us/windows/win32/api/psapi/ns-psapi-process_memory_counters) · [Contadores de procesos en Linux](https://man7.org/linux/man-pages/man2/getrusage.2.html).

## Primera medición con la base 6c49a27

Windows 10 Pro x64, compilación 19045, Ryzen 5 3600 con 12 procesadores lógicos y LLVM-MinGW.
Se enlazó el mismo banco con las bibliotecas de la base de VIMP y se ejecutó una
medición por fila con `--hold-ms 3000 --disconnect paced`.

| Clientes | Cierres confirmados | RTT p95 (ms) | RTT p99 (ms) | `Server::poll` p99 (ms) | CPU del proceso (ms) | Pico residente (MiB) |
|---:|---:|---:|---:|---:|---:|---:|
| 16 | 16 | 10,02 | 10,02 | 0,03 | 0,00 | 9,92 |
| 500 | 500 | 10,44 | 11,09 | 0,17 | 250,00 | 23,58 |
| 1.000 | 1.000 | 13,85 | 14,00 | 0,70 | 1.296,88 | 36,77 |

Una ejecución de la misma base con 1.000 clientes, tres segundos de medición y
cierre simultáneo terminó con `Disconnect acknowledgement timeout` después de
la medición. El banco devolvió error. Los resultados de la tabla usan cierres
escalonados. La medición registra una muestra por condición y sirve como punto
de partida para repetir y comparar escenarios.

## Referencia para la recepción por lotes

Para medir la recepción anterior se recompiló el servidor de la base
`6c49a27` con dos contadores añadidos al bucle que recibía un mensaje por
llamada. El banco y el resto de las bibliotecas se conservaron. Ambas filas
usaron tres segundos de medición y cierre escalonado en el mismo equipo.

| Clientes | Mensajes | Llamadas de recepción | `Server::poll` p99 (ms) | Cierres confirmados |
|---:|---:|---:|---:|---:|
| 500 | 2.992 | 3.575 | 0,202 | 500 |
| 1.000 | 5.944 | 6.452 | 0,383 | 1.000 |

## Recepción de hasta 32 mensajes por llamada

Se ejecutó el mismo banco con el dedicado actualizado y los mismos parámetros.
Las llamadas por mensaje incluyen las consultas de la cola vacía. Una fila
corresponde a una única ejecución y los tiempos dependen de la planificación del
sistema operativo.

| Clientes | Mensajes | Llamadas de recepción | Llamadas por mensaje | `Server::poll` p99 (ms) | RTT p99 (ms) | CPU del proceso (ms) | Pico residente (MiB) | Cierres confirmados |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 500 | 2.992 | 833 | 0,278 | 0,136 | 11,899 | 406,25 | 23,59 | 500 |
| 1.000 | 5.984 | 759 | 0,127 | 0,320 | 13,560 | 1.015,63 | 36,97 | 1.000 |

Las llamadas de recepción por mensaje pasaron de 1,195 a 0,278 con 500 sesiones
y de 1,085 a 0,127 con 1.000. La prueba de movimiento sigue siendo independiente.

En una ejecución adicional, 1.000 clientes permanecieron conectados durante 30
segundos y confirmaron todos sus cierres escalonados. El RTT p99 fue de 13,327 ms,
`Server::poll` p99 de 0,383 ms y el pico residente de 37,31 MiB. Una ejecución
de tres segundos con 1.000 cierres solicitados a la vez también confirmó los 1.000.

## Tráfico de sincronización por observador

`NetworkTest.InterestMeasuresFirstFramePayloadWithTheSameWorld` comprueba el primer
estado del mismo mundo de 64 entidades y un observador en el origen. El filtro de seis
unidades deja ocho entidades visibles. Se cuentan los bytes de fragmentos del
protocolo de VIMP, incluidos sus encabezados. El transporte UDP y los demás mensajes
quedan fuera del contador.

| Radio | Entidades de la vista | Fragmentos | Bytes de fragmentos |
|---|---:|---:|---:|
| Deshabilitado | 64 | 7 | 1.561 |
| 6 unidades | 8 | 1 | 199 |
