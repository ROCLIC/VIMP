# Laboratorio de escalabilidad de VIMP

## Cómo repetir las pruebas

Desde la raíz de VIMP, con el preset configurado, reserva un nombre nuevo por informe. La herramienta rechaza la sobrescritura y detiene la progresión en el primer fallo. Elige los escalones según la memoria y los núcleos disponibles. Para comprobar primero dos servidores pequeños se puede usar `ctest --preset windows-mingw -R vimp-scale-smoke`.

```powershell
cmake --build --preset windows-mingw --target vimp-load-bots --parallel 4
$tool = "build/windows-mingw/bin/vimp-load-bots.exe"
python -B tests/scale.py --tool $tool --stages 16 32 64 100 250 500 1000 1024 2000 5000 --out carga.json
python -B tests/scale.py --tool $tool --stages 100 --duration 180 --out sostenida.json
```

Se usó un equipo Windows x64 con Ryzen 5 3600, 6 núcleos físicos, 12 hilos y 32 GiB de RAM. Compilación Release. Los resultados incluyen actividad del sistema y coste de instrumentación. La [primera serie](validation/S25-stages.json) mide la convergencia final. La [repetición](validation/S25-active.json) añade muestreo durante el movimiento y un escalón adicional en el límite de una instancia.

Cada proceso ejecuta un servidor VIMP, un adaptador simulado sin vehículos, un script Lua de reloj en cada tick y clientes propios sin interfaz. Solo se utiliza loopback. Cada bot tiene una entidad y envía una entrada por turno en uno de cuatro grupos, con 75 ms como intervalo mínimo entre grupos. La suscripción usa radio 6, snapshots a un máximo de 5 Hz y ticks a 30 Hz. Se admiten grupos desiguales. Se comprueban las conexiones, el movimiento, las respuestas de latido, la confirmación de cada secuencia, la vista propia y el cierre individual.

El coordinador espera a que todos hayan recibido estado inicial, abre una barrera común y comprueba el solapamiento con marcas de inicio del mismo equipo y duraciones monotónicas. Exige al menos un 90 % de ventana común. Cada proceso cuenta con mundo y lógica independientes. Los tamaños se equilibran con `--width` como máximo por proceso. Los bots de procesos diferentes no intercambian estado.

## Límites revisados

| Ámbito | Decisión y motivo |
|---|---|
| Sesiones | `engine/core/config.cpp` valida de 1 a 1024 por instancia y 32 por defecto. El límite coincide con la capacidad del adaptador. Se retiró el tope adicional de 1000 de ambos generadores de carga. |
| Entidades | `engine/entities/types.hpp` y `server/main.cpp` limitan a 1024 con interés espacial y 64 sin él. El dedicado calcula su capacidad por escenario, con un mínimo predeterminado de 11. Hay que reservar espacio para objetos y vehículos cuando compartan el mundo. El laboratorio asigna un espacio por bot. |
| Vistas | `server/server.cpp` selecciona hasta 64 por vista fragmentada y 11 en el formato básico. El escenario anterior de zonas exige vistas completas y admite cuatro grupos de 64 con radio 6 o 64 en total sin filtro. El perfil nuevo verifica posiciones visibles por receptor y admite varias vistas parciales. |
| Paquetes | `engine/protocol/protocol.hpp` acota el mensaje de aplicación a 256 B. Con 12 B de cabecera y 17 B de snapshot se admiten 11 posiciones de 20 B. En el mundo fragmentado hay 19 B adicionales de cabecera y entre 21 y 47 B por entidad, de 10 a 4 entidades por fragmento. El delta debe caber en el mensaje y admite retorno al envío completo. Cambiar el formato requiere compatibilidad explícita con los receptores. |
| Presupuesto | La vista más costosa de 64 entradas con todos los campos usa 16 fragmentos y 3504 B. Cabe en la reserva de dos segundos al mínimo configurable de 2048 B/s. En el ensayo se deja el presupuesto opcional desactivado. El motor permite 10 a 240 ticks/s y 1 a 20 snapshots/s hasta la frecuencia del tick. |
| Banco | Se reservan 32 posibles puertos locales entre 44120 y 44151. El coordinador admite hasta 32 procesos y ventanas de 4 a 600 s para acotar procesos, muestras y tiempo. El límite práctico depende del equipo y de los puertos disponibles. La serie predeterminada termina en 5000. |

## Lectura de los datos

