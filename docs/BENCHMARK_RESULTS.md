# Banco local de sesiones de VIMP

## Core 01. Seis horas de Harbor

[Informe de 288a5af](validation/harbor-core-six-288a5af.json). Windows LLVM-MinGW Release, del 31-12-2026 al 01-01-2027. Se mantuvo el mismo dedicado durante 48 rondas de 450 segundos, 128 bots locales por ronda. El registro incremental coincide con las 48 filas. Se usaron `--bots 128 --waves 48 --seconds 450 --profile-resources` y se aplicó después el control de seis horas de 94018da. Reproducción actual con `--core-six-hours`. Parte de la primera ronda coincidió con compilación y pruebas de Core en el equipo. El ejecutable medido no fue sustituido durante la sesión.

| Control | Resultado |
|---|---:|
| Segundos con transiciones | 21.812,603 |
| Cierres limpios y respuestas | 6.144 y 2.758.314 |
| Ticks de servidor y por recurso | 654.345 y 654.337 |
| Trabajo máximo / excesos | 21,5117 ms / 0 |
| Finales fuera de plazo / retraso máximo | 21 / 193,679934 ms |
| CPU acumulada / máxima media por ronda de un núcleo | 45,188 s / 0,4232 % redondeado al alza |
| RSS máximo muestreado / cambio tras vaciado | 15.691.776 / +585.728 bytes |
| Mayor RTT p95 de una ronda | 35,583 ms |

El tick 14 concentró 21,4875 ms en recepción. No se puede asociar el retraso máximo a ese tick. El presupuesto de seis horas se cumplió. No se acredita actividad de comunidad, rendimiento WAN ni ausencia de fugas.

## Core 01 y supervisor

Windows x64 LLVM-MinGW Release, 31-12-2026. Misma carga local y presupuesto de Harbor en dos sesiones. Ejecutar `python -B tests/dedicated_soak.py --bin build/windows-mingw/bin --endurance --out informe.json` con un archivo nuevo. Se cotejaron las 96 filas originales y se aplicó `check_endurance_stalls` a ambos informes. Cada sesión completó 48 rondas de 150 segundos, 128 clientes simultáneos por ronda y 6.144 cierres limpios.

| Medida | [Antes](validation/harbor-endurance-f29ceb1.json) | [Después](validation/harbor-endurance-c8bf1cf.json) |
|---|---:|---:|
| Ticks a 30 Hz | 222.151 | 222.174 |
| Trabajo máximo en ms | 112,4801 | 10,9355 |
| Control de parada en el peor tick de trabajo en ms | 112,2925 | 0,0019 |
| Excesos de trabajo | 1 | 0 |
| Finales tardíos | 7 | 2 |
| Retraso máximo al terminar en ms | 80,315705 | 3,583621 |
| CPU acumulada muestreada en segundos | 13,703 | 18,312 |
| Diferencia RSS entre vaciados en bytes | +1.503.232 | -847.872 |
| Mayor RTT p95 por ronda en ms | 38,230 | 38,986 |

La duración con transiciones fue de 7.404,969 y 7.405,767 s. En el segundo ensayo el tick 129.971 dedicó 10,6067 ms al tramo Lua, que incluye la preparación de jugadores. El coste de parada corresponde al mismo tick del máximo global, no al máximo independiente de esa fase. La CPU muestreada aumentó 4,609 s. Son dos sesiones en un equipo compartido, con cambios de medición de CPU entre ambas. No se puede atribuir el incremento a un componente concreto. Un descenso del RSS no demuestra ausencia de fugas. No se acreditan carga de comunidad ni disponibilidad de producción.

## Repetición de dos horas con perfilado

[Informe completo de d69940e](validation/harbor-endurance-d69940e.json). Windows x64 LLVM-MinGW Release, un servidor a 30 Hz con snapshots a 10 Hz, 48 rondas de 150 s con 128 clientes en loopback entre el 30 y el 31 de diciembre de 2026. Las 48 filas coinciden con el registro incremental. Hubo otras pruebas locales en paralelo durante parte del ensayo. Los 7.404,633 segundos incluyen transiciones. Se verificaron 916.420 respuestas y 6.144 desconexiones limpias.

| Medida | 14f9445 | d69940e |
|---|---:|---:|
| Ticks | 222.093 | 222.138 |
| Ticks fuera de plazo | 12 | 4 |
| Trabajo superior al periodo | 6 | 1 |
| Trabajo máximo en ms | 1.273,985 | 154,3539 |
| Retraso máximo al terminar en ms | 1.242,273 | 122,771565 |
| Mayor RTT p95 por ronda en ms | 39,027 | 39,038 |

El RSS tras vaciado creció 1.957.888 bytes entre extremos. Ambos recursos completaron 222.126 ticks. El verificador de 56fbfcf aceptó el informe, incluidos ambos topes de 500 ms. En el tick 2.241 las cinco fases acumulaban 0,3974 ms y quedaron 153,9565 ms sin atribuir. La ausencia de otro pico de un segundo en esta sesión no demuestra la causa del anterior ni garantiza su eliminación. No se infiere capacidad WAN.

## Harbor con registros en segundo plano

