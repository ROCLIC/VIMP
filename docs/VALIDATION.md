# Validación de VIMP

La [aceptación del bloque 7](BLOCK_07_EVIDENCE.md) identifica la revisión comprobada, los ensayos del ZIP 0.1.10 y los resultados posteriores. Los recuentos de la revisión original que siguen son históricos.

## Segundo ciclo de CI

Revisión `8d5b63e2ac50274973d215804fcbfeff6f381ffa`. Los cuatro flujos terminaron correctamente.

- [Compilación y pruebas](https://github.com/ROCLIC/VIMP/actions/runs/52312644095) en Windows MSVC y Ubuntu, reconstrucción de 0.1.10 y cruce en ambos sentidos. También se comprobó tráfico sostenido. Linux añade red aislada, instalación y sanitizadores de direcciones y comportamiento indefinido.
- [Restauración del directorio](https://github.com/ROCLIC/VIMP/actions/runs/52312643985) entre Windows y Linux en ambas direcciones.
- [Contratos de almacenamiento](https://github.com/ROCLIC/VIMP/actions/runs/52312644012) de SQLite, PostgreSQL, MySQL y MariaDB. El archivo experimental se ensayó en SQLite.
- [Diagnóstico nativo](https://github.com/ROCLIC/VIMP/actions/runs/52312644103) con ThreadSanitizer.

La ampliación local con la Alpha 0.1.9 de Windows cotejó las dos huellas de la [referencia histórica](validation/S30-compatibility-019.json). Sus cuatro combinaciones también terminaron correctamente, con dos snapshots distintos cada una. En total se observaron dieciséis sesiones al contar las tres matrices externas y la reconstruida. Véanse los [informes y huellas](validation/evolution-02.json).

## Evolución de ingeniería

La [segunda revisión](DEVELOPMENT_PROGRESS.md#segunda-revisión-de-los-quince-sistemas) sobre `f8482cd` pasó 57/57 en 200,75 s en Windows x64 LLVM-MinGW Release con tres procesos y navegador activado. La matriz histórica se ejecutó además de la suite normal. Para repetir cada variante, consultar los [argumentos y el alcance del informe](COMPATIBILITY_MATRIX.md#evidencia-reproducible-por-tipo-de-cruce). Los resultados de MSVC, Linux y los proveedores externos se consultan en los trabajos de Actions correspondientes al commit publicado.

Entrada `e315801` con Windows x64, LLVM-MinGW Release, CMake 4.5.1, Python 3.13, suite de navegador activada y sin sanitizadores. El build incremental estaba al día. CTest con tres procesos completó 57/57 en 188,49 s. Estas pruebas incluyen ventanas locales y Chromium. En el intermediario UDP local con 35 ms por dirección se recibieron 220 datagramas, se descartaron 11 y el RTT mediano de la aplicación fue 102,855 ms. Las tasas de GNS marcaron cero en esta muestra breve. El ensayo de SDK obtuvo medianas de 41,088 y 15,452 ms para tres y un comando, respectivamente, en nueve repeticiones. El ensayo de recibos alcanzó 32 768 filas y 2 392 064 bytes. No son garantías de capacidad pública.

Para repetir, usar el [entorno de desarrollo](DEVELOPMENT.md), compilar con `cmake --build --preset windows-mingw --parallel 4` y ejecutar `ctest --preset windows-mingw -j 3 --output-on-failure` con `VIMP_PANEL_BROWSER_TEST=ON`. Revisar el total y las opciones de CMake. Ejecutar las pruebas dirigidas antes de la suite completa. Contrastar binarios históricos con `python tests/compatibility.py build/windows-mingw/bin --reference dist/windows-x64` y verificar primero la versión de BUILD-INFO.json. Los ensayos WAN requieren un servidor controlado y autorizado. Linux y MSVC se validan por separado en CI.

La [comparación de frecuencias y sesiones](BENCHMARK_RESULTS.md#evolución-1--carga-local-de-56b8372) incluye la medición de diez minutos y los [datos de prueba](validation/evolution-01.json). Los SHA-256 de los ejecutables corresponden a las parejas probadas.

### Resultados locales de 56b8372

La recompilación completó 110 pasos y CTest pasó 57/57 en 179,71 s. Los tres ejecutables GoogleTest informaron 342, 69 y 16 casos, todos superados. Las 11 pruebas de control de bloques también pasaron. El cruce de la candidata 0.1.11 con la distribución Windows 0.1.10 de e91b158 produjo dos snapshots y cierre limpio por pareja en cuatro combinaciones. El caso de pérdida total registró 514,316 ms desde el fin del corte hasta el estado activo de la misma sesión. Se obtuvieron 514,686 ms en la repetición dirigida. Estas muestras no establecen un percentil.

| Retardo por sentido | Objetivo de pérdida | Descartados / recibidos | RTT mediano (ms) | Cambio absoluto medio del RTT (ms) | Subida / bajada reenviada (B/s) |
|---:|---:|---:|---:|---:|---:|
| 0 ms | 0 % | 0 / 227 | 29,53 | 3,39 | 1619 / 3061 |
| 35 ms | 5 % | 11 / 224 | 104,18 | 16,33 | 1345 / 2587 |
| 70 ms | 10 % | 23 / 230 | 164,64 | 9,71 | 1369 / 2457 |

[Intermediario UDP](NETWORKING.md#heartbeat-observations) con cuatro respuestas nuevas por perfil y cargas concurrentes de laboratorio. El RTT a 35 ms subió 1,32 ms frente a la muestra de entrada. No se deduce una tendencia de una muestra por condición. En otro ensayo, cuatro clientes móviles completaron 60 s con retardo de 35 ms y corte de 150 ms. Cada uno recibió 59 Pong, con RTT p95 entre 124,2 y 125,1 ms. El dedicado registró 0,0156 s de CPU con resolución limitada, 1 386 997 992 ciclos y RSS de 8 257 536 a 9 592 832 bytes. Se necesita más duración para evaluar retención.

## Incremento validado en la rama principal

La compilación local de Windows del commit `78b3d07` completó 12 suites, con 103 casos
nativos de GoogleTest. Se verificó también la conexión entre esa compilación y los
ejecutables de la publicación 0.1.10 en ambos sentidos.

| Área | Prueba con el incremento |
|---|---|
| Lua y recursos | Carga de scripts de servidor, cliente y compartidos con estado separado |
| Puerto | Consulta de baliza de ida y vuelta, comando de inspección y resultado del export del muelle |
| SQLite | Escritura, borrado y lectura después de reiniciar el dedicado. Dos recursos conservan valores distintos para la misma clave |
| Launcher de Windows | Búsqueda, selección, conexión privada, favoritos e historial recuperados al reiniciar |
| 500 bots | 500 sesiones mantenidas durante 30 segundos en Windows local y cierre ordenado. Mediana RTT de 9,96 ms y percentil 95 de 10,12 ms |

La prueba de 500 bots cubre sesiones y heartbeats en loopback. El resto de esta página
conserva la evidencia de la Alpha 0.1.10 publicada.
[Pruebas automatizadas del incremento](https://github.com/ROCLIC/VIMP/actions/runs/49153703577).

Fecha de ejecución **13 de diciembre de 2026** en Windows 10 Pro x64.
Compilación Release con LLVM-MinGW UCRT x64 release 20261202 / Clang 23.1.7 y CMake 4.5.1.
Dependencias instaladas y comprobadas mediante el manifest y baseline fijado de vcpkg.

## Resultado ejecutado

```text
vimp-tests       Passed
vimp-cli-smoke   Passed
vimp-sdk-smoke   Passed
vimp-resource-profile-smoke Passed
vimp-load-smoke  Passed
vimp-directory-smoke Passed
vimp-panel-smoke Passed
vimp-managed-smoke Passed
vimp-invite-smoke Passed
vimp-launcher-smoke Passed
100% tests passed, 0 tests failed out of 10
```

`vimp-tests` contiene **98 casos de GoogleTest**, con 0 fallos y 0 errores.
`vimp-cli-smoke` añade una prueba con procesos independientes. La última ejecución completa
local duró 55,08 segundos según CTest. El código se compiló con `-Wall -Wextra -Wpedantic
-Wconversion`. La compilación final terminó sin advertencias del proyecto.
La prueba interactiva del servidor y dos clientes también pasó desde una instalación de Windows
en un directorio vacío.

El acceso directo `Start-Puerto.cmd` inició el puerto desde una instalación de Windows con
espacios en la ruta. Dos clientes recibieron las cuatro entidades, observaron el desplazamiento
de la baliza alrededor de la altura configurada y cerraron la sesión correctamente. Ubuntu
también ejecutó la prueba con una altura distinta al valor predeterminado desde el directorio
instalado por el empaquetador.

## Cobertura comprobada

| Área | Evidencia |
|---|---|
| Núcleo | Inicialización, doble inicialización rechazada, ejecución de ticks, cierre idempotente y tick rate inválido |
| Configuración | Archivo de ejemplo y valores por defecto, tipos/rangos inválidos, duplicados, claves desconocidas, tamaño máximo y archivo inexistente |
| Direcciones | IPv4 canónica válida y rechazo de formatos no admitidos |
| Adaptador | Estado inicial, lectura, actualización, eventos, entidad inexistente y posición no finita |
| Tráfico | Cuotas de mensajes y bytes, y renovación de ventana |
| Serialización | Round-trip de los seis mensajes y bytes de referencia de PING |
| Parser | Todos los prefijos truncados de WELCOME, cabeceras corruptas, campos inválidos, strings, bytes extra y tamaño máximo |
| Entradas aleatorias | 10 000 buffers reproducibles de hasta 299 bytes; prueba básica, no campaña de fuzzing |
| Una conexión | Transporte real por loopback y handshake completo |
| Dos conexiones | Conexiones simultáneas e identificadores distintos |
| IDs | Identificador no reutilizado tras desconectar y conectar otro cliente |
| Ping/pong | Respuestas en ambos sentidos y medición de RTT |
| Desconexión | Solicitud reconocida, liberación de plaza y fallo explícito si falta reconocimiento |
| Capacidad | Rechazo con una sesión activa y también con una conexión pendiente |
| Timeouts | Conexión sin saludo y sesión silenciosa |
| Paquetes de red | Paquete malformado, sesión incorrecta, mensaje antes del saludo, saludo no fiable y saludo duplicado |
| Límites de red | Cierre por cuota de mensajes y, de forma independiente, por cuota de bytes |
| Cierre del servidor | Cliente recibe cierre ordenado, se liberan conexiones y se puede volver a escuchar en el puerto |
| Ejecutables | Servidor + dos clientes, control de rumbo, parada visible para el observador, RTT, desconexiones y cierre |
| Capacidades | Negociación, bits opcionales desconocidos, rechazo de requisitos incompatibles antes de asignar sesión y cierre mínimo por transporte |
| Reconexión | Mismo objeto tras cierre y fallo, sesión nueva y reinicio de errores, capacidades y métricas |
| Historial RTT | Respuestas retrasadas y reordenadas aceptadas una sola vez; muestras caducadas o sobrescritas rechazadas |
| Red con demora | Demora GNS de 80 ms por envío; RTT medido y conexión activa al cruzar varios intervalos de heartbeat |
| Pérdida de paquetes | GNS descarta el 100 % de envíos tras el handshake; timeout de aplicación y liberación de sesión |
| Compatibilidad | Rechazo explícito del protocolo 1 por el protocolo 2 |
| Snapshots | Serialización de coordenadas con signo, límites del formato, IDs duplicados y truncamiento |
| Captura de mundo | Cuantización, orden estable y rechazo del estado fuera de límites |
| Aplicación de estado | Reemplazo completo, recuperación tras pérdida y descarte de secuencias antiguas |
| Autoridad | Dos clientes reciben la misma posición actualizada. El servidor rechaza posiciones enviadas por un cliente |
| Protocolo 2 entre versiones | Un ejecutable 0.0.2 y uno 0.0.3 completaron conexión, RTT y cierre en ambos sentidos |
| Entidades EnTT | Capacidad, altas, bajas, reutilización de ranura e invalidación de referencias tras reinicio |
| Ciclo de vida por red | Recepción de un alta, eliminación y sustitución posterior con un ID nuevo |
| Interpolación | Promedio entre dos estados, límites de altas y bajas, caducidad y orden de llegada |
| Predicción | Corrección autoritativa, reaplicación de entradas, límite de la cola y convergencia |
| Control de jugador | El propietario mueve su entidad y el observador recibe su posición confirmada |
| Vehículos y objetos | Catálogo validado, control exclusivo, liberación de la conducción y posición conservada |
| Lua | Creación y limpieza de objetos, API acotada, corte de bucles y cuota de memoria |
| Recursos | Orden de dependencias, ciclos, reversión al fallar la carga y continuidad de recursos independientes |
| SDK | Crea y carga un recurso, conserva uno existente y devuelve un error si falla un tick |
| Carga en loopback | 16 sesiones simultáneas, ocho entidades de jugador en movimiento y cierre ordenado |
| Carga local ampliada | 32 sesiones simultáneas en Windows, 16 jugadores en movimiento y desconexión limpia en todos los clientes. Cada sesión duró 5,5 segundos |
| Launcher de Windows | Rechaza un puerto inválido, abre el cliente del paquete y recupera el botón al cerrar la sesión |
| Directorio | Autentica anuncios, muestra un servidor con un jugador activo y borra su presencia al cerrar |
| Selección desde el launcher | Filtra un directorio activo por nombre o dirección, conserva la selección tras filtrar y volver a consultar y conecta al servidor anunciado |
| Panel | Autenticación de operadores, comprobación de origen y CSRF, alta, retirada y revocación de sesiones |
| Invitaciones | Rechaza una invitación ausente, vencida, reutilizada, de otro arranque o de otro nombre. El launcher conecta al servidor privado |
| Operación | Arranque, conexión al mundo vacío, reinicio, diagnóstico de configuración inválida, recuperación y cierre |
| Directorio administrado | Edición, visibilidad, renovación de tokens, actividad y migración de registros existentes |
| Mundo ampliado | Hasta 64 entidades por UDP mientras un cliente con el formato anterior recibe 11 |
| Fragmentos | Orden de llegada, pérdidas, duplicados, IDs repetidos y recuperación con la siguiente secuencia |
| Compatibilidad pública | Los ejecutables 0.1.3 y 0.1.4 completaron conexión, RTT, recepción de snapshots y cierre en ambos sentidos |
| Compatibilidad del mundo fragmentado | Los ejecutables 0.1.6 y 0.1.7 completaron conexión, RTT, snapshots y cierre en ambos sentidos |
| Compatibilidad 0.1.7 y 0.1.8 | Los ejecutables Windows se conectaron en ambos sentidos con RTT, estado del mundo y cierre correcto |
| Compatibilidad 0.1.8 y 0.1.9 | Los ejecutables Windows se conectaron en ambos sentidos con RTT, estado del mundo y cierre correcto |
| Compatibilidad 0.1.9 y 0.1.10 | Los ejecutables Windows se conectaron en ambos sentidos con RTT, estado del mundo y cierre correcto |
| Escenario del puerto | Orden de dependencias, baliza configurable, marcador de atraque visible desde el cliente y desconexión limpia |
| API Lua de sesiones | Lectura por índice, cambios con el mismo número de jugadores, entradas y salidas en orden y registro con cuota por VM |
| Mensajes entre recursos Lua | Valores tipados, destino limitado a dependencias directas, entrega diferida y cola acotada |
| Opciones por recurso | Tipos, claves duplicadas, límites del JSON y aislamiento entre recursos |
| Temporizadores Lua | Cancelación, reprogramación, límite de pendientes y reparto de vencimientos entre ticks |
| Mundo inmóvil | Un cliente con la capacidad nueva recibe de 1 a 3 estados mientras uno anterior recibe diez. Ambos reciben el cambio posterior en el mismo ciclo |
| Primer estado y recuperación | Un cliente que entra más tarde recibe el mundo vacío antes del próximo reenvío general. El estado completo se recupera después de perder el primer envío de un cambio |
| Serialización compartida | Se comparan los bytes de un fragmento preparado con la codificación normal para tres IDs de sesión distintos |
| Movimiento tras una pausa | La interpolación conserva la posición durante la pausa y limita la transición a 150 ms |
| Autoría de código | La CI verifica las marcas ROCLIC. En una copia de prueba, el verificador rechazó la ausencia de la marca intermedia |

## Medición de tráfico con el mundo quieto

En Windows y por loopback, el servidor 0.1.7 mantuvo 32 entidades inmóviles en dos
sesiones separadas de seis segundos, con un observador a la vez y `snapshotRateHz` en 10.
Se midieron los bytes VIMP de los fragmentos encolados. La cifra excluye cabeceras de
transporte, heartbeat y otros mensajes.

| Cliente | Estados | Fragmentos | Bytes de sincronización |
|---|---:|---:|---:|
| 0.1.6 | 51 | 204 | 40 596 |
| 0.1.7 | 11 | 44 | 8 756 |

La reducción observada fue del **78,4 %** en ese escenario. El tráfico con entidades en
movimiento depende de la frecuencia de cambios y de la configuración del servidor.

## Evidencia guardada

En `docs/validation/windows-x64/` se conservan copias de los resultados de la ejecución local:

- `test-results.xml`: resultados de GoogleTest, con rutas de fuente relativas al proyecto.
- `cli-smoke.json`: stdout real del servidor y los dos clientes, puerto y sesiones.
- `ctest-output.txt`: registro de CTest de la compilación final.
- `compatibility-0.0.2.json`: registros de los dos cruces con los ejecutables de la prerelease anterior.

Los timestamps son los generados por el entorno de prueba; las rutas locales se normalizaron
al directorio del proyecto para conservar evidencia portable.
Los IDs y puertos son los observados durante esa ejecución; no son valores fijos esperados
para un servidor posterior.

Los directorios `docs/validation/windows-msvc/` y `docs/validation/linux/` contienen los
mismos tipos de informe descargados de los artifacts de CI. `docs/validation/ci-summary.json`
conserva commit, ejecución, jobs, timestamps y artifacts asociados.

## Validación de Windows/MSVC y Linux/GCC

El commit de código `e91b158` corresponde a la ejecución de CI enlazada abajo. Ambos
entornos incluyen arranque supervisado y recuperación.
La prueba del launcher se ejecuta en Windows. El paquete de Linux también ejecuta desde el
árbol instalado el servidor, dos clientes, la supervisión desde el panel, el SDK y el puerto.
La ejecución nativa con AddressSanitizer y UndefinedBehaviorSanitizer guarda sus resultados
en `docs/validation/linux-sanitizers/test-results.xml`.
[Ejecución 49148896332](https://github.com/ROCLIC/VIMP/actions/runs/49148896332).

La prueba manual del panel usó una cuenta y una base de datos desechables en loopback.
Se comprobó el acceso en el navegador, el registro desde el formulario y el cierre de sesión.
La revisión de operaciones confirmó desde el navegador el arranque, la parada, el reinicio,
la búsqueda y el cambio de visibilidad de una entrada mientras el proceso seguía activo.

| Entorno | Compilación | GoogleTest | Servidor y dos clientes en procesos separados |
|---|---|---|---|
| Windows 10 x64 / LLVM-MinGW, local | Correcta, Release | 98/98 | Correcto, con un objeto creado por un recurso |
| Windows Server 2022 x64 / MSVC, CI | Correcta, Release | 98/98 | Correcto, con un objeto creado por un recurso |
| Ubuntu 24.04 x64 / GCC 14, CI | Correcta, Release | 98/98 | Correcto, con un objeto creado por un recurso |

El servidor se ejecutó con conexiones reales en Windows y Linux. El cliente principal es
Windows; también se compila un cliente de pruebas en Linux para comprobar allí el servidor.

Se comprobó además que el agente y el directorio se comunican por HTTPS con un certificado
de prueba confiado explícitamente por el cliente de prueba. El mismo cliente rechazó el
certificado cuando se usó el almacén de confianza predeterminado.

## Incidencias resueltas en 0.0.2

La primera ejecución remota del commit `2140f3b` compiló Linux/GCC y pasó 31/32 casos y la
prueba de procesos. El caso restante suponía reapertura inmediata del puerto, pero GNS
destruye el socket UDP de forma diferida en su hilo de transporte. La prueba ahora exige
reapertura dentro de 2,5 segundos y sigue fallando si el puerto no se libera. Esta corrección
pasó nuevamente los 32 casos y la prueba de procesos en Windows. Después se añadieron las
capacidades y sesiones de 0.0.2, elevando el total local a 43 casos y una prueba de procesos.
Las pruebas del protocolo 2 pasaron posteriormente en ambos entornos de CI.

La ejecución original de Windows/MSVC compiló el código de VIMP, pero falló al enlazar GNS:
su receta no pasaba `Protobuf_USE_STATIC_LIBS=ON` y buscaba importaciones DLL de Protobuf
frente a bibliotecas estáticas. Se añadió una revisión local de esa receta, sin cambiar
fuentes ni versión de GNS. La reconstrucción local de la dependencia y las 43 pruebas más
la prueba de procesos pasaron. La ejecución indicada arriba comprobó después el enlace
estático con MSVC y pasó sus 43 casos y su prueba de procesos.

La validación 0.0.2 se concentró en conexiones de loopback y en fallos de transporte acotados.
La capacidad de jugadores se documenta para los escenarios cubiertos por las pruebas de cada Alpha.

## Pruebas defensivas del bloque 4

Las pruebas se ejecutan con binarios propios de VIMP, el adaptador simulado, servicios y clientes en loopback, bases de prueba y credenciales efímeras. `vimp-panel-smoke`, `vimp-invite-smoke`, `vimp-managed-smoke` y `vimp-directory-smoke` arrancan instancias temporales. `vimp-roleplay-smoke` comprueba operaciones de anfitrión. Los ensayos de mensajes generados se limitan a funciones locales en memoria y a las reglas del formato. No se envían entradas generadas a servicios desplegados. Los resultados miden el cumplimiento de los contratos ejercitados.

### Generación reproducible en memoria

Filtra en GoogleTest `Config.Generated*` de vimp-tests, `Protocol.Generated*:WorldAssembly.Generated*:Protocol.RandomInputsStayBounded` de vimp-protocol-tests y `StorageCodec.*` de vimp-storage-tests. Las semillas 18024 a 18027 generan configuraciones, contenidos de eventos, órdenes de entrega y valores persistidos. Se comprueba la salida prevista por clase de entrada. El recuento de clases no es cobertura de código ni una evaluación exhaustiva.

## Repetición completa del bloque 4

La referencia de código es [b6599c0](https://github.com/ROCLIC/VIMP/commit/b6599c03fe6e78c2722e02e8b729b4230bcb97b1). Se utilizó Windows x64, Release y LLVM-MinGW. Configura las dependencias del preset y el navegador de pruebas antes de iniciar la batería.

```powershell
cmake --build --preset windows-mingw --parallel 4
ctest --preset windows-mingw --output-on-failure --output-junit block04-final.xml
python -m unittest discover -s tests -p block_gate_test.py
python scripts/check_source_marks.py
python scripts/check_blocks.py
```

La [tabla de ejecución](validation/block04-windows.json) resume CTest y los XML nativos sin rutas locales ni registros de sesión. El [inventario](validation/block04-inventory.json) cubre el código aprobado desde el cierre de la etapa anterior, sus commits, archivos, hashes y bibliotecas importadas en Windows. Para cotejar las importaciones se utilizó `llvm-readobj --coff-imports`. En una instalación temporal aparte se comprobaron el arranque del cliente y del dedicado con `--version`, `tests/launcher_smoke.py` y `tests/directory_contract.py` contra los componentes instalados.

### Rendimiento en la revisión de cierre

Los [resultados completos](validation/block04-performance.json) contienen las muestras por escenario. Para el launcher usa como primer argumento un launcher de VIMP compilado por separado en la revisión `6d352f2`. Las dos versiones se midieron en el mismo equipo. El directorio del ensayo de interfaz es local y contiene 500 anuncios sintéticos. La prueba de capacidad del servicio usa un catálogo SQLite temporal con 500 registros. Las pruebas de carga de juego son independientes y emplean bots de VIMP en loopback.

```powershell
$bin = "build/windows-mingw/bin"
$base = @("--server", "$bin/vimp-server.exe", "--bots-tool", "$bin/vimp-load-bots.exe", "--config", "configs/server.json", "--bots", "500", "--disconnect", "paced", "--storage-load")
1..3 | ForEach-Object { python tests/load_dedicated.py @base --hold-ms 3000 }
python tests/load_dedicated.py @base --hold-ms 30000 --world demo --publish-status
1..5 | ForEach-Object { python tests/directory_capacity.py --services services }
python tests/launcher_profile.py "ruta/al/launcher-6d352f2.exe" "$bin/vimp-launcher.exe"
```

| Medición | Resultado y alcance |
|---|---|
| Tres rondas de 3 s en mundo vacío | 600 ticks y 1.147 escrituras. Máximo de trabajo de 12,0695 ms, sin vencimientos. Se verificó la integridad de SQLite en cada ronda. |
| Una ronda de 30 s con mundo de demostración y publicación de estado | 500 salidas confirmadas, 1.008 ticks, 1.999 escrituras y 32 publicaciones. Trabajo p99 de 2,5892 ms y máximo de 3,6038 ms a 30 Hz. RTT p95 de 30,026 ms, sin vencimientos de tick. |
| Cinco tandas del directorio | Cada tanda incluyó 80 páginas HTTP y 20 anuncios con cuatro trabajadores. Sin errores ni saturación. Mediana de los cinco p95 de 64,543 ms. La primera tanda tuvo un p95 de 285,002 ms y un máximo de 1.987,863 ms. En las otras cuatro el máximo quedó entre 65,282 y 80,288 ms. No se aisló la causa de ese pico. |
| Cinco pares del launcher | La mediana de disponibilidad del catálogo pasó de 206,18 a 27,83 ms. El arranque pasó de 29,58 a 39,18 ms, la mediana del p95 del filtro de 1,57 a 3,39 ms y la memoria residente mediana de 10,67 a 12,26 MiB. Se contabiliza el coste de las funciones incorporadas desde la referencia. |

Las pruebas acotan comportamiento y coste de estas versiones. No predicen la capacidad con latencia de Internet, sesiones de larga duración ni integración con un juego comercial.

## Harbor durante dos horas

~~~powershell
python -B tests/dedicated_soak.py --bin build/windows-mingw/bin --endurance --out build/harbor-2h.json
~~~

Un proceso dedicado en loopback, 48 rondas, 128 clientes, 150 segundos por ronda, 30 Hz y 10 snapshots/s. Se exigen 6.144 cierres limpios, 128 muestras finales por ronda, p95 inferior a 100 ms en cada ronda, crecimiento residente tras desconectar inferior a 32 MiB entre primera y última, cobertura de al menos 216.000 ticks y menos del 0,1 % fuera de plazo. Los dos recursos de Harbor deben seguir activos y alcanzar al menos 216.000 ticks. Las esperas entre rondas se suman a los 7.200 segundos de actividad.

La salida estándar contiene una línea JSON por ronda completada. Se puede redirigir a un archivo nuevo para conservar el avance. No encadenar procesos ni interpretar esas líneas como un informe final. El presupuesto se evalúa después de guardar el informe completo y el comando falla si no se cumple. El modo breve --harbor-budget conserva sus seis rondas.