- `series` conserva una serie por proceso muestreada cada segundo y al finalizar. Los tiempos de CPU de proceso en milisegundos incluyen usuarios y núcleo, clientes, servidor, red y Lua. La resolución de Windows puede dar cero en intervalos breves. Se conservan también ciclos de proceso en Windows. En Linux se usa getrusage y se lee la memoria residente de /proc. El contador de ciclos en esa plataforma queda a cero por falta de medición.
- `rss` y `peak_rss` están en bytes. El pico agregado suma máximos de proceso hasta el fin de la ventana, incluida la rampa. Los máximos pueden ocurrir en instantes distintos. Se dividen ese valor y los ciclos de la ventana por el total de clientes activos. Son costes del ensayo completo por bot.
- `rtt_ms` usa los PONG observados durante la ventana. Media, desviación poblacional, p95 y p99 se calculan sobre las mismas muestras agrupadas. Se toma el rango superior entero para cada percentil. El jitter es la media de diferencias absolutas entre RTT consecutivos de cada bot, ponderada por número de pares.
- Las tasas de transporte `up_Bps` y `down_Bps` indican bytes por segundo enviados y recibidos desde los clientes. `up_pps` y `down_pps` son paquetes por segundo. Se suman tasas recientes por cliente, se promedian las observaciones de la ventana por proceso y se suman los procesos. La biblioteca estima las tasas internamente.
- `loss_pct` mide paquetes de aplicación de mundo. Se divide la diferencia entre fragmentos enviados y recibidos por los enviados y se multiplica por 100. Incluye rampa, convergencia y 250 ms de drenaje. El corte puede contar mensajes en tránsito. Excluye envíos diferidos antes de salir, otros mensajes y retransmisiones internas. Para pérdida inducida sobre datagramas se usa el [ensayo de transporte](SCENARIOS.md).
- `hz` promedia frecuencias por proceso. `work_ms` agrupa las duraciones de tick, incluyendo lista de jugadores, callback Lua y sondeo del servidor. El sondeo de los clientes queda fuera. `late_ticks` cuenta finales posteriores al plazo del tick siguiente. `server_ms` suma tiempos de sondeo de servidor. Dentro de ellos, `encode_ms` mide preparación y codificación de los fragmentos únicos de mundo. No se deben sumar ambas fases.
- `entities` cuenta entidades autoritativas. `views` suma apariciones en las vistas. La distancia euclídea compara las coordenadas de cada aparición con la posición autoritativa cuantizada al mismo instante de lectura, en milímetros. La media activa pondera por apariciones. Incluye antigüedad de la réplica. Al cesar las entradas se mide por separado el tiempo hasta que todas las secuencias están confirmadas y el máximo visible es cero, con un plazo de cinco segundos.
- Los resultados corresponden a bots en movimiento. Los perfiles básicos de [sesiones y latidos](BENCHMARK_RESULTS.md) prueban conexiones inactivas. El [escenario funcional](SCENARIOS.md) cubre tráfico, vehículos y recursos con menos participantes. Ninguna cifra acredita 5000 personas jugando, una única ciudad compartida a esa escala o integración con GTA VI.

## Resultados con movimiento

Mediciones del 22 de diciembre de 2026. Ventanas de 8 s por escalón. Cada fila completó las entradas y cierres de todos sus participantes. Los tiempos de RTT y desfase se refieren a la carga activa. Los plazos vencidos se cuentan sobre los ticks de todas las instancias.

| Bots | Instancias | Movimientos | Hz | RTT medio / p95 / p99 en ms | Ticks tardíos / total | Pico MiB | Error medio / máximo en mm |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 16 | 1 | 420 | 29.99 | 19.85 / 25.09 / 25.09 | 0 / 240 | 11.2 | 61.11 / 250 |
| 32 | 1 | 840 | 29.99 | 23.39 / 32.97 / 33.21 | 0 / 240 | 12.6 | 100.00 / 250 |
| 64 | 1 | 1696 | 30.00 | 24.72 / 32.99 / 35.05 | 0 / 240 | 17.0 | 59.66 / 250 |
| 100 | 1 | 2625 | 30.00 | 24.38 / 32.95 / 35.56 | 0 / 240 | 20.5 | 52.43 / 250 |
| 250 | 1 | 6563 | 30.00 | 23.18 / 33.19 / 41.24 | 0 / 240 | 37.0 | 46.93 / 250 |
| 500 | 1 | 13000 | 29.98 | 20.12 / 36.02 / 42.01 | 0 / 240 | 58.7 | 82.63 / 250 |
| 1000 | 1 | 25750 | 29.97 | 35.90 / 73.49 / 79.58 | 1 / 240 | 112.5 | 110.26 / 250 |
| 1024 | 1 | 26112 | 29.99 | 36.52 / 70.34 / 87.11 | 1 / 240 | 116.8 | 97.84 / 250 |
| 2000 | 2 | 51250 | 29.98 | 39.50 / 76.72 / 87.71 | 11 / 480 | 228.0 | 102.67 / 250 |
| 5000 | 5 | 125250 | 29.95 | 46.10 / 92.44 / 113.65 | 148 / 1199 | 564.6 | 91.19 / 250 |