[Mediciones de e140f2e](validation/harbor-logging-e140f2e.json). Windows x64 Release LLVM-MinGW con otras pruebas locales en paralelo. Ejecutar `python -B tests/dedicated_soak.py --bin build/windows-mingw/bin --bots 128 --waves 2 --seconds 150 --profile-resources --out nuevo-informe.json`. Dos rondas en loopback, 256 cierres limpios, RTT p95 de 35,025 y 34,006 ms. De 9.264 ticks ninguno excedió el plazo. El máximo fue de 3,7929 ms, con 3,6955 ms en recepción. El registro iba a archivo. La [prueba independiente de consola lenta](DEVELOPMENT_PROGRESS.md#consola-lenta-y-continuidad-de-la-flota) usa una tubería. Dos rondas no sustituyen las 48 del ensayo prolongado.

## Dos horas de Harbor

[48 rondas originales y perfil](validation/harbor-endurance-14f9445.json). Windows x64 LLVM-MinGW Release, 14f9445, dedicado local a 30 Hz y snapshots a 10 Hz. Se cotejaron las 48 filas con el registro incremental. Un mismo proceso completó 48 rondas de 150 segundos con 128 sesiones simultáneas por ronda, 6.144 cierres limpios y 916.488 pongs. Hasta el cierre de la ronda final transcurrieron 7.405,042 segundos contando transiciones. Parte del tiempo coincidió con el ensayo UDP y otras comprobaciones locales.

| Control | Umbral | Observado |
|---|---:|---:|
| RTT p95 de cada ronda (128 muestras finales) | < 100 ms | máximo 39,027 ms |
| Diferencia RSS entre primer y último vaciado | < 32 MiB | +1,902 MiB |
| Ticks observados | al menos 216.000 | 222.093 |
| Fuera de plazo | < 0,1 % | 12 (0,0054 %) |
| Ticks por recurso | al menos 216.000 | harbor-layout 222.083, harbor-beacon 222.082 |

El trabajo excedió el periodo en seis ticks. El peor duró 1.273,985 ms y terminó 1.242,273 ms tarde. Los primeros 8.192 solo alcanzaron 79,588 ms de trabajo. El informe original no permite atribuir la pausa posterior a una fase. Superar el presupuesto de frecuencia no descarta pausas visibles ni fugas a largo plazo.

Para verificar ambos informes sin abrir conexiones usa `python tests/network_evidence.py`. En compilaciones posteriores, `--tick-profile 1` conserva una muestra adicional fija, `lifetime.peak`, con el primer tick de trabajo máximo (numerado desde 1) y sus costes simultáneos de simulación, Lua, recepción, sesiones y replicación. El resto puede incluir otras tareas y esperas del sistema. Los percentiles siguen limitados a 8.192 ticks. `tests/load_dedicated.py --require-peak` exige el desglose. `--require-lifetime` sigue admitiendo el formato anterior. El ensayo de dos horas es anterior a este cambio.

## Una hora de UDP local

Windows x64 LLVM-MinGW Release, 14f9445. Cuatro clientes en movimiento con 35 ms adicionales por sentido y 60 cortes de 150 ms. Los cuatro completaron la hora con 3.590 muestras cada uno. RTT p95 por cliente en ms: 120,1 / 119,2 / 120,0 / 120,0. El relé descartó 759 de 307.417 datagramas ascendentes y 924 de 417.048 descendentes. El mayor tiempo desde el fin de un corte hasta observar tráfico fue 53,763 ms de subida y 67,032 ms de bajada. Este intervalo mide actividad en el relé, no reconexión ni convergencia del mundo.

Se decodificaron 215.017 fragmentos comprimidos con 9.247.655 bytes ahorrados según los contadores del cliente. El RSS del dedicado pasó de 9.826.304 a 10.358.784 bytes. El contador de CPU de Windows solo avanzó 62,5 ms pese a registrar 74.703.409.632 ciclos, por lo que no estimamos utilización a partir de ese dato. Se compartió equipo con Harbor. No mide WAN.

[Informe original normalizado](validation/udp-hour-14f9445.json). Para comprobarlo sin repetir la carga ejecuta `python tests/network_evidence.py`. Para una medición nueva el comando es `python tests/profile_udp.py --bin-dir build/windows-mingw/bin --sustained-seconds 3600 --require-compression`.

## Evolución 2 · seis rondas en el puerto

En Windows x64 LLVM-MinGW Release, revisión `8d5b63e`, se mantuvo el mismo dedicado local con 128 sesiones por ronda durante seis rondas de 150 s. Se usaron 30 Hz de simulación y 10 Hz de snapshots. [Datos y presupuestos](validation/evolution-02.json) · [Procedimiento](PRODUCTION_OPERATIONS.md#detectar-crecimiento-de-memoria).

| Medida | Criterio local previo | Resultado |
|---|---|---|
| Cierres solicitados y completados | 768 | 768 |
| Incremento de memoria residente tras vaciar, última menos primera ronda | Menos de 16 MiB | 1,71 MiB |
| Trabajo p95 de la ventana inicial | Menos de 33,33 ms | 0,1103 ms |

El ensayo duró 925,507 s. El mayor RTT p95 de una ronda fue 35,675 ms. La CPU acumulada del servidor fue 1,047 s según el contador de Windows. Se ejecutó también el cruce con 0.1.9 en el mismo equipo durante el ensayo. Las sesiones conectadas por bucle local no representan tráfico por Internet ni garantizan capacidad para una comunidad.

El perfil inicial cubrió 8.192 de 27.768 ticks y registró cero incumplimientos en esa ventana. El cambio posterior añade contadores y máximos para todo el proceso. Se comprobó el desbordamiento de la ventana con un dedicado vacío en bucle local a 240 Hz durante 40 s. Se contaron 9.600 de 9.600 ticks, con 8.192 muestras detalladas. La frecuencia alta solo acelera este control. Se conservan los valores de producción configurados por el operador.

## Evolución 1 · carga local de 56b8372

[Resultados estructurados](validation/evolution-01.json) · [condiciones de red y compatibilidad](VALIDATION.md#resultados-locales-de-56b8372).

Windows x64 Release LLVM-MinGW, un mundo en movimiento por proceso, Lua activo y cinco snapshots por segundo. Tres rondas de ocho segundos por combinación, alternando el orden de las frecuencias. Las columnas de tiempo son medianas de los percentiles 95 de cada ronda. La memoria corresponde a la mediana del pico residente del proceso conjunto. La métrica de CPU usa tiempo de proceso dividido por tiempo transcurrido y está limitada por la resolución del contador. El JSON incluye las tasas de datagramas y bytes.

| Clientes locales | Hz solicitados | Hz medidos | Trabajo por tick p95 (ms) | RTT p95 (ms) | Pico RSS (MiB) | Bajada agregada (B/s) |
|---:|---:|---:|---:|---:|---:|---:|
| 64 | 30 | 29,991 | 0,729 | 30,415 | 16,07 | 244098 |
| 64 | 60 | 59,983 | 0,644 | 17,388 | 16,03 | 255786 |
| 128 | 30 | 29,992 | 1,567 | 32,602 | 22,60 | 506544 |
| 128 | 60 | 59,988 | 1,341 | 18,068 | 22,75 | 521990 |
| 256 | 30 | 29,995 | 2,614 | 33,281 | 35,02 | 738868 |
| 256 | 60 | 59,985 | 2,177 | 20,278 | 35,11 | 746891 |

En las 18 ejecuciones se cerraron 2688 sesiones, con 70 672 movimientos y 547 736 fragmentos de aplicación recibidos de otros tantos enviados. Se registraron 6480 ticks sin retrasos según el banco. El error final fue cero tras estabilizar el estado. Durante el movimiento alcanzó 250 mm. El RTT fue menor con 60 Hz y aumentó el tráfico de bajada. Se mantiene la frecuencia de configuración. El ensayo no cubre equipos distintos por Internet.

### Ciclos de conexión del dedicado

El proceso del servidor se midió por separado con recursos Harbor, mundo vacío, 30 Hz, snapshots a 10 Hz y cierre escalonado. Con dos tandas de 500 bots de 12 s se completaron 1000 cierres, con RTT p95 de 33,202 y 32,759 ms. El trabajo p95 fue 1,701 ms en 1120 ticks. El RSS tras vaciar la segunda tanda superó al de la primera en 552 960 bytes. Con cuatro tandas de 128 bots de 30 s se completaron 512 cierres. El trabajo p95 fue 0,120 ms en 4096 ticks y la diferencia de RSS fue 909 312 bytes. No hubo incumplimientos de plazo en estas ventanas. Dos muestras de memoria no permiten diagnosticar una fuga. Falta repetir con más oleadas y recursos representativos.

### Sesiones con cortes repetidos

Con [el perfil de diez minutos](PRODUCTION_OPERATIONS.md) hubo cuatro clientes en movimiento, retardo de 35 ms por dirección y diez cortes de 150 ms. Cada cliente completó una única sesión y recibió 596 Pong. El RTT p95 de las muestras periódicas de aplicación osciló entre 119,0 y 119,9 ms según cliente. El intermediario registró 51 251 datagramas de subida y 68 340 de bajada en su ventana de 597,75 s. Descartó 125 y 112 respectivamente. En todos los cortes volvió a observar tráfico en ambos sentidos para los cuatro clientes. El máximo hasta el primer datagrama observado después de un corte fue 48,512 ms. La sesión permaneció activa, por lo que este intervalo no mide el tiempo de reconexión.

El dedicado pasó de 8 265 728 a 9 691 136 bytes residentes. El contador de tiempo de CPU no avanzó pese a contabilizar 8 901 364 896 ciclos. El tiempo de CPU y la utilización en porcentaje quedan sin determinar. Mantener este dato separado del consumo de los procesos conjuntos y repetir en un equipo de pruebas con contadores de mayor resolución.

### Coste de protocolo

Ocho pares alternos del ejecutable de entrada y el nuevo en el mismo equipo. Cada medición procesa 200 000 repeticiones por mensaje y dirección. Las medianas de codificación y decodificación de Ping fueron 137,71 y 29,34 ns en la entrada y 137,37 y 27,16 ns tras el cambio. El paquete permaneció en 28 bytes. El control de correspondencia de tipos se evalúa en compilación. Las diferencias pequeñas no acreditan una mejora sostenida.

### Reproducción

Usar directorios de salida nuevos. Ejecutar cada ensayo por separado y conservar el commit de los binarios.

```powershell
$bin = "build/windows-mingw/bin"
python tests/capacity.py --tool "$bin/vimp-load-bots.exe" --rounds 3 --duration 8 --out build/capacity-01.json
python tests/dedicated_soak.py --bin $bin --bots 500 --waves 2 --seconds 12 --out build/waves-500.json
python tests/dedicated_soak.py --bin $bin --bots 128 --waves 4 --seconds 30 --out build/waves-128.json
& "$bin/vimp-protocol-bench.exe"
```

## Método del banco local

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
compilar el objetivo con el preset `linux`. Se admiten de 1 a 1.024 bots y de
2.000 a 600.000 ms de medición. Para escalones coordinados consulta el
[laboratorio de escalabilidad](SCALABILITY.md). CTest conserva 500 bots, tres segundos y cierre
simultáneo. Por encima de 500, el modo predeterminado `paced` usa lotes de ocho
solicitudes de cierre, separados por al menos 20 ms. `--disconnect burst`
solicita todos los cierres a la vez para medir ese escenario por separado.

## Cómo leer la salida JSON

| Campo | Medición |
|---|---|
| `connect_elapsed_ms`, `hold_elapsed_ms`, `disconnect_elapsed_ms` | Duraciones reales de conexión, medición y cierre, con el reloj monotónico |
| `disconnect_submit_ms`, `disconnect_server_poll_max_ms` | Tiempo que tardan los clientes en poner en cola sus solicitudes y mayor duración de un `Server::poll` durante el cierre |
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

Al repetir el cierre simultáneo, tres pasadas instrumentadas agotaron el plazo de
confirmación de un cliente. Al primer error de cada pasada, el servidor había
aceptado 768 solicitudes y conservaba 232 sesiones. En una pasada adicional con
medición de tiempos, enviar las solicitudes tomó 3,37 ms y el ciclo de servidor
más largo durante el cierre duró 397,39 ms. El banco registra esos datos y devuelve
error si falla un cierre. La prueba confirmada de 1.000 sesiones durante 30 segundos
usa cierres escalonados.

El ensayo de diagnóstico se repitió en el mismo equipo Windows con el ejecutable
`vimp-server` en un proceso y los 1.000 clientes en otro. Con el mundo vacío, la
frecuencia predeterminada del dedicado y tres segundos de espera, se solicitaron los
1.000 cierres en ráfaga. En cada una de tres pasadas el dedicado registró 1.000
solicitudes y los clientes confirmaron los 1.000 cierres. El banco con servidor y
clientes en un solo proceso sigue siendo útil para reproducir su propio fallo de cierre.

### Repetir la prueba con el dedicado separado

`tests/load_dedicated.py` inicia el dedicado en una dirección de loopback y un puerto
temporal. Una vez confirmada la escucha, inicia los clientes como otro proceso. El
resultado exige una respuesta de heartbeat reciente por cliente, cuenta los cierres
confirmados por los clientes y verifica ese total en el registro del dedicado.

```powershell
python tests/load_dedicated.py --server build/windows-mingw/bin/vimp-server.exe `
  --bots-tool build/windows-mingw/bin/vimp-load-bots.exe --config configs/server.json `
  --bots 1000 --hold-ms 3000 --disconnect burst
```

En Linux, usa los ejecutables de `build/linux/bin/` y elimina la extensión `.exe`.
CTest ejecuta el escenario con 16 sesiones. En el JSON de este modo, el campo
`server_accepted_disconnects` procede del registro del dedicado. Los contadores de
CPU y memoria corresponden al proceso de los clientes y los campos de sondeo y
recepción del servidor quedan fuera de ese resultado.

Con este comando, 1.000 sesiones confirmaron todos los cierres simultáneos tras
3 y 30 segundos de actividad. En la pasada de 30 segundos, los 1.000 cierres se
confirmaron en 239,52 ms y el RTT p99 fue de 39,055 ms. La frecuencia del dedicado
era de 30 Hz y ambos procesos corrían en un único equipo Windows.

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

## Cuatro zonas con jugadores en movimiento

`--zones-radius` activa un mundo local donde todos los bots controlan un personaje.
Tras el saludo, los bots se separan en cuatro grupos de igual tamaño, cada uno en una
dirección cardinal. Los grupos siguen avanzando durante la medición. El ensayo
verifica los ID recibidos por cada cliente al comienzo y al final, además de confirmar
que cada cliente recibió un acuse autoritativo de movimiento durante la medición.
`world_fragments_encoded` cuenta el trabajo de serialización y `world_fragments_sent`
cuenta cada envío aceptado por el transporte. `world_fragment_bytes` excluye las
cabeceras de UDP y el resto de mensajes. La duración de conexión reportada excluye la
formación inicial de los grupos.

```powershell
.\build\windows-mingw\bin\vimp-load-bots.exe --bots 64 --zones-radius 0 --hold-ms 3000 --disconnect paced --format json
.\build\windows-mingw\bin\vimp-load-bots.exe --bots 64 --zones-radius 6 --hold-ms 3000 --disconnect paced --format json
.\build\windows-mingw\bin\vimp-load-bots.exe --bots 256 --zones-radius 6 --hold-ms 3000 --disconnect paced --format json
```

El escenario admite múltiplos de cuatro. El tope del escenario es de 64 con vista
común y de 256 con radio 6, para que cada grupo quepa en su vista. CTest ejecuta
una versión con 16 personajes y cierre simultáneo.

Mediciones de tres segundos con cierre escalonado en el mismo equipo Windows.
Las filas de 256 muestran la mediana de tres ejecuciones por condición. Las demás
filas registran una ejecución por condición. En todas se confirmaron todos los
cierres y la recepción de los estados de movimiento.

| Bots en movimiento | Radio | Entidades visibles por bot | Fragmentos codificados | Fragmentos enviados | Bytes de fragmentos | `Server::poll` p99 (ms) | RTT p99 (ms) |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 64 | 0 | 64 | 203 | 12.992 | 2.897.216 | 0,625 | 10,583 |
| 64 | 6 | 16 | 232 | 3.712 | 738.688 | 0,509 | 9,963 |
| 128 | 6 | 32 | 464 | 14.848 | 2.954.752 | 1,342 | 10,995 |
| 256, antes de compartir la codificación | 6 | 64 | 51.968 | 51.968 | 11.588.864 | 8,076 | 19,610 |
| 256, con codificación compartida | 6 | 64 | 812 | 51.968 | 11.588.864 | 3,883 | 16,035 |

En la prueba de 64 personajes, el filtro redujo un 74,5 % los bytes de fragmentos.
En la de 256, compartir la codificación redujo un 98,4 % los fragmentos codificados
y conservó el volumen de envío mediano. La mediana del p99 del ciclo pasó de 8,076
a 3,883 ms. La mejora en codificación depende de cuántos observadores comparten
el mismo conjunto de entidades visibles.

Una ejecución adicional de 30 segundos con 256 personajes confirmó los 256
cierres y recibió los acuses de al menos 290 movimientos por personaje durante la
medición. El servidor codificó 8.120 fragmentos y encoló 519.680 envíos. El RTT
p99 fue de 16,698 ms y `Server::poll` p99 de 3,910 ms. Esta prueba usa un único
equipo Windows con servidor y clientes en el mismo proceso.

## Memoria del dedicado en proceso separado

Línea base de [arquitectura en `ea32267`](https://github.com/ROCLIC/VIMP/commit/ea3226749e37154777aaf054c9a952166d570914)
en Windows MinGW. Un dedicado con el mundo vacío y configuración de 30 ticks/s
recibió 16 clientes de observación en loopback. El proceso de bots se ejecutó por separado.
Después de que el dedicado registrara las 16 conexiones, se tomaron 30 muestras de su
conjunto residente (`WorkingSet64`) a intervalos de 100 ms. Cada ventana duró entre
3,34 y 3,45 segundos. Se alternaron tres ejecuciones con publicación de estado y tres
sin ella. Las seis confirmaron el cierre ordenado de las 16 conexiones.

| Publicación de estado | Promedio residente observado por ejecución, bytes | Pico residente observado, bytes |
|---|---:|---:|
| Desactivada | 10.285.193–10.312.909 | 10.313.728 |
| Activada | 10.353.732–10.362.880 | 10.366.976 |

Para repetir la carga, inicia el dedicado con `--world empty --run-for-ms 8000` y el
perfil de 30 ticks/s con `maxPlayers` fijado en 16. Ejecuta `vimp-load-bots` con
`--dedicated-port <puerto> --bots 16 --hold-ms 5500 --disconnect paced --format json`.
Alterna la presencia de `--status-file` y toma las muestras del PID del dedicado.
El contador de CPU de esa medición no registró diferencia en las ventanas observadas.
El perfil siguiente mide la duración del tick y el tramo de escritura por separado.

## Tick completo del dedicado

El [perfil del dedicado](DEVELOPMENT.md#perfil-del-tick-del-dedicado) mide la iteración
completa con un reloj monotónico. A 30 Hz se compara cada final de trabajo con un
plazo de 33,333 ms. El retraso de arranque distingue los ticks que perdieron su plazo
por empezar tarde de aquellos cuyo trabajo por sí mismo superó el periodo.

Para repetir el escenario de Windows desde la raíz del repositorio, ejecuta el banco
con el dedicado y los bots en procesos distintos. El ejemplo carga Lua del puerto en
un mundo simulado. Alterna `--publish-status` y conserva los mismos parámetros de carga.

```powershell
python tests/load_dedicated.py --server build/windows-mingw/bin/vimp-server.exe --bots-tool build/windows-mingw/bin/vimp-load-bots.exe --config examples/scenarios/harbor/server.json --resources examples/scenarios/harbor/resources --bots 16 --hold-ms 4000 --disconnect paced --tick-profile --publish-status
```

El JSON del banco incluye `server_tick_profile` con los datos del dedicado, junto con
los cierres confirmados por clientes y servidor. Las ventanas incluyen conexión y
cierre de participantes, y las escrituras de arranque y apagado del archivo quedan
fuera del perfil. El tramo periódico recoge intentos de escritura dentro de la muestra.

### Resultados de 12 ejecuciones en Windows

Revisión [`a81d81d`](https://github.com/ROCLIC/VIMP/commit/a81d81dfa120d6baefad786d531b011d23366714),
compilada con MinGW y ejecutada en un AMD Ryzen 5 3600. Se usaron el escenario Lua
del puerto, loopback y procesos separados para el dedicado y los clientes. Se
alternó la publicación de estado en tres ejecuciones por combinación. En cada una
se mantuvieron 16 o 500 clientes de observación conectados durante 4 segundos y se
confirmaron todos los cierres ordenados. El perfil incluyó todos los ticks del
dedicado en cada ejecución.

Los percentiles de cada fila son la mediana de los tres percentiles por ejecución.
Los máximos son el mayor valor individual de las tres ejecuciones. Las duraciones
están en milisegundos.

| Clientes | Estado | Ticks | Trabajo p50 | Trabajo p95 | Trabajo p99 | Trabajo máx. | Retraso de inicio p99 | Retraso de inicio máx. | Plazos incumplidos |
|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 16 | Desactivado | 384 | 0,020 | 0,149 | 1,658 | 1,943 | 1,967 | 2,005 | 0 |
| 16 | Activado | 384 | 0,021 | 0,530 | 1,638 | 1,818 | 1,927 | 1,971 | 0 |
| 500 | Desactivado | 680 | 0,249 | 2,097 | 2,753 | 4,119 | 1,883 | 2,347 | 0 |
| 500 | Activado | 672 | 0,261 | 1,928 | 2,869 | 3,462 | 1,875 | 1,949 | 0 |

En los 2.120 ticks, el máximo de retraso del final fue 0 ms y el trabajo nunca
superó los 33,333 ms del periodo. El tramo de publicación periódica registró
12 intentos con 16 clientes (p99 de 1,235 ms y máximo de 1,243 ms) y 21 con 500
(p99 de 1,330 ms y máximo de 2,464 ms). Esta medición comprueba el presupuesto
del tick con clientes de observación en loopback. Queda por medir el efecto de
contención sostenida de disco y de tráfico de juego entre máquinas.

## Memoria del dedicado con Lua y hasta 500 observadores

Revisión [`1ad901e`](https://github.com/ROCLIC/VIMP/commit/1ad901ebc449f66cc452d79e78618a111be5d174)
en Windows MinGW. Se repitió el escenario del puerto en loopback con el mismo
banco, 4 segundos de permanencia y desconexión escalonada. Se omitieron
`--tick-profile` y `--publish-status`. Un proceso de PowerShell localizó el PID del
dedicado entre los hijos del banco y consultó `WorkingSet64` y `PrivateMemorySize64`
con `Get-Process` a intervalos de aproximadamente 100 ms desde el arranque hasta
el cierre. Las seis ejecuciones confirmaron todas las desconexiones.

| Clientes | Ejecuciones | Muestras por ejecución | Duración de muestreo | Pico residente por ejecución, bytes | Pico de memoria privada por ejecución, bytes |
|---:|---:|---:|---:|---:|---:|
| 16 | 3 | 38 | 4,14–4,20 s | 10.985.472–11.014.144 | 3.084.288–3.108.864 |
| 500 | 3 | 69–70 | 7,63–7,66 s | 17.612.800–17.633.280 | 9.871.360–9.912.320 |

Tres ejecuciones adicionales con 500 observadores omitieron `--resources` y
mantuvieron el resto de los parámetros. Con 66–67 muestras en 7,26–7,36 segundos,
el pico residente fue de 16.941.056–16.990.208 bytes y el pico privado de
9.662.464–9.748.480 bytes. La mediana del pico privado con el puerto Lua fue
188 KiB mayor. En esta carga, la mayor parte del consumo observado también
aparece con el mundo vacío.

Las cifras corresponden al proceso del dedicado. Para atribuir el consumo a
asignaciones concretas y comprobar la retención tras desconexiones repetidas
hace falta un perfil por asignador y ciclos sucesivos en el mismo proceso.

### S06-19 · Asignaciones de 500 conexiones y comparación antes y después

El perfil de atribución usó un enlace MinGW de diagnóstico que registra
`operator new`, `operator new[]` y sus liberaciones. Se agruparon las
asignaciones vivas por tamaño y punto de llamada, resuelto con los símbolos
del binario. El perfil cubre el asignador C++ enlazado por el dedicado. La
memoria privada del proceso se midió aparte para incluir también las reservas
del sistema y otros asignadores.

El mayor bloque trazado fue el objeto de conexión UDP del transporte
GameNetworkingSockets, con 6.544 bytes por conexión y 3.272.000 bytes entre
las 500. El siguiente fue el nodo de la tabla de sesiones de VIMP, con
1.408 bytes por nodo y 704.000 bytes en total. Parte de ese nodo era el
historial fijo de 64 pings. La versión optimizada reserva las marcas de
tiempo al emitir el primer ping y dimensiona el historial del dedicado con
`min(64, 1 + timeout / intervalo)`. Con un intervalo de 1.000 ms y un
plazo de 10.000 ms, conserva 11 marcas. Un mapa de bits distingue las
respuestas pendientes de las ya consumidas.

| Asignaciones C++ trazadas | Antes | Después |
|---|---:|---:|
| Objeto UDP del transporte por conexión | 6.544 bytes | 6.544 bytes |
| Nodo de sesión VIMP por conexión | 1.408 bytes | 416 bytes |
| Marcas de ping asignadas aparte, por sesión activa | 0 bytes | 88 bytes |
| Nodos de sesión y marcas de ping para 500 conexiones | 704.000 bytes | 252.000 bytes |

El ahorro identificado en las estructuras de VIMP es de **452.000 bytes**
para las 500 conexiones. El perfil registra la liberación de los objetos
UDP, los nodos y las marcas de ping al terminar el proceso después de los
cierres ordenados.

#### Repetición de la comparación

Se usaron binarios Release sin el contador de asignaciones. La línea base
corresponde a [`21e71bb`](https://github.com/ROCLIC/VIMP/commit/21e71bb959bc183c2459b325fba0d1742824d8ce)
y la variante optimizada a [`da4cfa5`](https://github.com/ROCLIC/VIMP/commit/da4cfa5f4a89a112efaa5afa031d1de2da17826a).
Conservar ambos ejecutables y usar el mismo binario de bots, la misma
configuración del puerto y el mismo equipo. Alternar el ejecutable en
`--server`, sin cambiar los demás parámetros.

```powershell
$dedicated = "build/windows-mingw/bin/vimp-server.exe"
python tests/load_dedicated.py --server $dedicated --bots-tool build/windows-mingw/bin/vimp-load-bots.exe --config examples/scenarios/harbor/server.json --resources examples/scenarios/harbor/resources --bots 500 --hold-ms 4000 --disconnect paced --tick-profile
```

Muestrear `PrivateMemorySize64` y `WorkingSet64` con `Get-Process -Id <PID>`
cada 100 ms durante la vida del proceso dedicado. Confirmar los 500 cierres
en cada ejecución y conservar el pico de memoria y el perfil de ticks.

#### Resultados en Windows MinGW

Cinco ejecuciones por variante, intercaladas en el mismo equipo AMD Ryzen 5
3600. Cada ejecución mantuvo 500 observadores durante cuatro segundos e
incluyó conexión y desconexión escalonada. Se tomaron 67–68 muestras de
memoria por ejecución. La tabla usa la mediana de los cinco picos de
memoria y la mediana de los cinco p99 del trabajo del tick.

| Métrica | Antes | Después | Cambio |
|---|---:|---:|---:|
| Pico de memoria privada | 10.113.024 bytes | 9.670.656 bytes | −442.368 bytes (−4,37 %) |
| Pico de memoria residente | 17.629.184 bytes | 17.227.776 bytes | −401.408 bytes (−2,28 %) |
| p99 del trabajo del tick | 2,666 ms | 2,745 ms | +0,079 ms |
| Plazos de 33,333 ms incumplidos | 0 de 1.120 | 0 de 1.120 | 0 |

El tick máximo fue de 2,990 ms antes y 3,030 ms después. Se confirmaron
los 500 cierres en cada una de las diez ejecuciones. Las
mediciones corresponden a observadores locales con recursos de Lua del
puerto. [Datos por ejecución](validation/s06-19-memory-ab.csv).

### Publicación de estado con un lector concurrente

En tres ejecuciones del dedicado optimizado en Windows MinGW, otro proceso
mantuvo abierto `status.json` unos 2.400 ms desde la publicación de arranque.
El lector impidió el reemplazo temporal del archivo. Al soltarlo, el
dedicado registró la recuperación y volvió a publicar el estado. Cada
ejecución usó 500 observadores, Lua del puerto, 4 segundos de permanencia,
desconexión escalonada y `--tick-profile --publish-status`.

En total se confirmaron los 500 cierres por ejecución y se midieron **672
ticks sin plazos incumplidos**. El tramo de publicación tuvo máximos de
12,697 ms, 0,958 ms y 0,973 ms en las tres ejecuciones. El tick más largo
fue de 12,820 ms frente al periodo de 33,333 ms. La prueba de directorio
abre el archivo en Windows, comprueba que otro cliente pueda conectarse
mientras el reemplazo está bloqueado y verifica la recuperación al liberar
la lectura. [Prueba de integración](../tests/directory_smoke.py).

Una ejecución posterior de Windows MSVC registró 2.772 ms dentro del
tramo síncrono de publicación y perdió un plazo. El banco falló al
esperar respuestas de los bots. La revisión siguiente aprobó la prueba,
pero el perfil de ese fallo puso de manifiesto que el avance de la red
dependía de cuánto tardara la publicación. El dedicado ahora encola el
estado periódico para un trabajador con una única actualización
pendiente y conserva el reemplazo atómico del archivo. Al cerrar, el
dedicado espera al trabajador antes de publicar el estado fuera de línea.
[Ejecución con el retraso](https://github.com/ROCLIC/VIMP/actions/runs/49388090385) ·
[Verificación posterior](https://github.com/ROCLIC/VIMP/actions/runs/49388431815).

Con el trabajador, tres nuevas ejecuciones con 500 observadores y
un lector de 2.400 ms volvieron a confirmar todos los cierres y
registraron cero plazos incumplidos en 672 ticks. El máximo del tick
fue de 3,180 ms y el máximo registrado en el trabajador fue de 1,185 ms.
Las ejecuciones verificaron el fallo de reemplazo, la recuperación cuando
se libera el lector y el estado final fuera de línea.

### Ciclos de conexión y limpieza en el mismo dedicado

En Windows MinGW se mantuvo un único dedicado con los recursos Lua del
puerto y capacidad para 500 observadores. Se ejecutaron seis lotes
sucesivos de 500 clientes en loopback, dos segundos de permanencia y
desconexión escalonada. El dedicado confirmó los 3.000 cierres sin
reiniciar entre lotes. Se tomó una muestra antes de la carga y se
muestreó el mismo PID después de cada lote. Una ronda con unos dos
segundos de espera entre lotes mostró más memoria privada que la ronda
que dejó pasar más de seis segundos. El transporte espera cinco
segundos en su estado de cierre final antes de liberar la conexión.

Para reproducir la segunda ronda, iniciar el dedicado con el JSON del
puerto ajustado a `maxPlayers=500`, `--resources`, `--world empty` y
`--run-for-ms 90000`. Usar el mismo puerto y PID durante todo el ensayo y
repetir seis veces el comando siguiente. Entre lotes, leer
`PrivateMemorySize64` después de 2 y de más de 6 segundos y confirmar
que el registro del servidor suma los 500 cierres del lote.

```powershell
build/windows-mingw/bin/vimp-load-bots.exe --dedicated-port $port --bots 500 --hold-ms 2000 --disconnect paced --format json
```

| Momento de la muestra | Rango de memoria privada |
|---|---:|
| Antes del primer lote | 3.026.944 bytes |
| Unos 2 segundos después de cada lote | 9.510.912–9.674.752 bytes |
| Más de 6 segundos después de cada lote | 4.050.944–5.541.888 bytes |

Con lotes separados solo por unos dos segundos, el máximo observado
tras un lote subió a 12.668.928 bytes. En la ronda con espera larga,
tras el sexto lote el proceso conservaba 5.312.512 bytes privados.
La memoria comprometida por el proceso incluye páginas reutilizables
del asignador y reservas ajenas a las conexiones activas.
[Lecturas por lote](validation/s06-22-memory-cycles.csv).

Se repitió la ronda con espera larga usando el enlace de diagnóstico y
marcas de tiempo monotónicas del sistema. Entre 1.008.063 operaciones de
asignación y liberación se identificaron 3.000 objetos UDP, 3.000 nodos
de sesión y 3.000 historiales de ping de las clases medidas en
`S06-19`. En las seis comprobaciones de reposo había cero objetos vivos
de esos tres puntos de asignación. El diagnóstico cuenta esas
asignaciones. La tabla anterior mide la memoria del binario Release.

## Perfil por fase y coste de codificación

Se perfiló el dedicado Release en Windows MinGW, en un Ryzen 5 3600,
con bots en un proceso separado y loopback UDP. Cada combinación tuvo
tres ejecuciones de cuatro segundos de permanencia a 30 Hz, con cierres
escalonados. El perfil también cubrió conexión y desconexión. Las
columnas de tiempo son medianas de los tres p99 por ejecución, en ms.

| Escenario | Observadores | Ticks | Tick | Recepción y despacho | Sesiones | Réplica | Lua | Simulación |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Puerto Lua | 16 | 384 | 1,602 | 1,594 | 0,080 | 0,001 | 0,082 | 0 |
| Puerto Lua | 500 | 672 | 2,925 | 2,881 | 0,179 | 0,006 | 0,115 | 0 |
| Demo con vehículo | 500 | 672 | 2,902 | 2,898 | 0,167 | 0,005 | 0,002 | 0,005 |

La recepción y el despacho, que incluyen responder a mensajes y registrar
cambios de sesión, dominaron el p99. En ese camino se unificó la escritura
de cabecera y cuerpo en un solo búfer y se mantuvo la validación del
paquete completo. Se comparó `d26474a` con `d08b89e` usando cinco
ejecuciones intercaladas por variante y 200.000 operaciones de codificación y
otras 200.000 de decodificación por tipo y ejecución. Los tamaños incluyen
la cabecera VIMP. Los tiempos son medianas en nanosegundos por operación.

| Mensaje | Bytes | Codificar antes | Codificar después | Decodificar antes | Decodificar después |
|---|---:|---:|---:|---:|---:|
| Hello | 34 | 781,1 | 163,5 | 41,6 | 39,2 |
| Welcome | 40 | 857,5 | 171,4 | 47,1 | 36,4 |
| Ping | 28 | 717,2 | 139,9 | 29,6 | 27,6 |
| Instantánea de dos entidades | 69 | 1.023,2 | 357,9 | 127,9 | 127,0 |

En otra comparación de cinco ejecuciones por variante con los mismos
500 observadores y Lua del puerto, el p99 del tick pasó de 2,710 a
2,837 ms y el de recepción y despacho de 2,651 a 2,775 ms. Se confirmaron
los 500 cierres en cada ejecución y se cumplieron los plazos de los 2.248
ticks. La reducción se midió en el codificador aislado. El escenario
completo mostró variación de una ejecución a otra.
[Datos por tick y fase](validation/s06-24-tick-phases.csv) ·
[Datos por mensaje](validation/s06-24-codec-ab.csv).

Para repetir la carga, usar el banco de dedicado con `--tick-profile`,
`--hold-ms 4000 --disconnect paced` y `--bots 16` o `--bots 500`. En
el puerto usar `--world empty --resources examples/scenarios/harbor/resources`.
Para el escenario simulado usar `--world demo` y omitir `--resources`.

El banco aislado se ejecuta con `build/windows-mingw/bin/vimp-protocol-bench.exe`.
Compara compilaciones Release y ejecuta las variantes de forma intercalada.

### Compresión negociada por UDP

La prueba `NetworkTest.CompressesFragmentsForNegotiatedClientsOnly` ejecutó
un dedicado local con el mismo mundo en las dos variantes. El primer
estado de una entidad ocupó **52 bytes** en formato original y **33 bytes**
con compresión negociada, un ahorro de **36,5 %** en el paquete VIMP. El
cliente aplicó las mismas posiciones en ambos casos. La prueba de protocolo
confirma que un fragmento denso que no reduce su tamaño conserva los bytes
del formato original. También se prueban tramos truncados, expansión por
encima de 256 bytes y flags de compresión en otros tipos de paquete.
[Prueba UDP](../tests/network_tests.cpp) · [Casos de protocolo](../tests/protocol_tests.cpp).

### Prioridad bajo saturación de fragmentos

En Windows MinGW, una sesión UDP local solicitó el mundo sin compresión
ni reducción en reposo, a 20 actualizaciones por segundo y con 64
entidades. El dedicado intentó publicar hasta 31.220 bytes VIMP/s de
fragmentos ante un límite de envío del transporte de **6.000 bytes/s**.
La prueba comprobó que se aplazaran fragmentos antes de enviar un
evento fiable de control y un ping, y exigió que el dedicado siguiera
preparando fragmentos mientras ambos mensajes se completaban.

Las ocho repeticiones verificaron la entrega del evento y la respuesta al
ping en la ventana de 450 ms, con la sesión activa. El límite corresponde
al escenario local de prueba, que mide el tráfico de control durante la
saturación. [Prueba de prioridad](../tests/network_tests.cpp).

### Recuperación al restablecer el ancho de banda

En las ocho repeticiones de la prueba ampliada se observaron fragmentos
aplazados con el límite de 6.000 bytes/s. El dedicado configura un máximo
de 32.768 bytes para el búfer de envío y no acumula estados de mundo en
una cola adicional de aplicación. Mientras había presión, se movió una
entidad del mundo. Al restaurar el límite de envío, el cliente reunió las
64 entidades y la posición nueva antes del plazo de verificación de 2,5 s.
El identificador de sesión se conservó y el servidor mantuvo un cliente.
[Configuración de transporte](../engine/networking/runtime.cpp) ·
[Prueba de recuperación](../tests/network_tests.cpp).

### Recuperación por clase con pérdida controlada

En Windows MinGW se repitieron ocho veces tres escenarios de UDP
en loopback. Se indujo pérdida de envío del 100 % durante 60 ms para
eventos fiables y sondas de ping, y durante 260 ms para la réplica de
mundo. Cada tiempo se mide desde el restablecimiento del enlace.

| Clase | Resultado observado | Mediana de recuperación |
|---|---|---:|
| Evento fiable | Se entregaron en orden el evento enviado durante el corte y el enviado después | 42,07 ms |
| Ping no fiable | La sonda enviada durante el corte quedó sin respuesta durante la observación. La nueva sonda recibió respuesta | 6,00 ms |
| Estado de mundo | Se conservó la última vista durante el corte. La siguiente actualización completa incorporó la posición nueva | 346,13 ms |

[Mediciones por ejecución](validation/s07-11-loss-recovery.csv) ·
[Escenarios de pérdida](../tests/network_tests.cpp).

### Cadencia adaptable del dedicado

En Windows MinGW se usó el escenario de puerto con Lua, dos procesos locales,
30 Hz en actividad y 10 Hz en reposo. Cada lote mantuvo las conexiones durante
4.000 ms y cerró de forma escalonada. Se registraron el reposo antes de la conexión,
la cadencia activa durante el lote y el regreso al reposo al cerrarlo.

| Bots | Ejecución | Ticks totales | Ticks en reposo | Intervalo activo medio | Intervalo en reposo medio | Trabajo p99 | Plazos incumplidos |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 16 | 1 | 144 | 15 | 33,333 ms | 100,060 ms | 0,540 ms | 0 |
| 16 | 2 | 147 | 17 | 33,336 ms | 100,014 ms | 0,474 ms | 0 |
| 16 | 3 | 147 | 17 | 33,331 ms | 100,091 ms | 0,408 ms | 0 |
| 500 | 1 | 239 | 16 | 33,332 ms | 100,109 ms | 2,781 ms | 0 |
| 500 | 2 | 239 | 16 | 33,333 ms | 100,072 ms | 2,804 ms | 0 |
| 500 | 3 | 239 | 15 | 33,334 ms | 100,034 ms | 2,923 ms | 0 |

Cada ejecución registró exactamente dos cambios de frecuencia y la misma
cadencia inicial y final de 10 Hz. Los 1.155 ticks muestreados cumplieron su
plazo y el dedicado aceptó los 1.548 cierres limpios. El perfil de Lua tuvo
un p99 de hasta 0,085 ms en estas ejecuciones.

```powershell
python tests/load_dedicated.py --server build/windows-mingw/bin/vimp-server.exe --bots-tool build/windows-mingw/bin/vimp-load-bots.exe --config examples/scenarios/harbor/server.json --resources examples/scenarios/harbor/resources --bots 500 --hold-ms 4000 --tick-profile --idle-tick-rate 10 --disconnect paced --world demo
```

[Banco de carga del dedicado](../tests/load_dedicated.py) · [Configuración y métricas](DEVELOPMENT.md#perfil-del-tick-del-dedicado).

### Coste de consultar la partición espacial

El banco compara el índice del dedicado con una búsqueda lineal de referencia
sobre el mismo mundo ordenado por ID. Antes de medir comprueba igualdad de
posiciones, tipos, prioridades, límite de 64 entidades y vista previa para las
500 consultas de cada conjunto. Se alternó el orden de medición en nueve lotes
y se repitió el proceso cinco veces en Windows MinGW en modo Release. La tabla
usa la mediana de los cinco resultados.

| Mundo | Entidades | Separación de la cuadrícula | Construir el índice | Consulta indexada | Búsqueda completa |
|---|---:|---:|---:|---:|---:|
| Pequeño | 64 | 8 m | 10,8 µs | 0,758 µs | 0,573 µs |
| Disperso | 1.024 | 8 m | 160,3 µs | 1,161 µs | 1,679 µs |
| Denso | 1.024 | 0,75 m | 11,2 µs | 16,801 µs | 14,216 µs |

En el mundo disperso, el índice redujo el coste de consulta un 30,9 %.
Una construcción y 500 consultas sumaron aproximadamente 0,741 ms con el
índice y 0,840 ms con la búsqueda lineal. En los mundos pequeño y denso,
la búsqueda lineal consumió menos tiempo por consulta.

```powershell
cmake --build --preset windows-mingw --target vimp-interest-bench
build/windows-mingw/bin/vimp-interest-bench.exe
```

[Banco de consultas espaciales](../tests/interest_bench.cpp) · [Índice del dedicado](../engine/synchronization/interest.cpp).

### Presupuesto de réplica con tráfico crítico

La prueba UDP ofreció una vista no comprimida de 64 entidades a 20 Hz con
una cuota de 2.048 bytes VIMP por segundo. Cada vista completa reservó
1.561 bytes. El siguiente cambio esperó a la renovación de la cuota sin
encolar fragmentos parciales. Se registraron 19 aplazamientos en una
ejecución y el evento fiable y el latido se completaron en 5 ms durante
la espera. Cuando se renovó la cuota, el cliente recibió la posición nueva
dentro de la misma sesión.

Una prueba con dos conexiones llenó la cuota de un cliente compacto
y verificó que un segundo cliente recibiera su vista inicial y un delta,
con cargo a su propia cuota. También se comprobó la actualización del
cliente compacto al comenzar su siguiente ventana.
[Contrato del presupuesto](PROTOCOL.md#presupuesto-de-réplica-por-conexión) ·
[Pruebas UDP](../tests/network_tests.cpp).

### Perfil UDP con cuatro jugadores inmóviles

La auditoría de protocolos usó ejecutables Release en un equipo Windows y
revisiones fijadas. VIMP ejecutó un dedicado y cuatro clientes en procesos
separados, todos en el adaptador simulado, con el mundo vacío, los jugadores
inmóviles en el origen, un tick de 100 Hz y un máximo de 20 ciclos de
instantáneas por segundo.

El arnés reenvía UDP por loopback y registra los segundos 1,25 a 5,25
después de iniciar los clientes. El perfil con perturbación aplica 35 ms
por sentido y pérdida total entre los segundos 2,75 y 2,90. Cuenta la
carga útil de los datagramas UDP antes de aplicar la pérdida. Esa unidad
incluye los datos que el transporte añade al paquete de aplicación.

| Perfil de VIMP | Repeticiones | Mediana de subida en 4 s | Mediana de bajada en 4 s | Datagramas perdidos en bajada |
|---|---:|---:|---:|---:|
| Loopback base | 3 | 2.016 bytes | 27.113 bytes | 0 |
| Retardo y corte breve | 3 | 1.929 bytes | 27.673 bytes | 12 a 14 |

Las seis ejecuciones de VIMP verificaron 24 ingresos y 24 cierres limpios
sin altas repetidas. La auditoría interna completó las dos condiciones y
las tres repeticiones para cada revisión examinada.
[Capturas de VIMP por ejecución](validation/s07-31-udp-loopback.csv) ·
[Revisión de VIMP medida](https://github.com/ROCLIC/VIMP/commit/5295495cc828cd3b3f6793b5fece68b03baed998).

```powershell
python tests/profile_udp.py --bin-dir build/windows-mingw/bin --runs 3
```

El tráfico observado depende de los mensajes que cada sesión genera para
representar un mismo estado lógico. La medición se limita al coste en el
enlace del escenario inmóvil. La validación de la compresión delta, el
ancho de banda bajo cuota y el tick dedicado conserva sus propios
escenarios y mediciones.

### Reproducción de la verificación de red

| Criterios | Escenario reproducible | Resultado observado |
|---|---|---|
| S07-01 a S07-06 | Suite de protocolo aislada, CLI y codificador de paquetes | [Compatibilidad y tamaños](VERIFICATION_REPORT.md#entrada-a-la-verificación-del-motor-de-red) · [Banco de codificación](#perfil-por-fase-y-coste-de-codificación) |
| S07-07 a S07-11 | UDP local con pérdida, retardo, fragmentación y tasa de envío controlada | [Orden y entrega](VERIFICATION_REPORT.md#transporte-fiable-y-no-fiable-bajo-pérdida-y-retardo) · [Saturación](#prioridad-bajo-saturación-de-fragmentos) · [Tiempos de recuperación](#recuperación-por-clase-con-pérdida-controlada) |
| S07-12 a S07-16 | Cierre y reanudación de sesiones, expiración de plazas, reloj con retardo inducido | [Restauración de sesión](VERIFICATION_REPORT.md#restauración-autorizada-de-la-sesión) · [Vencimientos](VERIFICATION_REPORT.md#latidos-vencimientos-y-liberación-de-recursos) · [Desfase](VERIFICATION_REPORT.md#desfase-de-reloj-bajo-retardo) |
| S07-17 a S07-21 | Reloj de interpolación, predicción, pérdida de instantáneas y referencia delta | [Margen temporal](VERIFICATION_REPORT.md#interpolación-con-latencia-variable) · [Reconciliación](VERIFICATION_REPORT.md#predicción-local-y-reconciliación) · [Bytes y recuperación delta](VERIFICATION_REPORT.md#ahorro-delta-y-recuperación-de-la-referencia) |
| S07-22 a S07-27 | Puerto con Lua, 16 y 500 bots, recorridos con dos vistas y banco espacial Release | [Cadencia y plazos](#cadencia-adaptable-del-dedicado) · [Coste por consulta](#coste-de-consultar-la-partición-espacial) · [Selección de vistas](VERIFICATION_REPORT.md#relevancia-suscripción-y-cruce-de-área) |
| S07-28 a S07-30 | Cuota de réplica, pérdida total y CLI en procesos independientes | [Presupuesto y control](#presupuesto-de-réplica-con-tráfico-crítico) · [Códigos de diagnóstico](VERIFICATION_REPORT.md#diagnóstico-de-rechazos-cortes-y-congestión) · [Estadísticas de sesión](VERIFICATION_REPORT.md#estadísticas-de-red-durante-la-sesión) |
| S07-31 a S07-33 | Perfiles equivalentes de cuatro sesiones y registro de la carga | [Condiciones y mediciones de VIMP](#perfil-udp-con-cuatro-jugadores-inmóviles) |

La suite de UDP se ejecuta con el filtro de GoogleTest `NetworkTest.*`
en `vimp-tests`. Cada fila enlaza las condiciones, los métodos o comandos
y los resultados de su recorrido.

## Cierre del bloque 2 con 500 observadores

Windows MinGW, revisión [46300da](https://github.com/ROCLIC/VIMP/commit/46300dae8e47b77d7d5d3223d244894201a5ee1b).
Cinco ejecuciones secuenciales en loopback. Un dedicado y un proceso con 500
observadores, recursos Lua del puerto, mundo inicial vacío, 30 Hz, cuatro segundos
de permanencia más altas y bajas escalonadas. Se mide el trabajo completo
del dedicado por tick, incluyendo red y Lua. Se desactivó la publicación
de estado. Para repetir, ejecutar cinco veces desde la raíz tras compilar.

```powershell
python tests/load_dedicated.py --server build/windows-mingw/bin/vimp-server.exe --bots-tool build/windows-mingw/bin/vimp-load-bots.exe --config examples/scenarios/harbor/server.json --resources examples/scenarios/harbor/resources --bots 500 --hold-ms 4000 --disconnect paced --tick-profile
```

| Indicador | Resultado |
|---|---:|
| Ticks observados | 5 × 224 |
| Plazos incumplidos | 0 de 1120 |
| Cierres confirmados en el servidor | 2500 de 2500 |
| Mediana del p99 de trabajo por tick | 2,6887 ms |
| Mayor duración de trabajo registrada | 3,4112 ms |
| Mediana del p99 de recepción | 2,6616 ms |
| Mediana del p99 de Lua | 0,0859 ms |
| Mediana del p99 de replicación | 0,0069 ms |
| Mediana del p99 de RTT local | 30,025 ms |

[Mediciones por ejecución](validation/block02-46300da-500.csv).
Los percentiles de las fases se calculan por separado y no se suman.
Los resultados corresponden a carga breve de observadores locales. Para
evaluar movimiento sostenido, clientes gráficos o redes externas se requieren
escenarios distintos. El ensayo de memoria S06-19 conserva sus propias
revisiones de referencia y optimizada.

## S11-31 · Esfuerzo de migración

Windows MinGW, SDK de `a6732be`. Se prepararon versiones nativas a mano
para cuatro recursos propios de llegada, aviso, turno de servicio y distintivo.
[Prueba](../tests/migration_bench.py) y [datos](validation/s11-31-migration.csv).
Para repetir la medición desde la raíz, ejecutar
`python tests/migration_bench.py --tool build/windows-mingw/bin/vimp-resource.exe --runs 5`.

| Operación en los cuatro recursos | Adaptación manual | migrate |
|---|---:|---:|
| Líneas Lua que debe cambiar el autor | 10 | 0 |
| Manifiestos JSON que debe escribir el autor | 4 | 0 |
| Pasos de preparación del operador | 12 | 4 |
| Mediana de tiempo de máquina por recurso | 1,134 ms | 9,834 ms |

Los pasos manuales son crear la carpeta, escribir el manifiesto y adaptar el
script. La ruta automática requiere una invocación por recurso y genera
una capa compartida adicional. Las entradas Lua de estos cuatro casos se
conservan. Los pasos de preparación se reducen un 66,7 %. La comprobación
de comportamiento posterior es común y queda fuera del cronómetro.
Pasaron 40 comprobaciones, con cinco repeticiones por método y recurso en
orden alternado. El tiempo manual reproduce la escritura de los archivos
ya adaptados. La ruta automática incluye crear el proceso y validar los
archivos. La ejecución automática tarda más tiempo de máquina en este
ensayo. No se midieron minutos de trabajo humano ni se extrapola a
recursos que necesiten reescritura de dependencias o funciones del juego.

## Selección de vistas y perfil de tick del bloque 6

Se mantiene una referencia de CPU y memoria con tres pasadas por tamaño. Para reproducirla compila Release en el mismo equipo y sin otras cargas de prueba. En cada revisión emplea los [comandos y condiciones del primer perfil](VERIFICATION_REPORT.md#s26-01). Usa nombres de salida distintos. El perfil resume los tiempos de trabajo del servidor por separado del tiempo de ida y vuelta. Los contadores CPU y RSS pertenecen al proceso completo, incluidos los clientes.

```sh
python tests/compare_profiles.py docs/validation/S26-before.json docs/validation/S26-after.json --out cambios.json
```

La comparación exige la misma máquina declarada, duración, tamaños, ancho de instancia y número de pasadas. Para cada métrica de coste imprime los aumentos, guarda también las mejoras y devuelve 1 cuando hay señales que investigar. El umbral porcentual predeterminado es cero. Ante un aumento, repite en orden alternado sobre un mismo equipo y revisa la dispersión, los denominadores y la resolución del contador antes de atribuir la causa. Verifica además los resultados funcionales del escenario. Un aumento de RTT en bucle local no mide por sí solo el coste de selección del servidor.

La serie se repite tras cambiar la ruta de sincronización. Las pruebas rápidas de CTest comprueban la contabilidad de las etapas sin exigir una velocidad de CPU concreta. Los bancos vimp-view-jobs, vimp-entity-bench, vimp-interest-bench y vimp-wire-bench se ejecutan sin argumentos para la medición completa. [Índice de datos y alcance](VERIFICATION_REPORT.md#s26-17).

### Control ampliado en ventanas de veinte segundos

El 25 de diciembre se repitió la comparación con las mismas dos variantes enlazadas de [S26-17](VERIFICATION_REPORT.md#s26-17). Se cotejó el contenido de interest.cpp de A con af0f168 y el de B con 1921588 mediante git hash-object. [Secuencia, hashes y métricas individuales](validation/S26-extended.json). Cada ejecución arranca un proceso nuevo que incluye servidor y clientes en loopback. Un recurso Lua de servidor, 30 ticks por segundo y hasta 5 snapshots por segundo. El perfil exige cierre completo, movimiento y convergencia a cero milímetros.

Desde la raíz usa `python -B tests/scale.py --tool RUTA_BINARIO --stages 100 500 1024 --duration 20 --out RUTA_NUEVA.json` en orden ABBA BAAB. Agrupa las cuatro salidas de cada variante con [tick_profile.py](../tests/tick_profile.py) y calcula la mediana de cada métrica. Para la segunda serie usa solo `--stages 1024` y el orden BAAB ABBA ABBA BAAB. Compara las dos rondas contiguas en cada pareja. No mezcles ambas series ni las ventanas de ocho segundos.

| Serie y bots | Tick p95 A y B en ms | RTT p95 A y B en ms | CPU A y B en ms | Pico A y B en MiB | Ticks tardíos A y B |
|---|---|---|---|---|---|
| Tres etapas, 100 | 0,81 → 0,68 | 35,16 → 35,54 | 266 → 203 | 20,61 → 20,96 | 0 → 0 |
| Tres etapas, 500 | 8,64 → 7,20 | 39,45 → 39,54 | 4805 → 4828 | 63,31 → 63,44 | 0 → 0 |
| Tres etapas, 1024 | 25,49 → 20,20 | 74,03 → 78,33 | 15063 → 15297 | 131,21 → 131,09 | 4 → 1,5 |
| Solo 1024 | 24,63 → 19,24 | 72,82 → 74,00 | 14633 → 14313 | 130,81 → 131,27 | 3 → 0 |

En la segunda serie el p95 del tick bajó en 8 de 8 parejas. El máximo de B fue 20,40 ms y el mínimo de A fue 23,50 ms. El RTT subió en cuatro parejas y bajó en cuatro, con rangos de 70,71–79,68 ms para A y 71,09–82,07 para B. La diferencia entre medianas de RTT es +1,19 ms. El [banco](../tests/load_bots.cpp) atiende a los clientes después del servidor en el mismo hilo. Queda por aislar la contribución del transporte y la planificación entre procesos. La mejora repetida corresponde al trabajo del tick. Se conservan las subidas de RTT, memoria y CPU observadas en cada escenario.

## Paired simulation rates

26 December 2026, revision 11b5fb6. [Configuration, per-run results and binary hash](validation/master-capacity.json) · [Reproduction](SCALABILITY.md#paired-tick-rates). Each cell is a median of three runs. Rates are in Hz, times in ms, memory in MiB, throughput in decimal kB/s, packets per second. CPU is the process time divided by elapsed time in logical cores, including all local clients. Windows process accounting advanced in 15.625 ms steps during these short runs. Small CPU differences are inconclusive.

| Clients | Target | Observed | Tick p95 | RTT p95 | CPU | Peak RSS | Up / down kB/s | Up / down packets/s |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 64 | 30 | 29.994 | 0.743 | 32.054 | 0.006 | 16.03 | 15.72 / 249.85 | 182 / 446 |
| 64 | 60 | 59.997 | 0.642 | 17.053 | 0.008 | 16.18 | 15.70 / 256.93 | 181 / 457 |
| 128 | 30 | 29.995 | 1.601 | 32.233 | 0.023 | 22.36 | 30.99 / 503.41 | 358 / 905 |
| 128 | 60 | 59.994 | 1.387 | 18.394 | 0.021 | 22.63 | 31.14 / 519.03 | 360 / 932 |
| 256 | 30 | 29.987 | 2.562 | 33.791 | 0.082 | 34.80 | 60.80 / 739.31 | 700 / 1594 |
| 256 | 60 | 59.978 | 2.160 | 20.340 | 0.084 | 34.75 | 60.76 / 740.31 | 697 / 1611 |

Across 18 independent eight-second holds, 2688 client sessions closed, each with at least 26 moves. No late ticks or missing application fragments were observed. Final error converged to zero in each run. During movement the displayed replica can lag. The 60 Hz configuration reduced local median p95 RTT in all three pairs of workload groups. Scheduling delay contributes to RTT. A lower per-tick time does not establish lower total CPU at twice the rate. Retain 30 Hz by default pending sustained, multi-host tests at deployment snapshot rates.

## Follow-up on 3ee394d

Windows Release with the final code changes, [18 runs with individual counters and binary fingerprint](validation/master-sustained.json). Each run held one simulated world with one active Lua script for 24 seconds with up to five snapshot opportunities per second. Three runs per cell. Values are medians of per-run statistics except the total late ticks. Traffic columns show client upload and download in decimal kB/s. PPS denotes packets per second. CPU covers the local process including clients, in equivalent cores. The short process-time samples have coarse resolution on Windows.

| Clients | Target Hz | Actual Hz | Tick p95 ms | RTT p95 ms | CPU cores | Peak MiB | Up kB/s | Down kB/s | Up PPS | Down PPS | Late ticks |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 64 | 30 | 29.998 | 0.365 | 35.655 | 0.005 | 16.262 | 20.540 | 188.770 | 286.714 | 547.829 | 0 |
| 64 | 60 | 59.996 | 0.309 | 20.253 | 0.008 | 16.438 | 20.574 | 195.082 | 287.300 | 558.586 | 0 |
| 128 | 30 | 29.997 | 0.900 | 36.007 | 0.023 | 24.578 | 40.852 | 495.322 | 570.694 | 1141.410 | 0 |
| 128 | 60 | 59.995 | 0.740 | 20.139 | 0.017 | 24.707 | 40.818 | 506.678 | 570.977 | 1177.423 | 0 |
| 256 | 30 | 29.996 | 2.223 | 36.423 | 0.081 | 37.980 | 80.930 | 1239.017 | 1132.037 | 2672.713 | 0 |
| 256 | 60 | 59.993 | 2.084 | 20.999 | 0.081 | 37.824 | 80.867 | 1246.786 | 1130.247 | 2731.865 | 1 |

Across the 18 runs, 2688 sessions closed after 211120 moves. All 1310696 application fragments were accounted for, including ramp and drain. Final error was zero. A single late tick among 19440 occurred in the second 256-client run at 60 Hz. The higher rate reduced the measured application RTT p95 across all three client groups. This does not establish a deployment CPU advantage. Keep 30 Hz by default. Test realistic snapshot rates, remote machines, voice and workload diversity before increasing it.

Reproduce with the [paired-rate harness](SCALABILITY.md#paired-tick-rates) using `--duration 24 --rounds 3`. The earlier eight-second comparison used a different binary and duration, so it is not a controlled before-and-after speedup test.

## Repeated sessions on a dedicated Harbor process

[Windows results](validation/operations-soak.json) use one server with the Harbor Lua resource, 30 Hz simulation and a configured 10 Hz snapshot rate. A separate client process starts 128 local sessions per wave. Each 150 second hold ends in a paced disconnect. Six waves took 925.678 seconds including connection and drain. All 768 disconnects were confirmed by the server, with 114571 pong responses in the client reports. These are repeated sessions on a single machine, with other tests running concurrently.

| Wave | Median RSS (MiB) | Sampled peak (MiB) | RSS after drain (MiB) | RTT p95 (ms) |
| --- | --- | --- | --- | --- |
| 1 | 11.949 | 12.176 | 12.184 | 32.154 |
| 2 | 12.826 | 13.461 | 12.957 | 34.249 |
| 3 | 13.273 | 14.020 | 12.992 | 35.005 |
| 4 | 13.215 | 13.996 | 12.941 | 35.015 |
| 5 | 13.379 | 13.984 | 13.387 | 35.012 |
| 6 | 13.586 | 14.039 | 13.289 | 36.260 |

The server's working set after drain rose by 1.105 MiB from the first wave to the last. That observation is insufficient to identify or rule out a leak. The first 8192 of 27766 ticks had zero deadline misses and a work p95 of 0.171 ms. The [tick sampler](../server/main.cpp) stops collecting when its buffer fills. It does not establish deadline compliance for the remaining ticks. Asynchronous status writes peaked at 132.85 ms across 267 measured writes. The client generator measures connected sessions, independent of the moving scenario in the next section. The two memory scopes differ.

```text
python -B tests/dedicated_soak.py --bin build/windows-mingw/bin --bots 128 --waves 6 --seconds 150 --out harbor-soak.json
```

## Five minutes with 500 simulated clients

[Complete samples](validation/master-500.json) for the Windows Release build of 3ee394d. One local worker ran the server, one Lua resource and 500 moving bots. All 300 one-second samples reported 500 clients. There were 483500 movements with at least 967 per bot, and 500 confirmed closes. One process on loopback with a 5 Hz snapshot ceiling is the scope of this test.

| Measurement | Result |
|---|---|
| Elapsed and simulation | 300.004 s, 9000 ticks, 29.9996 Hz, zero late ticks |
| Tick work | 1.099 ms mean, 6.574 ms p95, 10.265 ms maximum |
| Application RTT | 149724 observations, 23.031 ms mean, 42.652 ms p95, 52.491 ms p99 |
| Process CPU | 67.703 processor seconds, 0.226 equivalent cores including clients |
| Resident memory | 71.336 MiB peak, minute averages of 62.43, 67.60, 69.81, 70.14 and 70.38 MiB |
| Aggregate client traffic | 172.01 kB/s sent, 2863.50 kB/s received, 2591 and 6380 packets/s respectively |
| Application fragments | 3410544 sent, 3410544 received across ramp, hold and drain |
| Positional differences | 9600000 active observations, 70.03 mm mean and 250 mm maximum. All 32000 final comparisons converged to zero within 157.92 ms. |

Resident memory grew during the run. The harness retains measurement history. Five minutes cannot establish long-term memory stability or isolate server-only resource usage. The application fragment counters do not measure physical UDP packet loss.

```text
python -B tests/scale.py --tool build/windows-mingw/bin/vimp-load-bots.exe --stages 500 --duration 300 --out stress.json
```

## Harbor y memoria en seis rondas

[Datos del proceso 1907f1e](validation/harbor-soak-1907f1e.json). Windows x64 LLVM-MinGW Release, un servidor dedicado local a 30 Hz, 10 snapshots/s, 128 bots por ronda, 150 s de permanencia, cierre escalonado. Los límites se fijaron antes de medir. El verificador se ejecutó sobre el informe al terminar.

| Indicador | Criterio | Resultado |
|---|---:|---:|
| Cierres limpios | 768 | 768 |
| Mayor RTT p95 de las seis rondas | <100 ms | 35,070 ms |
| Crecimiento residente tras desconectar entre primera y sexta ronda | <32 MiB | 1,770 MiB |

Los clientes recibieron 114.472 respuestas de ping. El servidor completó 27.776 ticks sin incumplir el plazo de 30 Hz. Tiempo transcurrido hasta la sexta lectura de memoria 925,724 s. Cada p95 resume una lectura final por cliente. La memoria de trabajo de Windows se midió tras cada ronda y no equivale al total de asignaciones vivas. Estas sesiones locales no bastan para excluir fugas lentas ni predecir el comportamiento de Internet. El perfil de tick incluido corresponde a la ventana inicial.

~~~powershell
python -B tests/dedicated_soak.py --bin build/windows-mingw/bin --harbor-budget --out build/harbor-new.json
~~~

Usar una ruta nueva. Si el informe se completa pero incumple los límites, queda guardado para diagnosticarlo y el comando falla.

## Coste del adaptador simulado

[Mediciones](validation/adapter-windows.json) de tres ejecuciones de vimp-entity-bench sin argumentos, Windows x64 LLVM-MinGW Release. Mediana de tres tiempos medios en microsegundos por lote, 2.000 rondas por ejecución. Se usan objetos con coordenadas deterministas y se contrastan las posiciones finales y las sumas de control. La copia incluye el recorrido del resultado.

| Objetos | Actualizar todos | Consultar todos | Copiar y recorrer |
|---:|---:|---:|---:|
| 64 | 0,971 | 0,634 | 0,998 |
| 500 | 8,052 | 5,024 | 7,427 |
| 1.024 | 16,939 | 11,958 | 17,191 |

El ensayo usa MockGameAdapter, sin red, renderizado ni juego externo. La creación de los objetos se realiza fuera del intervalo. No se deduce un coste por jugador ni un límite de capacidad del servidor. Otras pruebas de CTest estaban en curso, por lo que las cifras son orientativas.

## Recursos Lua por ronda de carga

[Informe Windows x64 Release](validation/harbor-resource-profile.json). Dos rondas de 128 clientes locales en el mismo servidor. 30 segundos activos por ronda, 256 cierres limpios, muestreo solicitado cada segundo, 67 muestras y 2.043 ticks acumulados por recurso en el último corte. El intervalo incluye arranque, conexiones y drenaje. Las medias son tiempo de pared acumulado dividido por ticks, no CPU. Hubo otras pruebas locales en paralelo.

| Recurso | Media por tick | Mayor tick observado | Pico del heap Lua |
|---|---:|---:|---:|
| harbor-layout | 5,322 µs | 31,3 µs | 34.141 bytes |
| harbor-beacon | 10,690 µs | 101,2 µs | 79.837 bytes |

~~~powershell
python -B tests/dedicated_soak.py --bin build/windows-mingw/bin --profile-resources --bots 128 --waves 2 --seconds 30 --out build/harbor-profile-new.json
~~~

El ensayo falla si un recurso se deshabilita, si faltan muestras o si deja de avanzar el contador de ticks. Los picos de Lua excluyen asignaciones nativas. Estos dos recursos no representan código de terceros.

## Repetición de Harbor con perfiles por recurso

[Informe e07fa91](validation/harbor-soak-e07fa91.json). Se repitió el presupuesto en Windows con `--harbor-budget --profile-resources`. Tiempo hasta la sexta lectura 925,592 s. Se registraron 768 cierres limpios y 114.489 respuestas de ping. El mayor p95 de las seis rondas fue 35,006 ms. El crecimiento de memoria residente tras desconectar entre la primera y la sexta ronda fue 1,383 MiB. Los 27.768 ticks observados cumplieron el plazo a 30 Hz. Cada recurso aportó 906 muestras. Cambiaron la compilación y el perfilado, de modo que la diferencia con 1907f1e no permite atribuir una mejora a la instrumentación.

## Servicios locales y launcher

[Mediciones](validation/local-services-windows.json) en Windows x64 LLVM-MinGW Release. El launcher corresponde a e07fa91. Cada una de cinco ejecuciones consultó un catálogo HTTP de prueba de 500 entradas y comprobó 60 cambios de texto con recuento de resultados. Mediana hasta el control disponible 86,33 ms. Mediana de carga adicional 28,28 ms. Mediana de los cinco p95 del filtro 3,668 ms. La prueba no mide el primer fotograma visible ni un servidor remoto.

Directorio HTTP local con SQLite temporal y 500 registros. Cuatro trabajadores completaron 80 consultas paginadas y 20 latidos. P95 conjunto 64,321 ms, 85,29 solicitudes/s, sin errores ni saturación. El ensayo posterior creó cuatro cuentas de prueba y validó la identidad en 80 consultas de sesión con cuatro trabajadores. P95 18,636 ms. Se excluyen el alta y el inicio de sesión. Tras cambiar una clave se rechazó su sesión y las otras tres siguieron activas.

El panel ejecutó cinco series independientes de doce comandos con cuatro trabajadores en cada variante. Se mide desde la entrada en control hasta el acuse, incluida la espera del bloqueo. Se verificaron por separado las doce salidas recibidas en orden. La mediana de 60 comandos pasó de 411,10 a 260,32 ms y el p95 de 412,91 a 310,35 ms. La segunda serie también adapta el recurso de prueba para conservar mensajes pendientes bajo la cuota del registro. No se atribuye toda la diferencia a un solo cambio ni se garantiza esa latencia en otros equipos.

~~~powershell
python -B tests/launcher_profile.py build/windows-mingw/bin/vimp-launcher.exe
python -B tests/directory_capacity.py --services services
1..5 | ForEach-Object { python -B tests/panel_commands.py build/windows-mingw/bin concurrent }
~~~