En el ensayo de 5000, 148 de 1199 ticks sobrepasaron su plazo y el p95 del trabajo por tick llegó a 37,47 ms para un presupuesto de 33,33 ms. La primera serie ya registró 142 retrasos a esa escala. La media cercana a 30 Hz oculta esa variación. En esta repetición se observaron 2 560 000 posiciones durante el movimiento. Después de la última entrada, las 320 000 posiciones visibles coincidieron con el servidor en un máximo de 149 ms.

## Prueba sostenida

La [serie de 180 segundos con 100 bots](validation/S25-sustained.json) completó 58 975 movimientos, al menos 589 por cliente, 5401 ticks sin vencimientos y los 100 cierres. El RTT p95 fue de 35,99 ms en 17 916 observaciones. Se recibieron los 190 792 fragmentos enviados. La memoria residente pasó de 16,84 a 19,13 MiB entre la primera y última muestra. El proceso conserva las muestras de latencia y los tiempos de tick para el informe. Este intervalo solo permite evaluar estabilidad a corto plazo. El ensayo anterior de [16 bots activos](validation/S24-19-soak.json) proporciona un segundo perfil de tres minutos.

### Diez minutos con 500 clientes

La [serie ampliada](validation/S25-500-600s.json) corresponde a la revisión `c683dfb`. Se reproduce con `python -B tests/scale.py --tool $tool --stages 500 --duration 600 --out carga500.json`. La única instancia mantuvo 500 sesiones en las 600 muestras. Completó 971 125 entradas, con un mínimo de 1942 por cliente, y 500 cierres confirmados. Se recibieron 6 866 612 de 6 866 612 fragmentos. El RTT medio fue de 22,78 ms y el p95 de 43,12 ms.

De 18 000 ticks, uno terminó fuera de plazo. El p95 de trabajo fue de 7,97 ms. En 19 200 000 observaciones de posición el desfase medio fue de 77,09 mm y el máximo de 250 mm. Las 32 000 apariciones finales coincidieron con la autoridad a los 166,23 ms o antes.

La memoria residente media del proceso pasó de 62,12 MiB el primer minuto a 71,77 MiB el último. El pico fue de 73,57 MiB. El laboratorio conserva distribuciones y series hasta crear el informe. Solo las 299 480 muestras RTT y las 18 000 duraciones de tick requieren 2,42 MiB de datos de doble precisión, sin contar la capacidad reservada y el resto de estructuras. La medición incluye el proceso completo. Queda sin atribuir parte del crecimiento observado y el ensayo no acredita un consumo constante en sesiones indefinidas.

## Paired tick rates

Build the Release load worker and use a fresh output path for each run.

```text
python -B tests/capacity.py --tool build/windows-mingw/bin/vimp-load-bots.exe --duration 8 --rounds 3 --out ratings.json
```

Each round starts independent workers with 64, 128 and 256 moving clients. Each pair reverses rate order on alternating rounds. Both use a single local world, one Lua script, interest radius 6 and at most five snapshots per second. The worker reports its actual settings. The harness rejects incompatible settings or missing pairs. To run one rate use `tests/scale.py --tick-hz 60` with its existing options. The default is 30 Hz. The shipping server configuration is unchanged.

CPU represents processor seconds per elapsed second, including simulated clients, transport and server. RSS is peak process resident memory. Transport rates are samples summed across clients, in bytes and packets per second. Fragment loss uses application sends and receives from ramp through drain. It is distinct from raw UDP datagram loss. Tick work includes the script, roster and server poll. Clients are polled separately. Per-run p95 measurements and medians across runs are retained. Only a completed run is evidence. This workload cannot determine public server capacity.
