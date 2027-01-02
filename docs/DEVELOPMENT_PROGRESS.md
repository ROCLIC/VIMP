# Progreso de ingeniería de VIMP

## Sistema 01. Recuperación de las mediciones

Con perfilado de ticks y recursos, el dedicado emite cada cinco segundos un resumen acumulado con los mismos campos lifetime que el informe final. El monitor de Harbor lee solo las nuevas líneas completas y escribe `informe.partial.json` junto a `informe.json`. Publica mediante archivo temporal en el mismo directorio, vaciado, fsync y reemplazo atómico. También actualiza las rondas al cerrarlas. Se requiere un nombre nuevo por ensayo. Nunca se reanuda el contador de una sesión anterior.

El informe parcial conserva los dos picos, fases, memoria, CPU, recursos y rondas terminadas. Las muestras tienen distinta cadencia. Los cinco segundos son nominales, no un límite garantizado bajo bloqueo. El parcial siempre indica final_verified=false. No acredita cierre ni continuidad después de reiniciar. Un apagado abrupto del dedicado aislado con ocho bots dejó 301 ticks recuperables con ambos recursos. En cierre normal con dos rondas se conservaron 453 ticks en el parcial y 586 en el informe final. El ensayo original de 45 rondas permanece intacto.

## Sistema 01. Seguimiento sin reinicio

Con el ensayo de doce horas en curso, ejecutar `python -B tests/dedicated_soak.py progress ruta/al/run.log`. Abre el registro en modo lectura y comprueba solo las filas terminadas. Reutiliza los mismos controles de orden, sesiones, latencia, memoria y CPU que la revisión final. La salida no indica si sigue vivo el proceso. Incluso con 96 rondas, `final_verified` queda en falso hasta que se compruebe por separado el informe de cierre. La herramienta de seguimiento no inicia ni detiene procesos de VIMP.

## Sistema 01. Planificador y presupuesto de doce horas

El registro de seis horas no identifica el tick del mayor retraso. Con 193,679934 ms de retraso final, un periodo de 33,333333 ms y trabajo global acotado por 21,5117 ms, el inicio se demoró al menos 205,501567 ms. No se conoce la causa exacta. En Windows Core usa un temporizador de alta resolución por ejecución cuando está disponible. Si falla se conserva sleep_until, sin espera activa ni modificar la prioridad o la resolución global. El resto de plataformas conserva sleep_until. Se mantienen el reloj monotónico, el plazo y la contabilidad de retrasos.

Comparativa local Windows Release de dos rondas de 25 s con 128 clientes y perfilado. Inicio p95 de 1,877462 a 0,497433 ms, máximo de 4,366275 a 28,854634 ms, CPU acumulada de 0,141 a 0,406 s. Una pareja de ensayos no demuestra una mejora de los extremos.

Ejecutar `python -B tests/dedicated_soak.py --bin build/windows-mingw/bin --core-twelve-hours --out informe-nuevo.json`. Se fijan antes del ensayo 96 rondas de 450 s, 128 clientes, 12.288 cierres y al menos 1.296.000 ticks de servidor y de cada recurso. Se conservan los controles de seis horas y se exige finish_peak y retraso final menor de 100 ms. El informe se guarda incluso si el presupuesto falla.

## Sistema 01. Resultado de seis horas y retraso de entrega

El [ensayo de seis horas](BENCHMARK_RESULTS.md#core-01-seis-horas-de-harbor) supera su presupuesto. Se incorporó después `lifetime.finish_peak`, que conserva el primer tick de mayor retraso al terminar, con frecuencia, demora al iniciar, trabajo y retraso final. Se calcula sobre toda la sesión en memoria constante. El analizador acepta informes anteriores y, en el nuevo campo, exige coherencia entre periodo, demora inicial, trabajo y vencimiento. Sin retrasos se elige el primer tick. En dos rondas locales cortas, 857 ticks sin retrasos, se distinguió el primer tick del mayor trabajo (441). No se reconstruye el retraso del informe antiguo. Pendiente repetir con el perfil ampliado en la siguiente carga.

## Sistema 01. Presupuesto de seis horas y cierre

Ejecutar `python -B tests/dedicated_soak.py --bin build/windows-mingw/bin --core-six-hours --out informe-nuevo.json`. Se conservan las cargas anteriores. El nuevo perfil exige 48 rondas de 450 s en loopback con 128 sesiones por ronda, 648.000 ticks de servidor y por recurso, 6.144 cierres, RTT p95 por ronda inferior a 100 ms, crecimiento tras vaciado inferior a 32 MiB, menos del 0,1 % de entregas tardías y menos de 500 ms de trabajo y retraso máximos. Antes del ensayo se fijaron dos controles locales extra. En cada ronda se exige menos del 1 % de un núcleo en promedio (incremento de CPU acumulada dividido por tiempo transcurrido, incluidas transiciones) y RSS muestreado y tras vaciado inferiores a 64 MiB. Las muestras no capturan necesariamente todos los picos. Un informe de dos horas no acredita este perfil.

El nuevo constructor de SupervisorLease acepta una consulta cooperativa con std::stop_token. La comprobación inicial es síncrona. Las posteriores reciben el token del trabajador. La ruta original sigue disponible y no se atribuye cancelación a llamadas de sistema bloqueantes. Se evita iniciar una nueva consulta tras el vencimiento. Las pruebas de Core pasaron 17/17 en Windows. En 100 repeticiones se verificó el cierre cooperativo y el vaciado ordenado de 130 mensajes con una cola limitada a ocho entradas y destino retenido. El productor espera mientras la cola está llena. Estos ensayos no demuestran funcionamiento indefinido con un destino bloqueado.

## Sistema 01. Cierre de la comparativa de supervisor

[Antes y después](BENCHMARK_RESULTS.md#core-01-y-supervisor). c8bf1cf superó 61/61 pruebas locales y los cuatro flujos de CI tras repetir una tarea cancelada. Se conserva el 7/10. Para el siguiente control de Core se requieren ensayos de duración creciente con presupuesto previo de CPU, RSS, tiempos y errores, incluida recuperación bajo carga representativa. La prueba independiente de confianza y la aceptación operativa continúan abiertas. No se inicia otro sistema.

## Sistema 01. Supervisor del dedicado

[Harbor con el desglose de Core](validation/harbor-endurance-f29ceb1.json). Windows Release f29ceb1, 48 rondas verificadas contra el registro, 128 clientes, 6.144 cierres, 222.151 ticks. Siete fuera de plazo, uno con exceso de trabajo. En el tick 63.443 la comprobación de parada consumió 112,2925 de 112,4801 ms. Se identifica la ruta de ejecución, no la causa exacta del tiempo de pared ni el origen de picos de otras sesiones.

El dedicado supervisado valida al arrancar y delega la consulta periódica del archivo a un trabajador de Core. El bucle solo lee el vencimiento monotónico atómico. Una lectura lenta no amplía el plazo anterior, y una marca futura aceptada no concede más de 15 segundos por lectura. Los fallos de la consulta provocan parada. Se conserva la comprobación cada 250 ms, sin trabajador adicional para el modo independiente. El cierre solicita la parada del trabajador y espera su salida. Si el sistema operativo no devuelve una lectura de metadatos en curso, la unión del hilo puede demorar el cierre final.

Pruebas de Core 15/15 con lectura retenida y vencimiento, error de lectura y fallo de arranque. Con el ejecutable dedicado real se rechazaron archivo ausente y marcas de -20 y +20 segundos. Al retirar el archivo temporal activo se observó salida limpia en 15 ms en un ensayo, no un límite garantizado. Repetir el presupuesto de Harbor con las mismas 48 rondas y comparar tiempos de parada y trabajo total.

## Sistema 01 exclusivo. Cobertura del tiempo de Core

Base 822308f. Solo se modifica la instrumentación de Core y su consumidor en el dedicado. Se separan el control de parada (`stop_check_ns`, incluida la consulta del supervisor), la decisión de reposo (`idle_check_ns`) y la expiración (`expiry_ns`). La simulación deja de incluir la expiración cuando hay escenario. Se conserva el total de trabajo y se aceptan informes anteriores. Al cambiar el tamaño de TickTiming se deben recompilar los consumidores C++ juntos. No cambia el protocolo de red.

Pruebas iniciales en Windows Release. Core 11/11, consola lenta, perfil fijo, reposo adaptativo y validación de informes correctos. Repetir 48 rondas con el presupuesto publicado de Harbor, calcular el residuo del peor tick y comprobar el cierre. La revisión independiente, la carga de comunidad y la aceptación operativa siguen abiertas. No avanzar al sistema 02.

### Recuperación de Core y contadores de CPU

Reproducción antes del cambio con `Core.RejectsInvalidCpuCountersAndRecoversWithoutFalseSpikes`. El medidor descarta contadores negativos, no finitos y cocientes desbordados. La primera lectura sana recupera la referencia. Una segunda permite medir. Los valores por encima de un núcleo siguen siendo válidos. La suite Core pasó 13/13 en Windows Release.

Con `vimp-tests --gtest_filter=Core.RepeatedSinkFailuresStillFlushAndRecover:Core.CallbackFailuresReleaseTheRunAndKeepCompletedTicks --gtest_repeat=500` pasaron las 500 repeticiones. Se ejercitaron 500.000 ciclos con destino de registro simulado fuera de servicio y 4.000 excepciones controladas en parada, trabajo, reposo y observación, con y sin apagado previo. Se verificaron vaciado, contabilidad y reutilización del bucle. No cubre un disco bloqueado indefinidamente.

## Fases adicionales del peor tick

Tras la [repetición de Harbor](BENCHMARK_RESULTS.md#repetición-de-dos-horas-con-perfilado) se amplió `lifetime.peak` con `admission_ns` (moderación), `maintenance_ns` (panel y persistencia de flota), `reporting_ns` (métricas de recursos) y `status_ns` (recogida y envío al publicador de estado). Los tiempos de pared pueden incluir desalojo del hilo. Se aceptan informes antiguos sin estas cuatro claves. Si se incluye alguna se requieren todas y su suma junto a las fases previas no puede superar el trabajo total.

Verificación posterior e independiente con `--bots 128 --waves 2 --seconds 10 --profile-resources`. Los cuatro campos aparecieron en el pico de 3,6596 ms del tick 429. No se reconstruyen retrospectivamente los datos del ensayo largo.

## Reinicios y consultas del panel

En Windows MSVC, [52895592005](https://github.com/ROCLIC/VIMP/actions/runs/52895592005) mostraba un reinicio programado tras cancelarlo. Reproducido en Chromium reteniendo una respuesta real anterior a la cancelación hasta que el servidor confirma la escritura. El panel descarta la consulta pendiente cuando recibe un estado actualizado tras una escritura de administración. La prueba comprueba la pantalla al liberar la respuesta, antes del siguiente sondeo y sin ampliar tiempos. Antes fallaba con la hora anterior, después pasaron las siete pruebas locales del panel y el supervisor.

## Control de pausas en Harbor

Para las nuevas ejecuciones con `--endurance`, una sola pausa de 500 ms o más en el trabajo de un tick o en el retraso al terminar invalida el ensayo, aunque la tasa global de incumplimientos sea baja. El umbral coincide con el ensayo de consola lenta y se fijó antes de completar la primera ronda. Se exige el desglose del peor tick durante toda la vida del dedicado. Se conserva el informe antes de evaluar el presupuesto. Los informes antiguos sin desglose solo acreditan el contrato anterior.

Reproducir con `python -B tests/dedicated_soak.py --bin build/windows-mingw/bin --endurance --out informe-nuevo.json`. Para comprobar un informe ya generado desde la carpeta tests, usar `python -B -c "import json,sys,dedicated_soak as s; s.check_endurance_stalls(json.load(open(sys.argv[1])))" ruta-del-informe.json`. Los casos de frontera de `vimp-network-evidence` usan datos sintéticos, separados de los informes medidos.

## Consola lenta y continuidad de la flota

Windows x64 LLVM-MinGW Release, basado en 15f84c8. El dedicado usa un trabajador de spdlog durante el perfilado de recursos. La cola FIFO de 1.024 entradas conserva los mensajes y espera si se llena. El hilo de simulación mantiene Lua, entidades y red. El informe JSON se ensambla antes de escribirlo. Sin perfilado se mantiene el destino original. Una salida bloqueada indefinidamente puede detener el productor al saturarse la cola o retrasar el cierre.

CTest 61/61 en 193,50 s con tres trabajos. La prueba `vimp-resource-slow-reader` pausa la lectura tras el primer registro de ocho recursos. En Windows, con pausa de 4,275 s y ejecución de 6,2 s, el servidor anterior tuvo un tick de 1.242,8258 ms (150 ticks, 40 registros). Con la cola fueron 0,0814 ms (186 ticks, 48 registros). Se exige un pico inferior a 500 ms, al menos 165 ticks y cinco muestras crecientes por recurso. Es una reproducción de bloqueo por consola. El ensayo de dos horas escribía en archivo y no permite atribuir su pico histórico a este mecanismo.

### Compatibilidad de ciclo de vida y vehículos

Usar una copia local de la Alpha 0.1.11 (514c99c) en `$alpha`. Se probaron las dos direcciones en loopback. Para el ciclo de vida se cruzaron los servicios de supervisión y los binarios del dedicado. Se verificaron juego privado, recuperación y reinicio controlado. En asientos se verificaron las posiciones del pasajero y del vehículo en movimiento, salida y reentrada. En flota se cambió el servidor entre arranques tras interrumpir una escritura SQLite. Se recuperaron las posiciones de dos vehículos y se comprobaron pintura, piezas e integridad. El adaptador sigue siendo simulado.

~~~powershell
$dev = (Resolve-Path .).Path
foreach ($src in @($dev, $alpha)) {
    $dst = if ($src -eq $dev) { $alpha } else { $dev }
    $a = if ($src -eq $dev) { "$dev/build/windows-mingw/bin" } else { "$alpha/bin" }
    $b = if ($dst -eq $dev) { "$dev/build/windows-mingw/bin" } else { "$alpha/bin" }
    python -B tests/managed_smoke.py --services "$src/services" --bin-dir $b --config configs/server.json
    python -B tests/vehicle_seating_smoke.py --bin-dir $a --client-bin-dir $b --config configs/server.json
    python -B tests/vehicle_fleet_smoke.py --bin-dir $a --restart-bin-dir $b --config configs/server.json
}
~~~

## Panel entre distribuciones

Chromium en Windows x64. Define `$browser` con la ruta del navegador, `$alpha` con la carpeta instalada de 514c99c y `$bin` con los binarios actuales.

~~~powershell
python -B tests/panel_browser.py --bin-dir "$alpha/bin" --services services --browser $browser
python -B tests/panel_browser.py --bin-dir $bin --services "$alpha/services" --browser $browser
~~~

Ambos recorridos pasaron. El primer intento con el panel antiguo esperaba el campo de región. Solo para la plantilla externa identificada por SHA-256 de 514c99c se comprueba el nombre guardado y la ausencia de los cuatro campos posteriores. El panel actual conserva todas las comprobaciones de metadatos y visibilidad. Los ensayos usan procesos locales y datos temporales.

## Perfiles, directorio y cuentas entre distribuciones

Ensayos en Windows x64 con datos temporales, desarrollo 3166e32, Alpha 0.1.11 (514c99c) y vista previa 0.1.11 (f6d5885). Usa paquetes locales de confianza extraídos y asigna a `$alpha` y `$preview` sus directorios raíz.

~~~powershell
$bin = (Resolve-Path build/windows-mingw/bin).Path
python -B tests/launcher_smoke.py --bin-dir $bin --config configs/server.json --services services --reference-bin-dir "$preview/bin"
python -B tests/directory_handoff.py cross "$alpha/services"
python -B tests/launcher_account.py --bin-dir $bin --services "$alpha/services"
python -B tests/launcher_account.py --bin-dir "$alpha/bin" --services services --installed-sdk
python -B tests/launcher_account.py --bin-dir "$preview/bin" --services services --installed-sdk
~~~

- Launcher. El actual guarda un favorito, el historial y tres reintentos. La vista previa reconoce los datos, cambia los reintentos a dos y cierra. El actual lee dos y vuelve a guardar tres. Se compara el perfil JSON completo y se comprueba que no persista la invitación.
- Directorio. En procesos Python aislados, las dos direcciones de recuperación preservaron 64 registros, visibilidad, perfil, rol y bloqueo. Se excluyeron escrituras pendientes. Los 64 quedaron fuera de línea, las sesiones y concesiones anteriores se invalidaron y se reactivó solo un servidor por sentido. Se usa la Alpha porque el código del directorio de la vista previa coincide con el actual.
- Cuentas. Pasaron las tres combinaciones de servicio y launcher con cuentas sintéticas, credenciales incorrectas, perfiles, acceso privado, cierre de sesión, registro y recuperación. El modo instalado exige que el botón de roleplay local se habilite al iniciar sesión y se deshabilite al salir. El modo sin SDK sigue exigiendo su ausencia.

Son contratos locales entre distribuciones distintas de 0.1.11. No demuestran recuperación de producción ni funcionamiento en dispositivos remotos.

## Interoperabilidad de recursos y Lua

En Windows x64 se cruzaron los binarios de desarrollo y f6d5885 (ambos 0.1.11) en [dos pruebas reproducibles](RESOURCES.md#compatibilidad-entre-distribuciones). Los dos sentidos pasaron instalación, recreación sin red, actualización y reversión. Las cuatro parejas de ejecución Lua con comandos, eventos y estado replicado pasaron. CTest local superó repository-smoke, migrated-resource-smoke, resource-lab y lua-matrix.

Se reprodujo una copia de lanzamiento sin activar tras un error al sustituir active.json. El instalador devuelve al directorio temporal solo la copia de este intento si el estado sigue intacto. Un error comunicado tras la sustitución conserva el lanzamiento activo. No se eliminan versiones previas. La recuperación frente a un corte de alimentación queda sin verificar.

## Diagnósticos del cliente y perfiles incompletos

La prueba de regresión reprodujo un perfil activo de 11 ticks aceptado cuando se solicitaron 12. El SDK rechaza ahora informes incompletos, recursos activos con fallo y recuentos imposibles de muestras de CPU. El [cruce del SDK](SDK.md#comprobación-cruzada) pasó en Windows con f6d5885 y desarrollo, en ambos sentidos y para los dos lados. Se comprobaron ejecución correcta, agotamiento del presupuesto y error de sintaxis. Pasaron los seis ensayos locales de SDK y matriz Lua. Se mantiene la nota de interoperabilidad ya acreditada.

## Memoria durante 100 reinicios de Lua

[Mediciones de Windows](validation/lua-restarts-0caf95e.json) de desarrollo 0caf95e y vista previa f6d5885. Ejecuta `python tests/lua_matrix.py --bin-dir RUTA/bin` en cada distribución. Se toma una muestra tras cada reinicio confirmado por el panel. El consumo Lua observado de base (36.330 bytes) y leaf (34.145 bytes) fue constante en las dos series. El RSS del servidor completo varió entre primera y última muestra en +76 KiB y +44 KiB, respectivamente. No mide exclusivamente memoria nativa de Lua ni demuestra ausencia de fugas.

Se conserva la suma anterior y se verifica cada límite por separado. Un control negativo excede el presupuesto de base en un byte manteniendo la suma bajo el máximo conjunto. Se mantuvieron las pruebas de aislamiento de fallos, eventos y contención SQLite. Esta comparación usa los mismos recursos en dos distribuciones, sin demostrar migración de estado de una a otra.

## Recuperación frente al estado del servidor

`NetworkTest.MixedClientsRecoverAuthoritativePositionsAfterReplacementDuringLoss` pasó cinco veces en Windows LLVM-MinGW Release. En un proceso, dos clientes negocian capacidades distintas (deltas y vistas completas) con el mismo servidor. GameNetworkingSockets simula pérdida total durante 180 ms. Se mueve una entidad, se retira otra y se crea su reemplazo. Se exige que ambos clientes conserven la vista previa durante la pérdida, recuperen los 14 identificadores y sus coordenadas en milímetros y reflejen un movimiento adicional. La referencia procede del adaptador de prueba del servidor. Es un ensayo independiente del de cuatro procesos cliente y no valida WAN. Se conserva la nota de sincronización.

## Convergencia UDP entre procesos

[Resultados de tres repeticiones](validation/udp-convergence-9f69e31.json) con binarios de 9f69e31, Windows LLVM-MinGW Release. Ejecuta `python tests/profile_udp.py --bin-dir build/windows-mingw/bin --convergence`. Un servidor y cuatro clientes independientes se comunican por cuatro relés locales. A los 2 s se ordenan movimientos en cuatro direcciones, se corta el tráfico de 2,75 a 2,90 s y se ordena detenerse a los 3,6 s. Cada sentido añade 35 ms.

En tres sesiones de grupo se perdieron 36 datagramas de subida y 51 de bajada. Cada cliente registró pérdidas en ambos sentidos, un solo handshake y cierre limpio. Las dos últimas vistas completas de cada cliente coincidieron en identificadores, tipos y posiciones a tres decimales. La prueba exige seis vistas completas por cliente y movimiento de las cuatro entidades. Compara clientes entre sí, no el estado interno exacto del servidor ni una red externa. CI incorpora esta prueba junto al ensayo sostenido.

## Recuperación de vistas y comprobación del perfil

`WorldAssembly.RecoversAfterLostBaselineWithMovingAndReplacedEntities` reproduce 60 ciclos en un mismo receptor. Cada ciclo pierde parte de una vista, descarta un delta sin base, recibe fragmentos tardíos y duplicados y recupera una vista completa. Se comparan posiciones, identificadores y tipos tras mover, retirar e incorporar entidades. Se usa el protocolo real en memoria. Queda pendiente comparar los mundos finales entre procesos bajo cortes de red.

[Harbor con el perfilador de 2a32e10](validation/harbor-peak-2a32e10.json). Windows x64 Release LLVM-MinGW, 128 clientes locales, dos rondas de 150 s, 256 cierres limpios y 9.264 ticks sin retrasos. El tick 7.963 duró 7,2945 ms, con 7,245 ms en recepción. No se reprodujo la pausa anterior. Para comprobar el informe usa `python tests/network_evidence.py`. El lector verifica que se conserva el primer máximo y rechaza duraciones no enteras. Las cinco pruebas locales de protocolo, propiedades, evidencias y perfiles pasaron. Las notas no cambian.

## Estabilidad local y diagnóstico del peor tick

[Resultados y límites](BENCHMARK_RESULTS.md#dos-horas-de-harbor). Los dos ensayos originales finalizaron. Se mantienen las 48 rondas y los 60 cortes para regresión sin repetir la carga. El perfilador conserva ahora las fases del pico de trabajo de toda la ejecución. Falta capturar una nueva incidencia para investigar el pico fuera de ventana.

## Exportación de recursos desde SQLite

La prueba del adaptador genera 131 valores para importar y volver a exportar en bases desechables de tres motores en CI. La validación local de Windows pasó almacenamiento, copia y capacidad de recibos (3/3). El procedimiento y sus límites se documentan en [Recursos](RESOURCES.md).

## Diagnósticos del SDK y estabilidad

Se añadió el esquema 1 al informe del laboratorio de recursos sin cambiar los campos existentes. El controlador se probó en ambos sentidos con f6d5885 para tres casos del servidor. La [prueba de dos horas](VALIDATION.md#harbor-durante-dos-horas) usa el mismo servidor durante toda la ejecución. Se comprobaron el rechazo del informe corto y los límites con datos sintéticos, separados de las mediciones. Siete pruebas de SDK, instalación y validación pasaron en Windows.

## Operaciones del panel y persistencia

La revisión e07fa91 pasó los cuatro flujos de CI. Se repitió Harbor con los perfiles activados. Se añadieron [mediciones locales](BENCHMARK_RESULTS.md#servicios-locales-y-launcher) de filtros del launcher, directorio, sesiones y comandos del panel. La publicación del acuse despierta al hilo de archivos. El ensayo de concurrencia conserva el límite de ocho mensajes de registro por segundo y comprueba el orden de todos los comandos. El contrato de persistencia verifica el saldo y el destinatario desde una tercera conexión tras cerrar las dos escritoras. Se repitió 30 veces con SQLite en Windows. La misma prueba se exige en los contratos de PostgreSQL, MySQL y MariaDB en CI.

Los tres trabajos de almacenamiento de 5a3e521 aprobaron 17 pruebas por proveedor, pero el recuento posterior seguía esperando solo los 129 valores originales. La comprobación conserva ese recuento fuera de trade y exige 131 en total, incluidos saldo de origen y un solo destinatario. El archivo restaurado se compara byte a byte con el original.

## Estabilidad y compatibilidad del transporte

La referencia 1907f1e superó el [presupuesto de Harbor](BENCHMARK_RESULTS.md#harbor-y-memoria-en-seis-rondas). El motor ahora distingue compresión negociada, puesta en cola y recepción efectiva. Se verificaron ocho sesiones en [dos matrices](COMPATIBILITY_MATRIX.md#contadores-de-fragmentos) y dos [ensayos con interrupciones](NETWORKING.md#recepción-bajo-interrupción). El trabajo de CI exige recepción comprimida por cliente en la prueba sostenida. Se ampliaron los ensayos del adaptador simulado y de los recursos Lua. Los datos se encuentran en [resultados](BENCHMARK_RESULTS.md#coste-del-adaptador-simulado).

Windows LLVM-MinGW Release completó 59/59 pruebas locales en 549,53 s. Se repitieron los casos específicos de mediciones del adaptador, perfiles Lua y errores de recursos tras ampliarlos. El launcher de Windows convierte de forma explícita al tipo WPARAM el selector de reintentos, validado entre cero y cinco. No se modifica la descarga vigente.

## Control de empaquetado portable

Windows LLVM-MinGW Release, Core 65a6687. La tanda completa previa al registro de preview-contract pasó 57/57 en 630,32 s. Tras registrar la nueva prueba se repitieron las seis de instalación y launcher, 6/6 en 40,87 s. La prueba reproduce huellas de ejecutables ausentes o antiguas, archivos inesperados, colisiones de nombre y fallos simulados de cada etapa sin exportar el asistente. Las tres vistas previas registradas pasaron la lectura de manifiesto. Se ejecutaron dos validaciones completas con el ZIP corregido f6d5885, incluidas sesiones locales, cuentas vinculadas, cierre, 210 archivos y reparación. Ver [procedimiento](LAUNCHER.md#validar-una-vista-previa-antes-de-distribuirla). La descarga existente sigue intacta y no incorpora los cambios posteriores del motor.

## Core y recuperación del registro

Sobre 8613432 se reprodujeron dos fallos por separado. Un callback de registro podía reiniciar el motor dentro de una transición. Un error en la escritura final impedía el vaciado. LifecycleLoggingCannotReenterInitialization comprueba el cierre desde un tick y el cierre directo. RepeatedSinkFailuresStillFlushAndRecover verifica 1.000 ciclos de fallo, rechazo de arranque y recuperación con un destino de prueba en memoria. Core pasó 10/10 pruebas locales en Windows LLVM-MinGW. No acredita durabilidad en disco ni disponibilidad prolongada.

## Launcher portable f6d5885

Windows x64, sin firma de producción. SHA-256 del asistente 852126b449d27ea2b691c328adb44744cc38d75186b650bd36fc05bec6ce944d.
El primer asistente (92501cca) conservaba tres huellas antiguas y bloqueaba Probar Roleplay. Volver a descargar en una carpeta nueva. Ahora build_setup comprueba cada entrada del manifiesto antes de generar el asistente. La prueba negativa reproduce el rechazo. El paquete corregido abre una partida local con el runtime incluido, muestra ping y permite desconectar y desinstalar.
El ensayo de instalación verificó 210 archivos, acceso directo, apertura, rollback, reparación y desinstalación.
Ejecutar tests/launcher_connect.py --bin-dir en ambas carpetas bin. En el paquete, Inicio enfoca Probar Roleplay y se vuelve al directorio desde Favoritos mediante el selector. En desarrollo se conserva Buscar servidores. Ambos recorridos pasaron con servidor local, incluida la salida al cerrar en Observar.

## Launcher · cliente en segundo plano y reparación

Sobre 24cdc03 se reprodujo la recomendación de un instalador retirado en una copia parcial aislada. Ajustes distingue cliente ausente, archivo vacío y presencia tras copiar el cliente. Se corrigieron las indicaciones de reparación. Observar usa CREATE_NO_WINDOW. Caminar y Conducir solicitan el inicio minimizado sin activar la consola. El cierre del launcher en Observar solicita la salida mediante el canal existente. La prueba verifica la desconexión antes de que termine el servidor y conserva los casos de desconexión manual y conexión rápida. Windows LLVM-MinGW Release pasó 4/4 en 24,18 s. La presentación de consolas interactivas depende del anfitrión de terminal de Windows.

## Inicio del launcher y preferencias de reconexión

Base 66e2487. La prueba de Inicio falló al recibir solo Favoritos como nombre del botón. Se añadieron indicadores a las tarjetas de Favoritos y Recientes y se validaron los nombres con Windows UI Automation. El contador se actualiza tras guardar, quitar y reiniciar. No se muestran direcciones en Inicio. En Ajustes, el selector de reintentos públicos conserva el valor entre sesiones. El ensayo local cubre perfil anterior, valores fuera de rango, booleanos, decimales y archivo bloqueado. Se conserva el formato de choices y el valor predeterminado cero. Las cuatro pruebas del launcher pasaron en 17,86 s en Windows LLVM-MinGW Release. Quedan pendientes la distribución firmada y la validación en equipo limpio.

## Laboratorio de escenarios · captura reproducible

En 2497e35 la suite Windows LLVM-MinGW dio 56/57. El primer fotograma de la órbita alternaba entre 3000 mm y 2978 mm en X. Se reprodujo la divergencia al retrasar 8 ms el recurso de fallo mediante una sonda de líneas. Al consumir el turno de 5 ms, el planificador aplazaba la órbita hasta el siguiente turno. El laboratorio consultaba el mundo antes de completar ese trabajo.

La captura ahora comprueba los contadores de los recursos activos y entrega cero tiempo adicional al procesar trabajo diferido de ese paso. El ensayo compara todos los fotogramas con y sin retraso, conserva la comprobación de fallos y exige [2978, 359, 2000] mm en el primer fotograma de la semilla 42. Se mantienen el planificador del servidor y los límites de Lua. Tras recompilar pasaron cuatro repeticiones consecutivas y la suite completa dio 57/57 en 271,56 s con dos procesos.

## Actualizador de Windows · estado local

En 13762e4, --verify-only aceptó 2.75 como serie activa 2. Se exige el tipo entero sin signo antes de convertir y se descarta una versión anterior idéntica a la activa. Se probaron seis estados inválidos en ambos modos, sin peticiones al canal ni modificaciones del archivo. La verificación vuelve a funcionar al restituir el estado original del ensayo. Windows LLVM-MinGW Release pasó 4/4 pruebas del launcher en 19,41 s con claves locales de prueba. La distribución pública y la nota del launcher permanecen sin cambios.

## ScriptGuard · ventana móvil

En la [CI de 0a0fc2f](https://github.com/ROCLIC/VIMP/actions/runs/52360459143) falló el límite de activaciones en Windows. Se reprodujo localmente con una petición a 59,75 s y otra a 60,00 s del reloj monotónico. El contador por minuto fijo admitía ambas con cuota uno. La ventana móvil rechaza la segunda y el intento a 119,50 s y admite a 119,75 s. Solo se controla el reloj del contador. Las solicitudes, el servidor HTTP y la validación de licencias usan la ruta de integración local con claves efímeras. Pasó la integración de ScriptGuard en Windows LLVM-MinGW. La comprobación local de saturación verificó los límites de direcciones e intentos y la liberación a los 60 s.

## Launcher · recuperación del guardado local

En 3a6e027, con el archivo principal bloqueado y un temporal anterior con el mismo identificador de proceso, launcher-smoke reprodujo la desaparición del temporal. El guardado ahora exige creación exclusiva, verifica el tamaño, los bytes escritos y el vaciado de búferes antes del reemplazo. La prueba confirma que se mantienen los bytes originales, el favorito visible y el temporal anterior. Al liberar el bloqueo, el reintento cambia el favorito, conserva el historial y no deja temporales nuevos. Windows LLVM-MinGW Release pasó 4/4 en 18,67 s y 57/57 en la suite completa con dos procesos en 280,87 s. El bloqueo de archivo no reproduce un corte eléctrico. Se mantiene la nota del launcher hasta revisar la distribución.

## Launcher · disponibilidad del destino

En Windows LLVM-MinGW Release, la prueba de ficha falló en a87ef20 al exigir el número de plazas libres. Se unificó el cálculo para la ficha, la habilitación del botón y la sugerencia. La prueba local comprueba dos plazas, aforo completo, una plaza y desaparición tras refrescar. Las cuatro pruebas del launcher pasaron en 19,15 s. La disponibilidad corresponde al último anuncio del directorio. No se reserva una plaza ni se comprueba el destino por Internet. Se mantiene la nota de 4/10 hasta verificar la distribución.

## Launcher · búsqueda con teclado

La prueba de foco falló en ff4e39a antes de añadir F3. En 3f4d885 comprueba foco, selección completa y borrado con Esc sin cambiar el destino manual. Windows LLVM-MinGW Release pasó las cuatro pruebas del launcher en 19,76 s. Se descartó una variante con ayuda emergente tras observar una mediana de carga del catálogo de 41,679 ms frente a 28,778 ms en diez pares. La etiqueta final muestra F3 directamente.

Con tests/launcher_profile.py se hicieron cuatro tandas de cinco pares alternando el orden entre tandas, catálogo local de 500 entradas y perfiles temporales. Medianas de ff4e39a y del candidato en ms, respectivamente. Arranque hasta respuesta del control 82,031 y 81,612. Catálogo 30,291 y 30,971. Mediana de los p95 de filtrado 3,575 y 3,533. Las diferencias pequeñas no prueban una mejora de rendimiento. Pendientes la revisión del instalador, firma y equipo limpio. La nota sigue en 4/10.

## Seguimiento de la medición completa

La [CI de 8d5b63e](VALIDATION.md#segundo-ciclo-de-ci) pasó en Windows MSVC y Ubuntu. El [ensayo del puerto](BENCHMARK_RESULTS.md#evolución-2--seis-rondas-en-el-puerto) mostró que faltaban contadores fuera de la ventana de 8.192 muestras. En `02897e2` se añaden totales y máximos en memoria constante al perfil opcional del servidor. Los modos fijo y adaptativo pasaron 2/2 y la suite Windows LLVM-MinGW pasó 57/57 en 181,23 s. El [informe](validation/evolution-02.json) distingue cada compilación por revisión y huellas. Se repitieron las doce sesiones contra binarios externos, con dos snapshots distintos y cierre normal en cada una.

Al exigir cobertura completa, el lector rechazó un perfil antiguo sin totales y tres variantes con conteo incompleto, máximo inferior al de la ventana o más retrasos que ticks. Sin la opción estricta aceptó el perfil histórico. El ensayo a 240 Hz solo comprueba los contadores más allá de la ventana. Se mantienen las restricciones de despliegue y de integración.

## Segunda revisión de los quince sistemas

Base `0d1b73f`, revisión funcional `f8482cd`. Windows x64, Release LLVM-MinGW, Python 3.13 y navegador activado. [Criterios](QUALITY_SCORECARD.md) · [Matriz reproducible](COMPATIBILITY_MATRIX.md#evidencia-reproducible-por-tipo-de-cruce). Las selecciones de CTest se solapan. El total de la suite se registra por separado.

| Fase | Cambios y resultados dirigidos | Alcance pendiente |
|---|---|---|
| 1 · `ff224cf` | 4/4. Core conserva el conteo si falla el log al inicializar. Cliente y servidor aplican las mismas dependencias entre extensiones. Prueba de subconjuntos y sesiones en ambas direcciones. | Congestión y latencia por Internet con servidor autorizado. El permiso de compresión no prueba que una trama se comprimiera. |
| 2 · `40ee95c` | 6/6. Tras restaurar y reemplazar un objeto, la referencia anterior no puede moverlo ni retirarlo. El receptor pierde un fragmento, acepta la nueva vista en orden inverso e ignora el retrasado. Mundos de 16, 64 y 256 entidades, hasta 64 por vista. Proveedor mínimo con arranque, rechazo de rotación sin movimiento parcial y cierre. | Validación dinámica con muchos clientes, índices tras cambios de posición y conformidad de terceros. |
| 3 · `4fde5ee` y `5295ed6` | 7/7. Cien reinicios del proveedor y su dependiente, 70 475 bytes conjuntos de heap Lua en cada muestra local. Dos agotamientos aislados y dos órdenes con sus eventos locales atendidos por otro recurso. Fallo de sustitución de active.json, verificación de la versión anterior y reintento. El SDK instalado creó una plantilla externa, ejecutó 90 ticks por lado y coincidió con el editor en el diagnóstico de lado incorrecto. | El heap medido excluye memoria nativa. La sustitución fallida cubre un error de E/S, no una pérdida de alimentación. |
| 4 · `c10335d` | 13/13. La actualización interrumpida conserva el archivo de favoritos e historial de un perfil temporal. El cambio de destino exige token nuevo y otro latido. Un fallo del registro de auditoría devuelve 503 sin ordenar el reinicio. | Equipo Windows limpio, revisión del instalador, firma definitiva y verificación externa de identidad. |
| 5 · `d939e79` | 6/6. Dos sesiones pierden acceso al recuperar la cuenta y una tercera de otro titular conserva acceso. En el [archivo experimental](RECEIPT_CAPACITY.md#recuperación-del-lote-experimental), salida abrupta, reintento, conflicto y restauración sin doble cargo. | Faltan el mapeo de los recibos breves a un formato duradero y su validación en los otros proveedores. |
| 6 · `f8482cd` | 4/4 al repetir la selección de Lua, recibos, procedencia y compatibilidad. 12 sesiones en tres matrices de cuatro parejas, con dos snapshots distintos por sesión y cierre correcto. | El ensayo histórico cubre dos versiones y dos compilaciones de la actual. Falta generalizar a otras distribuciones y ensayos largos. |

La primera ampliación de la prueba de eventos falló porque el script de prueba llamó a `assert`, ausente en el entorno Lua restringido. Se comprobó el error en el registro, se mantuvo el aislamiento y se exigieron dos confirmaciones de encolado y dos entregas en el controlador Python. La ejecución del editor instalado necesitó la ruta de Chromium configurada para CTest.

La referencia 0.1.10 se obtuvo tanto de los binarios locales de `e91b158` como de una compilación independiente de esas fuentes con las dependencias actuales. La vista previa `c51638a` anunció la misma versión 0.1.11. El extremo candidato observó máscara 47 y compresión permitida en ambos sentidos con esa vista previa. El SDK instalado tardó 31,030 ms de mediana con tres comandos y 12,329 ms con quickstart en nueve pares. Son mediciones locales de este equipo.

## Evolución de ingeniería · fase 1

Entrada e315801 y revisión de código 56b8372. [Auditoría](MASTER_AUDIT.md#revisión-de-evolución) · [plan](ROADMAP.md#evolución-de-los-quince-sistemas) · [notas](QUALITY_SCORECARD.md) · [mediciones](VALIDATION.md#evolución-de-ingeniería).

Los dos casos de cierre y reentrada y el de repetición de Ping fallaron en la base antes de corregirlos. 7745032 controla las fronteras de ejecución. 6965e35 separa solicitudes de latido y respuestas, mide caudal en el intermediario y registra el tiempo de reanudación. 56b8372 fija los 26 identificadores y comprueba mutaciones sobre ocho tramas. La suite Windows LLVM-MinGW pasó de 57/57 a 57/57 con cinco casos internos nuevos. El cruce con 0.1.10 obtuvo al menos dos snapshots y cierre normal en cada una de las cuatro parejas.

La [primera ejecución de CI](https://github.com/ROCLIC/VIMP/actions/runs/52304254961) se detuvo en ambos sistemas antes de compilar porque G11 aún apuntaba al código anterior. Se reabre G11 para una nueva revisión independiente. Permanecen pendientes WAN autorizada, firma definitiva e integración del juego.

### Validación de la fase 1

La [ejecución de e42d014](https://github.com/ROCLIC/VIMP/actions/runs/52304829222) terminó con éxito en Windows Server 2022 MSVC y Ubuntu 24.04. Ambos ejecutaron compilación, verificación de ScriptGuard, CTest y tráfico sostenido. Linux añadió red aislada, instalación del paquete, AddressSanitizer y UndefinedBehaviorSanitizer en los objetivos nativos seleccionados. También pasaron [almacenamiento](https://github.com/ROCLIC/VIMP/actions/runs/52304829161), [recuperación del directorio](https://github.com/ROCLIC/VIMP/actions/runs/52304829171) y los [diagnósticos nativos de 56b8372](https://github.com/ROCLIC/VIMP/actions/runs/52304254963).

Se conservan [mediciones y limitaciones](BENCHMARK_RESULTS.md#evolución-1--carga-local-de-56b8372) y [evidencia en JSON](validation/evolution-01.json). La prueba local de 600 s completó los diez cortes con cuatro clientes. El contador de tiempo de CPU sin avance impide estimar la utilización del dedicado en esa prueba. La entrega mantiene la configuración de frecuencia y la versión de protocolo. G11 queda pendiente y no se declara aptitud para producción.

## Escala y tiempo de arranque del launcher

Una compilación de laboratorio forzó la escala del contenido a 64, 80, 96, 120, 144 y 192 sobre el mismo escritorio Windows. Con la escala compacta el cálculo anterior restaba demasiado poco para el marco y recortaba el pie. Se usa ahora el marco del sistema para determinar el área disponible y se centra la ventana. Se revisaron 30 vistas y 702 controles visibles contando repeticiones, sin recortes exteriores ni solapes superiores a un píxel entre controles hermanos tras el cambio. La prueba de acceso comprueba también los límites del pie. Quedan por medir pantallas físicas de distinta densidad, cambios de monitor y áreas menores que el mínimo admitido.

Se carga la misma portada en paralelo a la creación de controles cuando el sistema lo permite. La ventana espera al resultado antes de mostrarse. En 16 pares alternos sobre el mismo equipo, el recorrido completo de --vimp-health bajó de 124,44 a 89,75 ms de mediana. El control de búsqueda pasó de 117,69 a 82,70 ms con el catálogo local de 500 entradas. La mediana de filtrado fue 1,16 y 1,15 ms, respectivamente. El tiempo de carga del catálogo subió de 27,50 a 41,36 ms. La memoria residente fue 18,44 y 18,48 MiB. La referencia secuencial se compiló con el ajuste de marco y selectores de laboratorio inactivos, en la misma configuración LLVM-MinGW. Son tiempos en el equipo de desarrollo con otras pruebas en curso. No miden una primera ejecución en una máquina limpia.

## Instaladores de vista previa por revisión

El mismo comando con --preview acepta los ZIP fijados de 51f9ad2 y c51638a. La huella del archivo selecciona el identificador de la cabecera, la carpeta y el acceso directo. El ZIP de la Alpha continúa en un canal independiente. La prueba coteja la identificación del asistente con BUILD-INFO.json antes de pulsar Instalar. Los perfiles de Windows se comparten entre versiones.

## Instalador portátil para la vista previa 51f9ad2

El generador conserva la huella del ZIP público por defecto. El modo explícito de vista previa admite únicamente el ZIP de prueba con la huella fijada en scripts/build_setup.py. Un paquete recompilado puede tener otra huella y requiere una revisión separada. Los ensayos cruzados de los dos paquetes y dos ensayos con un byte alterado fallaron antes de crear el destino, como se esperaba. La comprobación de suma no sustituye una firma del editor.

Para repetir la prueba con el ZIP verificado desde la raíz en Windows, asigna a $zip la ruta del archivo VIMP-0.1.11-windows-x64.zip de la vista previa y usa una carpeta de salida nueva.

~~~powershell
python -B scripts/build_setup.py $zip build/preview-51f9ad2 --preview
python -B tests/setup_windows.py build/preview-51f9ad2/VIMP-Preview-Setup.exe $zip --preview
~~~

El ensayo de vista previa abre el asistente sin argumentos y verifica la carpeta antes de iniciar la instalación. Comprueba los 210 archivos y el acceso, la apertura, la recuperación ante un conflicto, la conservación de cambios y el rechazo de carpetas ajenas. Mantiene testigos del acceso y el marcador de la Alpha portátil en el mismo directorio temporal. Se repite el ensayo de la Alpha con --portable. Las pruebas utilizan un escritorio aislado, sin cambiar el instalador de la web ni acreditar instalación por usuario en una máquina limpia.

## Control de conexión en el launcher

Se extendió el intercambio local de telemetría manteniendo el RTT en la primera palabra. Las fases provienen del estado real del cliente. La solicitud local de desconexión sigue el cierre normal del cliente o la supervisión de la ventana de Roleplay. Las conexiones de consola sin invitación admiten el selector de reintentos del protocolo. El directorio de prueba y los procesos se ejecutaron en la interfaz local. El ensayo de conexión verificó el estado activo, la desconexión registrada por el dedicado antes de detenerlo y la limpieza de los indicadores. Una ejecución que mezcló la prueba del selector nuevo con el binario previo falló al localizarlo. Tras recompilar ambos ejecutables se repitió la prueba sin aumentar tiempos de espera.

## Compatibilidad con el SDK de Windows

La compilación MSVC de la primera interfaz en 3846cf7 falló por el identificador small en la declaración de fuentes. Los encabezados de Windows lo expandían como char. La fuente secundaria ahora usa captionFont.

## Ficha de servidor y enlace para operadores

Se reutiliza el directorio de SQLite sin cambios de esquema. El formulario del panel autenticado admite idioma, región, categoría, etiquetas y visibilidad al registrar y editar. Las API conservan las peticiones anteriores. Se verifica la revisión para evitar sobrescribir cambios de metadatos realizados por otro operador desde la CLI. El panel local predeterminado se abre desde Ajustes. Los destinos alternativos se muestran para revisión y copia. No se reenvían tokens de jugador.

Pasaron las ocho pruebas de directorio y panel, incluida la de navegador con una ficha inicialmente oculta y su posterior edición. Se probó también el rechazo de una revisión obsoleta y de etiquetas repetidas sin cambios parciales. En Windows se comprobó que Intro sobre Favoritos o Revisar instalación no activa la conexión y que los destinos de panel no válidos quedan inhabilitados. Se aclaró que la demo de Luna usa un mundo vacío.

## Launcher de Windows · interfaz y acceso

La presentación Win32 en windows_desktop usa una ilustración original integrada en los recursos del ejecutable, GDI+ para escalarla al inicio y controles nativos para conservar el teclado y UI Automation. La portada se separa de Servidores, Cuenta, Ajustes y Consola. Se reutilizan el protocolo C++23, el cliente, el gestor de procesos, el canal de actualización, el SDK, la persistencia y las sesiones. Los datos de búsqueda se descartan si cambia el origen. Se conservan los accesos privados con invitación y las pruebas locales. La consola F8 admite solo consultas locales y limpieza del registro en memoria.

Se probaron los cuatro recorridos de CTest del launcher en Windows, con inventario de nombres accesibles y navegación por teclado en las cinco vistas, rechazo de órdenes no permitidas, búsqueda por etiquetas y sugerencias sobre respuestas HTTP locales. Se amplió la prueba de foco de la ventana única manteniendo los 21 identificadores del recorrido original.

Al repetir las cuatro pruebas del launcher en 1c9affe se reprodujo una carrera de inicialización. La ventana exponía el botón de entrada local habilitado antes de comprobar la sesión. Se crean deshabilitados los accesos con cuenta y la conexión rápida hasta confirmar sus requisitos. Las comprobaciones de sesión al procesar las acciones se conservan.

## Primer incremento de distribución del launcher para Windows

**Auditoría y reutilización.** El launcher Win32 en C++23 ya permite buscar servidores, usar favoritos, historial, conexión directa, invitaciones locales y la demo. El cliente negocia la sesión con el dedicado mediante el protocolo existente. Los servicios de identidad y directorio, el panel, el SDK y Lua siguen separados del instalador. La ventana de la demo ya usa .NET Framework y WebView2. Se reutiliza el compilador de .NET Framework para el asistente sin añadir dependencias al núcleo ni recompilar el cliente. La Alpha pública de partida es la revisión 514c99c. Se conserva su ZIP íntegro.

**Diseño y contrato.** launcher/setup/Wizard.cs separa la presentación de Installation.cs. Ventana grafito, acento magenta/coral, estado cian, Segoe UI, escala de pantalla, acción primaria, confirmación para retirar archivos y mensajes de error en la misma vista. La ventana principal del launcher conserva su aspecto. Sin argumentos se instala para el usuario. --portable sitúa los archivos y el acceso junto al instalador para probar en una carpeta privada. --verify comprueba el ZIP interno y devuelve 0 si coincide o 2 si falla. El asistente rechaza opciones desconocidas con 1 y otra instancia en la misma sesión con 3.

**Ensayo en Windows x64 para responsables de publicación con autorización.** Desde la raíz, con Python 3 y el compilador de .NET Framework, usa una carpeta de salida nueva.

~~~powershell
python -B scripts/build_setup.py ../VIMP-0.1.11-windows-x64.zip build/setup-0111
python -B tests/setup_windows.py build/setup-0111/VIMP-Setup.exe ../VIMP-0.1.11-windows-x64.zip
~~~

El generador rechazó una entrada distinta antes de crear el destino. En escritorio aislado, la prueba portátil verificó instalación, sumas de 210 archivos, acceso directo, apertura del launcher, reparación, copia anterior, conservación de cambios al desinstalar y rechazo de una carpeta ajena. Un conflicto provocado en el acceso directo comprobó la reversión al instalar y reparar. Tras la revisión se amplió el control a los seis ejecutables y se comprobó que un original de solo lectura impide desinstalar antes de retirar el acceso o cualquier otro original. Este control previo no garantiza una desinstalación atómica ante cambios concurrentes o fallos de disco. La comprobación de apertura desde el asistente no se ejecuta al usar el acceso directo. Quedan fuera del ensayo la carpeta real de Inicio, cortes de corriente, máquinas limpias de otras versiones de Windows y la reputación del editor. La instalación no descarga actualizaciones. SHA-256 comprueba la coincidencia con una referencia, sin acreditar al editor.

**Prioridades siguientes del launcher.**

1. Probar instalación por usuario en máquinas limpias y resolver la custodia de firma antes de habilitar actualizaciones públicas. El canal de prueba Ed25519 de cliente y launcher no firma esta distribución. Quedan pendientes diferenciales, canales adicionales y recuperación ante interrupciones abruptas.
2. Aplicar componentes comunes al explorador, detalles de servidor, perfil, ajustes y diagnóstico. Mostrar progreso y errores derivados de la conexión real. Delimitar los comandos de desarrollo mediante permisos, sin intérprete del sistema.
3. Validar el contrato versionado de identidad y enrolamiento con el portal para servidores propios antes de integrar el acceso web autenticado. Probar roles, revocación, auditoría, copias y gestión de recursos. Presencia, amigos y alojamiento administrado requieren servicios disponibles.
4. Mantener la integración de juego pendiente de documentación y acceso autorizados. Continuar las pruebas con el adaptador simulado.

**Alpha portátil 0.1.11.** La preparación de desarrollo guardaba la ruta de Python del equipo de compilación. El ZIP de Windows resuelve su intérprete privado dentro de la instalación y verifica también el contenido del runtime y los recursos del servidor de prueba. Se conserva la opción de desarrollo. El ensayo de tests/portable_launcher.py extrajo el ZIP en una ruta con espacios y acentos. Con solo directorios de Windows en PATH y rutas externas de Python inválidas, comprobó el rechazo de un script modificado, dos sesiones temporales con ping, los cierres desde la ventana y el launcher y el acceso con cuenta. Este ensayo usa un escritorio aislado de Windows con WebView2 instalado. No acredita todas las imágenes de Windows ni la firma de producción.

La revisión independiente detectó un enlace local ausente en la instalación mínima y una ranura vacía al probar el perfil. Se corrigió el enlace y el dedicado crea a Luna mediante el comando del recurso antes de admitir al visitante. La prueba del segundo ZIP consultó su perfil desde una copia de la base temporal con el servidor instalado y verificó el resultado. El control de enlaces de instalación también pasó. Las compraventas se prueban aparte con dos sesiones.

Para reproducir el empaquetado desde la revisión limpia, compila windows-mingw, ejecuta scripts/package_windows.py con un directorio nuevo y las opciones --webview y --python-zip apuntando a Microsoft.Web.WebView2 1.0.4402.50 y python-3.13.17-embed-amd64.zip. Ejecuta python -B tests/portable_launcher.py con la ruta del ZIP. Se requiere LLVM-MinGW en PATH y el compilador de .NET Framework en el equipo de empaquetado.

**Roleplay desde el launcher de Windows.** Las seis pruebas iniciales de ventana, navegador y launcher pasaron antes del cambio. En el primer ensayo del nuevo flujo, cerrar la ventana antes de terminar la navegación daba un fallo aunque el dedicado hubiera registrado la desconexión. El título ahora distingue la carga de la navegación completada y el cierre voluntario conserva el resultado correcto. Tras la corrección pasaron dos ejecuciones consecutivas de la prueba nativa ampliada y dos de acceso con cuenta. En un escritorio aislado se comprobó la selección explícita, el rechazo de modo incompatible, la configuración de ScriptGuard, un script modificado y un recurso adicional. Se abrió la interfaz tres veces con una cuenta de prueba, se recibió el ping y el servidor registró las desconexiones al cerrar la ventana, la cuenta y el launcher. Se comprobó la retirada de los perfiles temporales en los cierres normales. El [procedimiento local](SDK.md#roleplay-local-en-el-launcher) requiere una instalación de confianza. Siguen pendientes la distribución oficial firmada y las pruebas en equipos separados.

La revisión independiente detectó que la solicitud podía cancelarse durante la inspección del recurso. El supervisor vuelve a comprobar la tubería antes de lanzar el cliente y antes de abrir la ventana. La prueba cierra la tubería durante la preparación y comprueba que ninguno de los ejecutables ausentes llega a invocarse. La duración del dedicado de prueba depende ahora de una señal periódica del proceso de pruebas. El recorrido ampliado pasó en Windows. Un ensayo local adicional comprobó que la invitación estaba ausente de las líneas de órdenes del launcher, el supervisor, el anfitrión y el cliente. Al forzar la salida del launcher aislado terminaron los tres procesos observados.

**Capacidad y recuperación de los recibos.** La prueba aislada [vimp-receipt-capacity](RECEIPT_CAPACITY.md) partió de dos carteras creadas por el dedicado. Verificó la reversión de ambas escrituras ante una operación duplicada, una comunidad desconocida y una cuota agotada. Con páginas de 4096 bytes, el intento de crecer de 32 768 a 65 536 recibos sintéticos falló por el límite global. Se recuperaron las 32 768 filas previas y se cotejaron los saldos, los contadores y la huella de los registros. El ensayo no cambia la base del servidor habitual ni amplía el historial de las cuentas.

**Ventana nativa de recursos en Windows.** Tras comprobar las cuatro pruebas iniciales de interfaz, se añadió al SDK una ventana WinForms con WebView2 y un supervisor del proceso del recurso o del cliente. La nueva prueba local pasó tres veces seguidas con el runtime instalado, en modo oculto y con claves temporales. Comprobó rechazo de un paquete distinto, direcciones no admitidas, recarga con secuencia Lua, navegación bloqueada a un segundo origen local, cierre de la tubería, pérdida del propietario y cierre de una sesión privada con el dedicado real. Las seis pruebas complementarias de interfaz e instalación también pasaron. Las pruebas no miden la presentación visible, el rendimiento gráfico ni la integración con el juego. El componente es opcional y requiere compilar el anfitrión en Windows.

**Permisos y compatibilidad de los recibos.** La revisión independiente observó que los historiales se podían consultar con la cuenta suspendida. Ahora las dos consultas pasan por la autorización de la cartera. Una prueba suspende la cuenta mediante el comando administrativo, comprueba el rechazo de las tres consultas y restaura el acceso. En la misma base temporal, una venta truncada se rechaza y la fila anterior de cinco campos se recupera tras crear y cancelar otra oferta.

**Historial de compraventa.** En el entorno aislado, dos clientes comprobaron que las ventas y compras confirmadas sobreviven al reinicio del dedicado y al cambio de sesión. Una oferta caducada conservó el recibo previo. Se invirtieron los papeles de comprador y vendedor y se comprobó la rotación del historial por cuenta. Al agotar las 128 claves de prueba, falló la última escritura y las dos carteras, la secuencia pendiente y los recibos mantuvieron sus valores. Tras liberar el espacio de prueba, una nueva aceptación explícita confirmó la operación. Chromium verificó las dos vistas con 1100 y 390 píxeles. El límite de dos recibos por sentido permite conservar el formato binario de red, el máximo de 128 bytes por valor y las seis condiciones de la transacción. Sigue pendiente un archivo contable de mayor duración.

**Custodia de cuentas.** Con una clave temporal y dos jugadores, la prueba del directorio creó y restauró el mapa de vínculos en rutas nuevas. La restauración falló con cuentas intercambiadas y al omitir la etiqueta. El arranque también rechazó otra clave. Con el mapa restaurado se probaron personajes, compraventa y persistencia de los saldos. En Windows, una ejecución de la prueba de cancelación agotó la espera al observar únicamente el mensaje. Tras esperar a que el botón volviera a estar disponible y comprobar también el texto, pasaron nueve repeticiones consecutivas. No se ampliaron los tiempos de espera.

**Invitaciones desde el launcher.** Las cuatro pruebas de entrada de cuenta, conexión, invitaciones y roleplay pasaron antes del cambio. El nuevo recorrido exige que coincidan el puerto local, el usuario de la sesión y el estado del dedicado privado. Con el alias Sol, el cliente abrió la sesión de visitor y el recurso Lua recibió el identificador 20. Se comprobó la cancelación al cambiar el puerto y volver al original durante la respuesta. Las pruebas de conexión, cuenta y arranque pasaron en Windows. La prueba de roleplay comprobó la reutilización rechazada de la invitación local. El ensayo se limita a un equipo aislado y claves de laboratorio.

**Revisión de regresiones del cliente.** En la consulta simultánea de saldo de operación y número de sesión, la segunda respuesta era `busy`. El servidor ahora responde a la consulta de sesión autenticada sin entrar en la cola de escritura. El ensayo de consola exige las dos respuestas y el navegador identifica a invitados sin cuenta. El ensayo de recarga con sintaxis Lua inválida detectó un cambio del tipo de excepción. Tras restaurar `ValueError` pasaron tres repeticiones consecutivas de vimp-nui-bridge-smoke sin cambiar los límites de espera ni omitir el rechazo. G11 aprobó f65ab9f.


**Interfaz con sesión local.** El cliente y el SDK comparten la validación de mensajes. La vista de roleplay usa un navegador externo, tuberías y el cliente conectado a un dedicado local. Chromium comprobó dos cuentas a 1100 y 390 píxeles. Al añadir una recarga se reprodujo el fallo de secuencia. El puente reanuda el siguiente número del mismo proceso. Dos repeticiones posteriores confirmaron sesión, oferta, consentimiento explícito, consulta de ambas carteras y persistencia tras el cierre. El modo de consola de Windows conserva los caracteres no admitidos como marcas de línea inválida. Se comprueba la conversión al compilar y el rechazo mediante entrada redirigida.

**Ventas verificadas.** Los adaptadores de almacenamiento comprueban el conjunto de lecturas antes de modificarlo. El SDK documenta `storage.commit_checked`. Dos conexiones SQLite concurrentes no pudieron gastar el mismo saldo. El cliente acepta órdenes en directo y el ejemplo de roleplay coordina las dos sesiones con un registro de secuencia por vendedor. Se probaron denegación, cancelación, precio alterado, compra confirmada, repetición, comprobación de saldo y persistencia en Windows con dos clientes locales. La revisión de permisos limitó `players.account` a recursos autorizados del servidor. Las pruebas renuevan la concesión del supervisor y comprueban que una cuenta activa o en espera de reanudación no abre otra sesión. El acceso WAN y el proveedor de juego continúan pendientes.

**Identidad de personajes.** El directorio, el validador de invitaciones, el registro de sesiones, el SDK Lua y el ejemplo de roleplay vinculan una cuenta existente con un identificador aprobado por el operador. En Windows, tests/roleplay_accounts.py ejercitó HTTP, cliente, dedicado, SQLite y reinicio, con rechazos de sesión cerrada, nombre diferente, invitación repetida, invitado sin vínculo e intento de indicar otro titular. El cliente de consola recibe la invitación por entorno. No hay provisión automática de vínculos ni revocación instantánea de sesiones ya abiertas.

**Lua y persistencia.** En 8df661d pasaron cinco baterías de entrada. CMakeLists.txt incorpora tests/lua_matrix.py como vimp-lua-matrix. Los perfiles de cliente y servidor comparan el mismo recurso con y sin límites. El dedicado usa el mismo presupuesto y dispara el exceso de instrucciones mediante órdenes confirmadas antes y después de reactivar dependencias, mientras cuatro escrituras reciben busy. Se verifican el aislamiento del recurso vecino, la denegación de arranque sin proveedor, el saldo y la integridad SQLite. Cuatro repeticiones consecutivas superadas en Windows LLVM-MinGW. La prueba usa ejecutables de la compilación y una base temporal.

**Expansión, fase 11 · contraste de CPU.** En 89a1415 se observaron cuatro sesiones con movimiento durante 600 segundos y diez interrupciones. El mayor RTT p95 por cliente fue 120,1 ms. El contador temporal de CPU no avanzó. Un control de 60 segundos en Windows volvió a registrar cero mientras QueryProcessCycleTime acumuló 831 195 432 ciclos. tests/dedicated_soak.py y tests/profile_udp.py indican si la lectura de tiempo avanzó y adjuntan los ciclos disponibles. Cinco comprobaciones dirigidas cubren el redondeo, ausencia de contador y retrocesos. Se conserva el campo numérico cpu_s para consumidores anteriores. Sin cambios de los ejecutables distribuidos.

**Expansión, fase 12 · referencia espacial.** adapters/interface/client_adapter.hpp permite obtener una copia validada del objetivo de cámara y escucha sin guardar la vista prestada. tests/network_tests.cpp comprueba el contrato desde una conexión y con vistas controladas de pasajero, conductor y peatón. Se pasó de 14 a 15 pruebas específicas de adaptadores y adjuntos. El protocolo, la autoridad y la entrada no cambian. El proveedor real permanece bloqueado.

**Expansión, fase 11 · instrumentación local.** tests/profile_udp.py amplía el perfil sostenido y reutiliza la lectura de consumo de dedicated_soak. En [Windows](validation/expansion-udp-windows.json), cuatro clientes con movimiento, 120 segundos, 35 ms por trayecto y dos cortes de 150 ms mantuvieron una sesión por cliente. Mayor RTT p95 por cliente de 120,1 ms. El intermediario observó tráfico en ambos sentidos de todos los clientes dentro de los 56 ms posteriores a cada corte. No se probó una WAN ni un servicio público. Se corrigió además el falso pendiente de la búsqueda administrativa y se verificó la conservación de la traza con panel-smoke.

**Expansión, fase 10 · gestión de denuncias del catálogo.** sdk/guard_authority.py y sdk/scriptguard.py conservan la tabla de informes y crean una tabla adicional al revisar casos. tests/scriptguard_integration.py comprueba paginación, motivo acotado, registro de una única decisión e independencia del estado de publicación. Pasaron el repositorio de paquetes y 15 grupos de ScriptGuard en laboratorio. El catálogo sigue gestionado localmente y no se ha conectado ningún proveedor de pagos.

**Expansión, fase 9 · directorio del launcher.** launcher/windows_directory.cpp verifica la unicidad de direcciones, identificadores y campos JSON y rechaza nombres ambiguos. tests/launcher_smoke.py usa respuestas locales controladas sobre la ventana real y comprueba la recuperación con una lista válida. Actualizaciones, conexión, cuentas y favoritos pasaron antes y después en Windows. No se modificaron credenciales ni políticas de firma.

**Expansión, fase 8 · búsqueda de auditoría.** directory_store.py, panel_api.py y panel_roles.py reutilizan el registro administrativo y el permiso audit. El panel web permite buscar sin perder la vista en directo. panel_smoke.py recorrió 53 filas en dos páginas sin duplicados y rechazó filtros inválidos. panel_browser.py comprobó resultados, limpieza y vuelta al directo. Pasaron las tres pruebas del panel y servidor administrado, incluidas las denegaciones de permisos.

**Expansión, fase 7 · comercio local.** La API opcional de lotes en resource_storage.hpp expone la transacción existente de resource_database.hpp a resource_manager.cpp y ScriptRuntime mediante runtime_contract.hpp. Se actualizaron scripts/lua_reference.py, el editor y los tipos generados. Los recursos inventory y rp comprueban a ambos participantes de una venta autorizada por el anfitrión. Pasaron las 63 pruebas de recursos y Lua y las cinco de integración de almacenamiento, referencia, editor y roleplay. tests/resource_tests.cpp verifica que una escritura doble no se degrade a dos escrituras separadas. tests/roleplay_smoke.py comprueba el saldo y el inventario de ambos perfiles tras reinicios. No hay pagos reales, aceptación remota ni garantía frente a escritores externos concurrentes.

**Expansión, fase 6 · personajes.** Los recursos Lua characters y rp del ejemplo de roleplay incorporan profile y style con un identificador derivado de la cuenta y la ranura. La apariencia tiene su propia clave y versión. No se migran las filas de nombres. La nueva prueba tests/roleplay_smoke.py pasó 117 operaciones hasta el control de suspensión de personajes con reinicios reales del dedicado en Windows. Se verificaron aislamiento entre cuentas, conservación tras renombrar, rangos y suspensión. La identidad sigue confiada al anfitrión del ejemplo.

**Expansión, fase 5 · salas privadas de voz.** server/server.cpp y server/server.hpp validan listas completas antes de asignar canales. La gestión delegada no puede sustituir al servidor en una sala reservada. tests/network_tests.cpp comprueba tres clientes con pérdida inducida, revocación durante la desconexión, rechazo tras la reanudación y radio independiente. La primera compilación situaba el caso antes de la declaración del simulador de pérdida. Tras corregir el orden, Windows pasó 17/17 pruebas de voz frente a las 16 iniciales. En la prueba local con voz hubo 200 cuadros y 40 actualizaciones de mundo, con intervalo p95 de 50,25 ms. Falta comunicación física entre equipos independientes.

**Expansión, fase 4 · recarga NUI.** La prueba ampliada tests/nui_bridge_smoke.py reprodujo una escritura sobre un proceso Lua cerrado al completar una petición entre dos versiones de la interfaz. sdk/nui_preview.py sincroniza la retirada de la sesión con el envío al proceso. La petición antigua recibe 410 y la nueva comienza con su propia secuencia. Cuatro repeticiones del puente y las tres pruebas restantes de NUI pasaron en Windows. La vista previa continúa fuera del juego.

**Expansión, fase 3 · ScriptGuard.** sdk/guard_authority.py y sdk/scriptguard.py permiten al operador liberar una instalación sin anular una licencia compartida. Se reutilizan la transacción de SQLite, la sincronización y las denegaciones firmadas. tests/scriptguard_integration.py pasó de 13 a 14 grupos verificados con claves temporales en Windows. Se comprobaron la otra plaza, la auditoría única, los rechazos, el funcionamiento desconectado y la reactivación. No cambia el formato de licencias ni la interfaz de pagos.

**Expansión, fase 2 · límites de Lua reproducibles.** El perfilador de sdk/resource_tool.cpp usaba los valores predeterminados pese a los ajustes del servidor. CMake enlaza el núcleo existente para reutilizar ServerConfig y ResourceManager. El laboratorio sdk/resource_lab.py comprueba la huella antes y después del perfil. tests/sdk_smoke.py y tests/resource_lab.py comprueban los dos lados, el aislamiento del vecino, las claves duplicadas, los límites inválidos y las rutas fuera de la suite. Se resolvió el primer fallo de enlace de ServerConfig::load con vimp_core. Las diez pruebas de SDK, NUI, laboratorio e instalación y la repetición del laboratorio pasaron en Windows LLVM-MinGW. Se mantiene el alcance del heap de Lua, sin incluir las asignaciones externas.

**Expansión, fase 1 · rechazo HTTP en NUI.** En Windows, sobre f781dff, los 24 envíos de un POST no autorizado partido con pausas de 10 y 60 ms perdieron el 403 con error 10053. El servidor cerraba la conexión con bytes pendientes. La prueba de regresión en tests/nui_bridge_smoke.py falló antes de corregir sdk/nui_preview.py. El puente ahora descarta cuerpos de longitud inequívoca de hasta 2048 bytes sin despacho a Lua y limita toda la lectura a tres segundos. Las 36 respuestas del ensayo local, incluidos 12 controles sin pausa, devolvieron 403. Compilación LLVM-MinGW y cinco pruebas de NUI e instalación correctas. Sin cambios del protocolo multijugador.

**Diciembre de 2026 · Expansión, fase 0.** La [auditoría de entrada](EXPANSION_AUDIT.md) de 28a6c83 confirmó los límites del proveedor simulado e identificó la ausencia de condiciones generales para distribuir el código. Tras reabrir G11, la revisión funcional de a8b5416 aprobó la instalación de la licencia, el permiso comunitario y la conservación de los avisos de terceros. Sin cambios del protocolo ni del proveedor de juego.

**27 de diciembre de 2026 · ScriptGuard.** Se integraron la distribución y la autorización de recursos Lua en el SDK, el gestor de recursos y el arranque administrado. La [guía](SCRIPTGUARD.md) cubre la custodia de claves, la instalación y la operación sin conexión. La revisión independiente de bf02ee4 aprobó las correcciones de red, renovación y rotación de autores. Se probó la renovación automática en una instalación de Windows y tras extraer la copia de laboratorio. [Resultados de Windows y Linux](VERIFICATION_REPORT.md#verificación-de-scriptguard). G12 sigue pendiente.

**ScriptGuard · Revisión de entrada.** Se reutilizan OpenSSL, el manifiesto y el entorno Lua de VIMP. Se reabre G11 para comprobar la carga protegida y la compatibilidad con los recursos tradicionales. Se mantienen las pruebas aisladas y las claves de laboratorio.

**26 de diciembre de 2026 · Revisión de operación.** Aprobada la revisión funcional 4b33b0e. Los dos perfiles de diez minutos se completaron con los cortes fijos. Un ensayo corto en reposo mostró que un corte podía no coincidir con tráfico ascendente. Se ajustó el inicio del corte y se añadieron comprobaciones de ambos sentidos en CI. El [informe](VERIFICATION_REPORT.md#pruebas-previas-al-despliegue) distingue las sesiones repetidas del servidor dedicado de los ensayos UDP, el intercambio entre sistemas y las pruebas con identidades efímeras. La validación de internet y las claves de distribución real permanecen pendientes por decisión del operador.

**26 de diciembre de 2026 · Pruebas de operación.** Se amplía el ensayo de recuperación entre máquinas de CI, el diagnóstico de sesiones UDP y la medición de memoria del proceso dedicado. La firma de Windows incorpora custodia local opcional y validación previa a la distribución. G11 se reabre para verificar estas ampliaciones.

**26 de diciembre de 2026 · Verificación del directorio.** La revisión funcional de 4b91489 recibió aprobación independiente. Se comprobaron las 52 pruebas locales, 349 casos nativos y la consulta del catálogo por HTTPS desde el navegador. [Pruebas y alcance](VERIFICATION_REPORT.md#operación-del-directorio). Se mantiene S36-05 pendiente de un entorno autorizado y G12 abierto.

**26 de diciembre de 2026 · Catálogo web.** El directorio incorpora una opción de [lectura pública para un origen HTTPS](DIRECTORY.md#consultar-desde-el-portal). Pasaron ambos contratos de directorio y la prueba de Chromium con dos orígenes HTTPS locales y dos servidores registrados. Solo apareció la entrada pública en el origen autorizado.


**26 de diciembre de 2026 · Caché de compilación.** La [ejecución de referencia](https://github.com/ROCLIC/VIMP/actions/runs/51956506745) recuperó la clave de Windows pero vcpkg no pudo reutilizar ningún paquete. Se incluye la versión de imagen del ejecutor, arquitectura, revisión fijada de vcpkg y configuración de CMake en la clave. Se conserva la recuperación por prefijo y solo se guardan resultados después de completar las comprobaciones.


**26 de diciembre de 2026 · Operación del directorio.** Se incorporaron una [guía de recuperación](DIRECTORY_RECOVERY.md), copias consistentes de SQLite sin credenciales reutilizables y comprobaciones separadas de proceso y escritura. Pasó la prueba local con un escritor activo, recuperación en un archivo nuevo y renovación de accesos. Se reabre G11 para revisión del incremento.


**26 de diciembre de 2026 · Estado del bloque 8.** El revisor validó la trazabilidad y aprobó la revisión funcional 93c3498. El bloque permanece abierto con S36-05 bloqueado y G12 pendiente. [Informe y resultados](VERIFICATION_REPORT.md#estado-del-bloque-08).

**Proveedor de mundo.** Se separó del arranque del dedicado la selección del mundo y su escenario de demostración. Las [pruebas de ciclo de vida](VERIFICATION_REPORT.md#provider-validation) y las seis suites afectadas pasaron.

**Capacidad y frecuencia.** Tres rondas con 64, 128 y 256 bots a 30 y 60 Hz. [Mediciones](BENCHMARK_RESULTS.md#paired-simulation-rates). El p95 de RTT local bajó en las tres cargas. Se mantiene el valor de 30 Hz en el servidor.

**Panel administrativo.** Se añadieron CPU, RAM residente y pico por proceso. Se mantienen los indicadores de red y Lua. [Comprobaciones de API y navegador](PANEL.md#dedicated-process-telemetry).

**Cuentas y regiones.** Se añadieron el alta y la recuperación asistidas mediante códigos temporales del administrador y un filtro por región. Pasaron las [seis pruebas de directorio y launcher](VERIFICATION_REPORT.md#account-and-region-acceptance).

**26 de diciembre de 2026 · Acceso privado.** Lista persistente por servidor, separada de las suspensiones. El emisor consulta las reglas y el dedicado comprueba la entrada, la desconexión y la reanudación. [Pruebas y límites](VERIFICATION_REPORT.md#private-admission).

**26 de diciembre de 2026 · Adaptador de cliente.** Entrada validada, entrega de entidades interpoladas y escena, validación previa de eventos del simulador. [10 pruebas](VERIFICATION_REPORT.md#client-adapter-validation).

**26 de diciembre de 2026 · Vínculos de entidades.** Objetos y accesorios siguen la posición de otra entidad dentro de la simulación. Compatibilidad por negociación, retirada segura y visibilidad por jugador. [15 pruebas](VERIFICATION_REPORT.md#attachment-validation).

**26 de diciembre de 2026 · Recursos.** El gestor utiliza un contrato de ejecución independiente de las estructuras internas de Lua. Se verificaron 62 casos de recursos y scripts. [Diseño de ampliación](RESOURCE_SYSTEM.md).

**26 de diciembre de 2026 · Presencia redundante.** Un servidor puede anunciarse en dos directorios con credenciales independientes. La prueba detiene una instancia, la reanuda y revoca la credencial de la otra. [Guía](DIRECTORY.md#dos-directorios-independientes).

**26 de diciembre de 2026 · Revisión de directorios.** La prueba de presencia rechaza dos escrituras equivalentes de una misma dirección IPv6. Se conserva la publicación a dos destinos distintos.

**26 de diciembre de 2026 · Predicción.** La revisión independiente detectó que el jugador avanzaba un paso antes que sus accesorios. El caso nuevo falló antes de corregir el cálculo y pasó después. También se verificaron los vínculos durante la negociación y la conducción en un proveedor sustituto. [Informe](VERIFICATION_REPORT.md#functional-review-corrections).

**26 de diciembre de 2026 · Instalación del SDK.** La prueba de instalación detectó un enlace roto al nuevo documento de recursos. Se incluyó la guía y se extendió la comprobación a sus enlaces. [Corrección](VERIFICATION_REPORT.md#sdk-package-correction).

**26 de diciembre de 2026 · Segunda revisión.** En 3ee394d se confirmaron las cuatro correcciones de la revisión funcional y los enlaces de las cinco guías incluidas en la instalación. [Alcance del dictamen](BLOCK_08_EVIDENCE.md#independent-follow-up).

**26 de diciembre de 2026 · Regresión de Windows.** 52/52 pruebas en 442,47 segundos sobre 3ee394d. Pasaron 349 casos nativos distintos, las cuatro combinaciones de cliente y servidor y la validación del SDK instalado. [Resultados](VERIFICATION_REPORT.md#windows-regression-for-3ee394d).

**26 de diciembre de 2026 · Frecuencias en 3ee394d.** 18 ensayos de 24 segundos, 2688 sesiones cerradas, un tick tardío de 19440 a 60 Hz. Se conservan 30 Hz por defecto. [Resultados y alcance](BENCHMARK_RESULTS.md#follow-up-on-3ee394d).

**26 de diciembre de 2026 · Carga de cinco minutos.** Las 300 muestras registraron 500 clientes en una instancia local. Se confirmaron 500 cierres, 483500 movimientos, cero ticks tardíos y un pico de 71,34 MiB. [Serie y limitaciones](BENCHMARK_RESULTS.md#five-minutes-with-500-simulated-clients).

**26 de diciembre de 2026 · Matriz de 3ee394d.** Windows local 52/52, MSVC 51/51, Linux 47/47 y sanitizadores 4/4. Las cuatro configuraciones ejecutaron los mismos 349 casos nativos. [Informe](VERIFICATION_REPORT.md#cross-platform-verification-of-3ee394d).

**26 de diciembre de 2026 · Nueva directiva.** Se archivó 6512a17 y se [auditó el repositorio](MASTER_AUDIT.md) antes de editarlo. El desarrollo de producción se registra en una lista aparte, sin alterar los criterios anteriores.

**26 de diciembre de 2026 · Cierre del bloque 7.** [Acta](VERIFICATION_REPORT.md#acta-de-cierre-del-bloque-07). La [revisión independiente](VERIFICATION_REPORT.md#auditoría-independiente-del-bloque-07) aprobó 149d6b3. Se cotejaron 52/52 pruebas de Windows local, 51/51 de MSVC y 47/47 de Linux, más los cuatro casos instrumentados de Linux. Los siete bloques suman 785 requisitos verificados y 84 controles.

**26 de diciembre de 2026 · Bloque 7, fases 2 a 19.** [Aceptación](BLOCK_07_EVIDENCE.md) completada en Windows local con 52 pruebas, cuatro cruces de dos revisiones de los binarios, prueba de la entrega 0.1.10 y firma e instalación de un recurso. Se añadieron las instrucciones de preparación del manifiesto y de localización de la herramienta. En la carga de 5000 bots en cinco instancias hubo nueve ticks tardíos. La [comparación](COMPETITIVE_MATRIX.md) limita la ventaja a los bytes de cuatro clientes inmóviles. El [registro de CI](VERIFICATION_REPORT.md#matriz-final-del-bloque-07) distingue las pruebas por configuración.

**Bloque 7 · S31-02.** [Regresión de foco](VERIFICATION_REPORT.md#foco-del-launcher). Se aisló la navegación de teclado en un escritorio de prueba. El [ejecutor de aceptación](../tests/acceptance.py) contrasta el inventario de CTest antes de ejecutar fases y conserva el resultado real de cada intento.

**26 de diciembre de 2026 · Bloque 7.** [Auditoría de entrada](VERIFICATION_REPORT.md#entrada-del-bloque-07). Verificado el cierre anterior en e90060e y activados los controles de S31 a S35.

**26 de diciembre de 2026 · Separación del sitio.** El [portal oficial](https://vimp-roclic.pages.dev/) dispone de un proyecto independiente. Se retiraron las fuentes web y el flujo de publicación del árbol del motor. Se conservaron los avisos históricos de tipografías en `licenses/fonts/`. La compilación Release de Windows y la prueba de procedencia de la instalación pasaron tras el traslado. Se ratificó G11 en `5df27d2`.

**26 de diciembre de 2026 · Verificación del portal.** Google Search Console confirmó la propiedad de [VIMP](https://vimp-roclic.pages.dev/) mediante la etiqueta HTML de la portada. Se añadió un control en el generador y la verificación del sitio para preservarla en las publicaciones. El [mapa](https://vimp-roclic.pages.dev/sitemap.xml) contiene 58 direcciones distintas que respondieron por HTTPS con su URL canónica y sin directivas de exclusión. El informe de Google permite revisar las páginas que llegan a indexarse. La revisión independiente ratificó G11 en `ae98e92` sin cambios del motor.

**25 de diciembre de 2026 · Portal de VIMP.** [Web oficial](https://vimp-roclic.pages.dev/) y [guía de mantenimiento](https://vimp-roclic.pages.dev/documentacion/portal/). Se incorporaron el generador estático, la biblioteca técnica, las descargas verificadas, los filtros del directorio y la publicación directa en Cloudflare Pages. En el primer despliegue se comprobaron por HTTPS las 57 páginas, 132 respuestas con huella coincidente, las redirecciones, el error 404 y los medios opcionales. La revisión independiente ratificó G11 en `972ed25`. La guía de mantenimiento amplía el catálogo a 46 artículos. Se conserva el motor y el bloque 7 sigue sin iniciar.

**25 de diciembre de 2026 · Bloque 6 cerrado.** [Acta](VERIFICATION_REPORT.md#acta-de-cierre-del-bloque-06) y [dictamen independiente](VERIFICATION_REPORT.md#auditoría-independiente-del-bloque-06) de 2588d26. Se incorporaron los hallazgos documentales en 10a1fff. Los 104 criterios y doce controles se verificaron con 52/52 en Windows local, 51/51 en MSVC y 47/47 en Linux. Se mantienen los cierres previos y el bloque 7 sin iniciar.

**Bloque 6 · S26-01 a S26-01.** [Perfil periódico de los ticks](VERIFICATION_REPORT.md#s26-01). Se añadieron tests/tick_profile.py y docs/validation/S26-before.json y se amplió tests/scale_smoke.py. La compilación Release estaba al día y pasó CTest de escala.

**Bloque 6 · S26-02 a S26-04.** [Consistencia multihilo](VERIFICATION_REPORT.md#s26-02). Nuevos tests/view_jobs.cpp y docs/validation/S26-jobs.csv. CMakeLists.txt integra el banco y la prueba CTest que pasó en Release.

**Bloque 6 · S26-05 a S26-12.** [Memoria de las vistas](VERIFICATION_REPORT.md#s26-05). Se incorporó tests/entity_bench.cpp a CMakeLists.txt y se guardaron S26-entities.csv y S26-interest-before.csv. La suite central y el banco pasaron. Se conserva EnTT.

**Bloque 6 · S26-17 en medición.** engine/synchronization/interest.cpp limita la búsqueda histórica al anillo de retención, reserva espacio con el tamaño previo y selecciona por distancia e identificador sin ordenar dos veces. tests/position_tests.cpp cubre empates, límites y plazas reservadas. Pasaron las cinco pruebas WorldInterest y vimp-view-jobs. Los CSV [anterior](validation/S26-interest-before.csv) y [posterior](validation/S26-interest-after.csv) registran 17107,2 y 8885,2 ns por consulta densa en el mismo banco. Queda contrastar el tick completo.

**Bloque 6 · S26-13 a S26-16.** [Propiedad de mensajes](VERIFICATION_REPORT.md#s26-13). Se añadieron tests/wire_bench.cpp, su objetivo y prueba en CMakeLists.txt y S26-wire.csv. Pasaron protocolo y transferencia por UDP local.

**Bloque 6 · S26-17 a S26-18.** [Comparativa integral](VERIFICATION_REPORT.md#s26-17). La revisión 1921588 redujo el p95 del tick en ambas series. Evidencias S26-after, S26-control-A/B y S26-comparison en docs/validation. Se añadieron tests/compare_profiles.py y comprobaciones en tests/scale_smoke.py y se actualizó docs/BENCHMARK_RESULTS.md.

**Bloque 6 · S27-01 a S27-04.** [Análisis por archivo y línea](VERIFICATION_REPORT.md#s27-01). Revalidación del analizador y del puerto en f6c7b6a. Cuatro pruebas CTest superadas con el SDK y los ejecutables de servidor y cliente.

**Bloque 6 · S27-05 a S27-06.** [Cuotas por recurso](VERIFICATION_REPORT.md#s27-05). Presupuestos en engine/core, engine/resources, engine/scripting y server/main.cpp. Guía en docs/SCRIPTING.md. Dos casos focalizados y cinco recorridos superados, incluido el servidor del puerto y la reproducción.

**Bloque 6 · S27-07 a S27-12.** [Diagnóstico por observador](VERIFICATION_REPORT.md#s27-07). Cambios en CMakeLists.txt, client/client, tests/scenario*, tests/inspect* y docs/SCENARIOS.md. Tres recorridos locales superados con diferencias por observador y dos perfiles de red.

**Bloque 6 · S27-13 a S27-18.** [Recuperación del dedicado](VERIFICATION_REPORT.md#s27-13). Se añadieron tests/compatibility.py y su objetivo CTest, y se conservó docs/validation/S27-compatibility.json. Completadas las pruebas de recuperación, reversión y emparejamiento con e91b158.

**Bloque 6 · S28-01 a S28-05.** [Pruebas unitarias](VERIFICATION_REPORT.md#s28-01). Revisión 293a9ab. Las suites nativas informaron 322, 66 y 15 casos correctos con solapamiento. Se mantienen la validación por proceso y los resultados de estrés del bloque.

**Bloque 6 · S28-06 a S28-09.** [Generación acotada y reproducción](VERIFICATION_REPORT.md#s28-06). Generación en tests/state_properties.cpp, ajustes en tests/view_jobs.cpp, CMakeLists.txt y .github/workflows/build.yml. Se añadieron .github/workflows/native-checks.yml y scripts/coverage_report.py para medir concurrencia, cobertura y repetibilidad. Los resultados remotos de estas nuevas etapas están pendientes.

**Bloque 6 · S28-10 a S28-12.** [Concurrencia con TSan](VERIFICATION_REPORT.md#s28-10). Native diagnostics pasó sobre e0a0df4. Se preservó docs/validation/S28-coverage.json a partir de su artefacto y se registró la cobertura limitada a dos bancos.

**Bloque 6 · S28-13 a S28-17.** [Compilación repetida](VERIFICATION_REPORT.md#s28-13). Compilaciones idénticas por par, once dependencias, control de entradas del inspector y 19 entregas revisadas.

**Bloque 6 · S28-18 a S28-20.** [Matriz de plataformas](VERIFICATION_REPORT.md#s28-18). Se cotejaron los XML por nombre. La nueva ronda completa y MSVC siguen como condiciones de G04 y G05.

**Bloque 6 · S29-01 a S29-06.** [Grafo de módulos](VERIFICATION_REPORT.md#s29-01). Se corrigió el rango de la cabecera y se cotejaron 26 mensajes, 12 errores y 32 máscaras.

**Bloque 6 · S29-07 a S29-16.** [Referencia Lua](VERIFICATION_REPORT.md#s29-07). Se comprobaron Lua, natives, recursos, NUI, voz, persistencia, seguridad, launcher, directorio y panel.

**Bloque 6 · Instalación durante S29.** [Se detectaron enlaces rotos en el paquete](VERIFICATION_REPORT.md#corrección-de-la-instalación-en-s29). Se incluyeron ambos avisos y se amplió la comprobación de contenido. La prueba específica pasó. Repetir la matriz completa.

**Bloque 6 · S29-17 a S29-25.** [Proyecto de ejemplo](VERIFICATION_REPORT.md#s29-17). Recorrido instalado, 20 campos de configuración y referencias del SDK contrastadas. La comparación de mediciones produjo los mismos bytes.

**Bloque 6 · S30-01 a S30-10.** [Normas de contribución](VERIFICATION_REPORT.md#s30-01). Matriz técnica, plan, decisiones, deuda, compatibilidad y procedencia enlazadas.

**Bloque 6 · S30-11 a S30-21.** [Estados y pruebas](VERIFICATION_REPORT.md#s30-11). 13 revisiones y 64 rutas cotejadas. La suite corregida pasó 52/52 en Windows MinGW.

**Bloque 6 · S30-22 a S30-23.** [Reanudación limpia](VERIFICATION_REPORT.md#s30-22). Una copia nueva de GitHub retomó S30-22 sin cambios locales y rechazó un cierre prematuro.

**Bloque 6 · Revalidación del panel en G04 y G05.** [El navegador de MSVC rechazó la evaluación de texto](VERIFICATION_REPORT.md#sincronización-del-panel-en-el-bloque-06). Se mantiene el plazo y se observa una señal de la promesa retenida. La matriz debe repetirse con este cambio. Se agregan [24 recorridos de carga](BENCHMARK_RESULTS.md#control-ampliado-en-ventanas-de-veinte-segundos) y resultados de Linux en cb4aa9e y 67e431b.

**Bloque 6 · Revisión de contratos tras 2588d26.** La [matriz](COMPATIBILITY_MATRIX.md) incorpora la Alpha 0.1.9 y los nueve cruces con 0.1.10 y desarrollo. Se corrigieron los límites de selección y dependencias, el intervalo adaptativo del cliente y la explicación de las vistas vacías. [Resultados de cierre por plataforma](validation/S30-final.json) e [inventario ampliado](validation/S30-inventory.json).

**25 de diciembre de 2026 · Entrada del bloque 6.** [Revisión del inventario y dependencias](VERIFICATION_REPORT.md#entrada-del-bloque-06). Base `af0f168`, 104 requisitos abiertos y primer perfil en preparación. Se archivó el cierre del bloque 5 en los registros de estado sin alterar su implementación.

**25 de diciembre de 2026 · Sitio público de VIMP.** Se distinguen la Alpha descargable y los avances de los cinco bloques, con enlaces a las 587 verificaciones, capturas del launcher y el panel, guía del puerto, búsqueda y comparativa de [diez cargas simuladas](validation/S25-active.json). El ensayo de [500 bots durante diez minutos](validation/S25-500-600s.json) se presenta por separado. Se conservan las direcciones de las guías y la verificación de Google. La portada es arte conceptual. Las fuentes Barlow Condensed e Inter se sirven con sus licencias OFL.

En Chromium local se probaron las tres rutas con anchos de 320, 390, 768, 1024, 1280 y 1440 píxeles. Se comprobaron navegación, búsqueda con y sin tildes, teclado, copia de dirección y comandos, contenido sin JavaScript y valores de la comparativa contra el JSON. Sin cambios en los binarios, el motor ni el alcance del bloque 5.

**23 de diciembre de 2026 · Panel revalidado.** [Informe y comprobaciones de Windows y Linux](VERIFICATION_REPORT.md#revalidación-del-panel). Se conserva la prueba completa de navegador y se añaden cuatro casos de regresión compartidos.


**23 de diciembre de 2026 · Panel de administración.** [Investigación de la consola de Harbor](VERIFICATION_REPORT.md#revisión-del-panel-en-windows). Se reabrieron S21-03 y S21-04, con cobertura de ciclo de vida, archivo en uso, concurrencia y rechazo de órdenes. El cierre anterior se conserva como historial.

**22 de diciembre de 2026 · Bloque 5 verificado.** Se completaron 105 requisitos y 12 controles. [Acta de cierre](VERIFICATION_REPORT.md#acta-de-cierre-del-bloque-05) · [Dictamen independiente](VERIFICATION_REPORT.md#auditoría-independiente-del-bloque-05).


**22 de diciembre de 2026 · Verificación de cierre del bloque 5.** El [inventario](validation/block05-inventory.json) identifica las revisiones por requisito y las [correcciones de auditoría](VERIFICATION_REPORT.md#reapertura-de-s21-21-y-s22-01-y-s22-09). La suite local pasó [41 de 41 pruebas](validation/block05-windows.json). Se amplió la medición a [diez minutos con 500 clientes](SCALABILITY.md#diez-minutos-con-500-clientes).


[S21-01 · Resumen operativo en navegador](VERIFICATION_REPORT.md#s21-01).

[S21-02 · Jugadores y expulsión por sesión](VERIFICATION_REPORT.md#s21-02).

[S21-03 · Control de recursos Lua](VERIFICATION_REPORT.md#s21-03).

[S21-04 · Consola operativa del dedicado](VERIFICATION_REPORT.md#s21-04).

[S21-05 · Programación de reinicios](VERIFICATION_REPORT.md#s21-05).

[S21-06 · Edición validada por el dedicado](VERIFICATION_REPORT.md#s21-06).

[S21-07 · Permisos individuales efectivos](VERIFICATION_REPORT.md#s21-07).

[S21-08 · Roles administrativos diferenciados](VERIFICATION_REPORT.md#s21-08).

[S21-09 · Suspensión y readmisión](VERIFICATION_REPORT.md#s21-09).

[S21-10 · Secuencia persistente](VERIFICATION_REPORT.md#s21-10).

[S21-11 · Registro por operación](VERIFICATION_REPORT.md#s21-11).

[S21-12 · Muestras del proceso](VERIFICATION_REPORT.md#s21-12).

[S21-13 · Pérdida y recuperación](VERIFICATION_REPORT.md#s21-13).

[S21-14 · Respaldo verificado de configuración](VERIFICATION_REPORT.md#s21-14).

[S21-15 · Umbral de ocupación](VERIFICATION_REPORT.md#s21-15).

[S21-16 · Diagnóstico comprobable](VERIFICATION_REPORT.md#s21-16).

[S21-17 · Instancias independientes](VERIFICATION_REPORT.md#s21-17).

[S21-18 · Aislamiento de sesiones](VERIFICATION_REPORT.md#s21-18).

[S21-19 · Auditoría de resultados](VERIFICATION_REPORT.md#s21-19).

[S21-20 · Recorrido operativo por interfaz](VERIFICATION_REPORT.md#s21-20).

[S21-21 · Matriz de permisos y revalidación](VERIFICATION_REPORT.md#s21-21).

[S22-01 · Instalación limpia del SDK](VERIFICATION_REPORT.md#s22-01).

[S22-02 · Contrato de la CLI](VERIFICATION_REPORT.md#s22-02).

[S22-03 · Generación y carga](VERIFICATION_REPORT.md#s22-03).

[S22-04 · Plantillas de servidor, cliente y ambas partes](VERIFICATION_REPORT.md#s22-04).

[S22-05 · Errores localizados](VERIFICATION_REPORT.md#s22-05).

[S22-06 · Pausa e inspección Lua](VERIFICATION_REPORT.md#s22-06).

[S22-07 · Autocompletado contextual](VERIFICATION_REPORT.md#s22-07).

[S22-08 · Tipos de la versión instalada](VERIFICATION_REPORT.md#s22-08).

[S22-09 · Referencia pública de Lua](VERIFICATION_REPORT.md#s22-09).

[S22-10 · Catálogo de funciones nativas](VERIFICATION_REPORT.md#s22-10).

[S22-11 · Generación y detección de cambios](VERIFICATION_REPORT.md#s22-11).

[S22-12 · Ejemplos ejecutables](VERIFICATION_REPORT.md#s22-12).

[S22-13 · CPU y memoria por recurso](VERIFICATION_REPORT.md#s22-13).

[S22-14 · Diagnóstico reproducible](VERIFICATION_REPORT.md#s22-14).

[S22-15 · Migración comprobada](VERIFICATION_REPORT.md#s22-15).

[S22-16 · Análisis de compatibilidad](VERIFICATION_REPORT.md#s22-16).

[S22-17 · Paquete portable firmado](VERIFICATION_REPORT.md#s22-17).

[S22-18 · Ejecución de suites Lua](VERIFICATION_REPORT.md#s22-18).

[S22-19 · Menos pasos de creación](VERIFICATION_REPORT.md#s22-19).

[S23-01 · Publicación desde un repositorio propio](VERIFICATION_REPORT.md#s23-01).

[S23-02 · Versiones estables y rangos](VERIFICATION_REPORT.md#s23-02).

[S23-03 · Resolución con retroceso](VERIFICATION_REPORT.md#s23-03).

[S23-04 · Instalación en destino limpio](VERIFICATION_REPORT.md#s23-04).

[S23-05 · Políticas de actualización](VERIFICATION_REPORT.md#s23-05).

[S23-06 · Reconstrucción con bloqueo](VERIFICATION_REPORT.md#s23-06).

[S23-07 · Integridad de contenidos](VERIFICATION_REPORT.md#s23-07).

[S23-08 · Clave de confianza](VERIFICATION_REPORT.md#s23-08).

[S23-09 · Caché revalidada](VERIFICATION_REPORT.md#s23-09).

[S23-10 · Reversión del grafo](VERIFICATION_REPORT.md#s23-10).

[S23-11 · Compatibilidad de destino](VERIFICATION_REPORT.md#s23-11).

[S23-12 · Índice versionado](VERIFICATION_REPORT.md#s23-12).

[S23-13 · Avisos antes de activar](VERIFICATION_REPORT.md#s23-13).

[S23-14 · Distribución sin servicio central](VERIFICATION_REPORT.md#s23-14).

[S24-01 · Clientes sin interfaz](VERIFICATION_REPORT.md#s24-01).

[S24-02 · Resultados por bot](VERIFICATION_REPORT.md#s24-02).

[S24-03 · Ritmos de los jugadores](VERIFICATION_REPORT.md#s24-03).

[S24-04 · Tráfico observado](VERIFICATION_REPORT.md#s24-04).

[S24-05 · Trayectoria del vehículo](VERIFICATION_REPORT.md#s24-05).

[S24-06 · Ciclo de entidad](VERIFICATION_REPORT.md#s24-06).

[S24-07 · Aislamiento de scripts en el escenario](VERIFICATION_REPORT.md#s24-07).

[S24-08 · Grabación inspeccionable](VERIFICATION_REPORT.md#s24-08).

[S24-09 · Reproducción del recorrido](VERIFICATION_REPORT.md#s24-09).

[S24-10 · Capturas completas de posición](VERIFICATION_REPORT.md#s24-10).

[S24-11 · Localización de diferencias](VERIFICATION_REPORT.md#s24-11).

[S24-12 · Retardo medido](VERIFICATION_REPORT.md#s24-12).

[S24-13 · Pérdidas medidas](VERIFICATION_REPORT.md#s24-13).

[S24-14 · Salida y recuperación](VERIFICATION_REPORT.md#s24-14).

[S24-15 · Regresiones de red](VERIFICATION_REPORT.md#s24-15).

[S24-16 · Acciones simultáneas](VERIFICATION_REPORT.md#s24-16).

[S24-17 · Controles de acceso y entrada](VERIFICATION_REPORT.md#s24-17).

[S24-18 · Perfiles de carga](VERIFICATION_REPORT.md#s24-18).

[S24-19 · Serie de tres minutos](VERIFICATION_REPORT.md#s24-19).

[S24-20 · Repetición determinista](VERIFICATION_REPORT.md#s24-20).

[S24-21 · Resultados automáticos de CI](VERIFICATION_REPORT.md#s24-21).

[S24-22 · Evaluación por cuatro dimensiones](VERIFICATION_REPORT.md#s24-22).

[S25-01 · 16 clientes en una instancia](VERIFICATION_REPORT.md#s25-01).

[S25-02 · 32 clientes en una instancia](VERIFICATION_REPORT.md#s25-02).

[S25-03 · 64 clientes en una instancia](VERIFICATION_REPORT.md#s25-03).

[S25-04 · 100 clientes en una instancia](VERIFICATION_REPORT.md#s25-04).

[S25-05 · 250 clientes en una instancia](VERIFICATION_REPORT.md#s25-05).

[S25-06 · 500 clientes en una instancia](VERIFICATION_REPORT.md#s25-06).

[S25-07 · 1000 clientes en una instancia](VERIFICATION_REPORT.md#s25-07).

[S25-08 · 2000 clientes en 2 instancias](VERIFICATION_REPORT.md#s25-08).

[S25-09 · 5000 clientes en 5 instancias](VERIFICATION_REPORT.md#s25-09).

[S25-10 · Límites de sesión y replicación](VERIFICATION_REPORT.md#s25-10).

[S25-11 · Progresión controlada](VERIFICATION_REPORT.md#s25-11).

[S25-12 · CPU durante la carga](VERIFICATION_REPORT.md#s25-12).

[S25-13 · Memoria residente](VERIFICATION_REPORT.md#s25-13).

[S25-14 · Distribución de latencia](VERIFICATION_REPORT.md#s25-14).

[S25-15 · Variación entre respuestas](VERIFICATION_REPORT.md#s25-15).

[S25-16 · Entrega de fragmentos](VERIFICATION_REPORT.md#s25-16).

[S25-17 · Ancho de banda](VERIFICATION_REPORT.md#s25-17).

[S25-18 · Paquetes por segundo](VERIFICATION_REPORT.md#s25-18).

[S25-19 · Cadencia del servidor](VERIFICATION_REPORT.md#s25-19).

[S25-20 · Variación de trabajo por tick](VERIFICATION_REPORT.md#s25-20).

[S25-21 · Serialización de vistas](VERIFICATION_REPORT.md#s25-21).

[S25-22 · Procesamiento de servidor](VERIFICATION_REPORT.md#s25-22).

[S25-23 · Entidades y vistas](VERIFICATION_REPORT.md#s25-23).

[S25-24 · Carga Lua activa](VERIFICATION_REPORT.md#s25-24).

[S25-25 · Coste por bot](VERIFICATION_REPORT.md#s25-25).

[S25-26 · Precisión en movimiento y en reposo](VERIFICATION_REPORT.md#s25-26).

[S25-27 · Estabilidad de conexiones](VERIFICATION_REPORT.md#s25-27).

[S25-28 · Carga continua](VERIFICATION_REPORT.md#s25-28).

[S25-29 · Alcance del laboratorio](VERIFICATION_REPORT.md#s25-29).

**21 de diciembre de 2026 · Bloque 4 verificado.** [Acta](VERIFICATION_REPORT.md#acta-de-cierre-del-bloque-04) de S16 a S20, 126/126 requisitos y 12/12 controles. Código aprobado `b6599c0`, [compilación y pruebas](https://github.com/ROCLIC/VIMP/actions/runs/50902086835) y [matriz SQL](https://github.com/ROCLIC/VIMP/actions/runs/50902086767). El bloque 5 queda sin iniciar.

**21 de diciembre de 2026 · Entrada del bloque 5.** Comprobado el cierre anterior y cotejados los 105 requisitos de S21 a S25. [Base, pruebas y dependencias](VERIFICATION_REPORT.md#entrada-del-bloque-05).

**21 de diciembre de 2026 · Verificación del bloque 4.** El código de `b6599c0` incorpora los ajustes de credenciales detectados durante la revisión independiente. En Windows MinGW pasaron 32 pruebas de CTest, con 399 casos nativos. Se repitieron las mediciones de 500 sesiones y las de directorio y launcher. [Método y límites](VALIDATION.md#repetición-completa-del-bloque-4).

**20 de diciembre de 2026 · Entrada del bloque 4.** Se cotejaron 126 requisitos y se verificó el cierre del bloque anterior. [Base y dependencias](VERIFICATION_REPORT.md#entrada-del-bloque-04).

[S16-01 · Conformidad de SQLite](VERIFICATION_REPORT.md#s16-01).

[S16-02 · PostgreSQL con libpq](VERIFICATION_REPORT.md#s16-02).

[S16-03 · MySQL con InnoDB](VERIFICATION_REPORT.md#s16-03).

[S16-04 · MariaDB en instancia aislada](VERIFICATION_REPORT.md#s16-04).

[S16-05 · Entrega asíncrona aislada](VERIFICATION_REPORT.md#s16-05).

[S16-06 · Pool acotado](VERIFICATION_REPORT.md#s16-06).

[S16-07 · Lotes atómicos](VERIFICATION_REPORT.md#s16-07).

[S16-08 · Reutilización de sentencias preparadas](VERIFICATION_REPORT.md#s16-08).

[S16-09 · Migración transaccional de datos existentes](VERIFICATION_REPORT.md#s16-09).

[S16-10 · Índice compuesto y coste de búsqueda](VERIFICATION_REPORT.md#s16-10).

[S16-11 · Coherencia de caché entre conexiones](VERIFICATION_REPORT.md#s16-11).

[S16-12 · Copias consistentes sin sobrescritura](VERIFICATION_REPORT.md#s16-12).

[S16-13 · Restaurar y volver a leer](VERIFICATION_REPORT.md#s16-13).

[S16-14 · Reconexión con solicitudes pendientes](VERIFICATION_REPORT.md#s16-14).

[S16-15 · Diagnósticos de almacenamiento para Lua](VERIFICATION_REPORT.md#s16-15).

[S16-16 · Control de versión del esquema](VERIFICATION_REPORT.md#s16-16).

[S16-17 · Usuarios entre procesos](VERIFICATION_REPORT.md#s16-17).

[S16-18 · Personajes por cuenta](VERIFICATION_REPORT.md#s16-18).

[S16-19 · Artículos por personaje](VERIFICATION_REPORT.md#s16-19).

[S16-20 · Estado de vehículos](VERIFICATION_REPORT.md#s16-20).

[S16-21 · Movimientos y saldos](VERIFICATION_REPORT.md#s16-21).

[S16-22 · Titularidad de propiedades](VERIFICATION_REPORT.md#s16-22).

[S16-23 · Organizaciones y miembros](VERIFICATION_REPORT.md#s16-23).

[S16-24 · Preferencias por cuenta](VERIFICATION_REPORT.md#s16-24).

[S16-25 · Estado del mundo](VERIFICATION_REPORT.md#s16-25).

[S16-26 · Tick bajo carga de escritura](VERIFICATION_REPORT.md#s16-26).

[S16-27 · Cierre con transacciones pendientes](VERIFICATION_REPORT.md#s16-27).

[S16-28 · Salida durante escrituras bloqueadas](VERIFICATION_REPORT.md#s16-28).

[S16-29 · Recuperación tras interrupción](VERIFICATION_REPORT.md#s16-29).

[S17-01 · Distribución oficial de recursos de roleplay](VERIFICATION_REPORT.md#s17-01).

[S17-02 · Arranque independiente](VERIFICATION_REPORT.md#s17-02).

[S17-03 · Sustitución completa por un recurso comunitario](VERIFICATION_REPORT.md#s17-03).

[S17-04 · Selección de personajes](VERIFICATION_REPORT.md#s17-04).

[S17-05 · Inventario persistente](VERIFICATION_REPORT.md#s17-05).

[S17-06 · Economía en céntimos](VERIFICATION_REPORT.md#s17-06).

[S17-07 · Movimientos bancarios](VERIFICATION_REPORT.md#s17-07).

[S17-08 · Empleos y turnos](VERIFICATION_REPORT.md#s17-08).

[S17-09 · Intervenciones policiales autorizadas](VERIFICATION_REPORT.md#s17-09).

[S17-10 · Flujo de atención médica](VERIFICATION_REPORT.md#s17-10).

[S17-11 · Organizaciones y miembros](VERIFICATION_REPORT.md#s17-11).

[S17-12 · Bandas y bajas voluntarias](VERIFICATION_REPORT.md#s17-12).

[S17-13 · Propiedades y cambio de titular](VERIFICATION_REPORT.md#s17-13).

[S17-14 · Registro y recuperación en garaje](VERIFICATION_REPORT.md#s17-14).

[S17-15 · Titularidad compartida con garaje](VERIFICATION_REPORT.md#s17-15).

[S17-16 · Compra y cobro en una escritura](VERIFICATION_REPORT.md#s17-16).

[S17-17 · Administración desde el anfitrión](VERIFICATION_REPORT.md#s17-17).

[S17-18 · Permisos antes de ejecutar acciones](VERIFICATION_REPORT.md#s17-18).

[S17-19 · Registro de actividad del conjunto](VERIFICATION_REPORT.md#s17-19).

[S17-20 · Recorrido integrado de roleplay](VERIFICATION_REPORT.md#s17-20).

[S18-01 · Autoridad por frontera](VERIFICATION_REPORT.md#s18-01).

[S18-02 · Validación del protocolo](VERIFICATION_REPORT.md#s18-02).

[S18-03 · Accesos privados y operador](VERIFICATION_REPORT.md#s18-03).

[S18-04 · Uso único de credenciales y mensajes](VERIFICATION_REPORT.md#s18-04).

[S18-05 · Origen y autorización de eventos](VERIFICATION_REPORT.md#s18-05).

[S18-06 · Cuotas y recuperación](VERIFICATION_REPORT.md#s18-06).

[S18-07 · Límites de mensajes y colas](VERIFICATION_REPORT.md#s18-07).

[S18-08 · Rechazos por rol y contexto](VERIFICATION_REPORT.md#s18-08).

[S18-09 · Movimiento autoritativo](VERIFICATION_REPORT.md#s18-09).

[S18-10 · Precondiciones de acciones](VERIFICATION_REPORT.md#s18-10).

[S18-11 · Unicidad de entidades](VERIFICATION_REPORT.md#s18-11).

[S18-12 · Autorización y atomicidad de operaciones](VERIFICATION_REPORT.md#s18-12).

[S18-13 · Origen autoritativo de la réplica](VERIFICATION_REPORT.md#s18-13).

[S18-14 · Renovación e invalidación de sesiones](VERIFICATION_REPORT.md#s18-14).

[S18-15 · Baneos privados con ámbito y vencimiento](VERIFICATION_REPORT.md#s18-15).

[S18-16 · Aplicación y retirada de sanciones](VERIFICATION_REPORT.md#s18-16).

[S18-17 · Eventos de seguridad consultables](VERIFICATION_REPORT.md#s18-17).

[S18-18 · Auditoría de sanciones administrativas](VERIFICATION_REPORT.md#s18-18).

[S18-19 · Aislamiento de recursos](VERIFICATION_REPORT.md#s18-19).

[S18-20 · Acceso a credenciales y exclusión de registros](VERIFICATION_REPORT.md#s18-20).

[S18-21 · Autorización y validación de APIs](VERIFICATION_REPORT.md#s18-21).

[S18-22 · Origen verificable de recursos e invitaciones](VERIFICATION_REPORT.md#s18-22).

[S18-23 · Entorno propio de validación](VERIFICATION_REPORT.md#s18-23).

[S18-24 · Datos generados para el parser de configuración](VERIFICATION_REPORT.md#s18-24).

[S18-25 · Límites del ciclo de serialización](VERIFICATION_REPORT.md#s18-25).

[S18-26 · Entrega de mensajes y transiciones](VERIFICATION_REPORT.md#s18-26).

[S18-27 · Cobertura de valores persistidos](VERIFICATION_REPORT.md#s18-27).

[S18-28 · Revisión de privacidad y controladores](VERIFICATION_REPORT.md#s18-28).

[S19-01 · Comparación reproducible del launcher](VERIFICATION_REPORT.md#s19-01).

[S19-02 · Interfaz de exploración y conexión](VERIFICATION_REPORT.md#s19-02).

[S19-03 · Perfil de rendimiento en Windows](VERIFICATION_REPORT.md#s19-03).

[S19-04 · Sesión de jugador en el launcher](VERIFICATION_REPORT.md#s19-04).

[S19-05 · Perfiles de jugador por cuenta](VERIFICATION_REPORT.md#s19-05).

[S19-06 · Directorio de servidores utilizable](VERIFICATION_REPORT.md#s19-06).

[S19-07 · Búsqueda reproducible](VERIFICATION_REPORT.md#s19-07).

[S19-08 · Filtros de ocupación y texto](VERIFICATION_REPORT.md#s19-08).

[S19-09 · Favoritos persistentes](VERIFICATION_REPORT.md#s19-09).

[S19-10 · Historial local de conexiones](VERIFICATION_REPORT.md#s19-10).

[S19-11 · Conexión rápida persistente](VERIFICATION_REPORT.md#s19-11).

[S19-12 · Conexión directa al dedicado](VERIFICATION_REPORT.md#s19-12).

[S19-13 · Invitación al destino seleccionado](VERIFICATION_REPORT.md#s19-13).

[S19-14 · Admisión a servidor privado](VERIFICATION_REPORT.md#s19-14).

[S19-15 · Presencia y transición a desconectado](VERIFICATION_REPORT.md#s19-15).

[S19-16 · Ping observado de la sesión activa](VERIFICATION_REPORT.md#s19-16).

[S19-17 · Ocupación actualizada](VERIFICATION_REPORT.md#s19-17).

[S19-18 · Selección de idioma del servidor](VERIFICATION_REPORT.md#s19-18).

[S19-19 · Navegación por categorías](VERIFICATION_REPORT.md#s19-19).

[S19-20 · Actualización automática según política](VERIFICATION_REPORT.md#s19-20).

[S19-21 · Integridad de la versión activa](VERIFICATION_REPORT.md#s19-21).

[S19-22 · Reanudación con verificación](VERIFICATION_REPORT.md#s19-22).

[S19-23 · Recuperación de una versión válida](VERIFICATION_REPORT.md#s19-23).

[S19-24 · Caché de descargas](VERIFICATION_REPORT.md#s19-24).

[S19-25 · Diagnósticos de conexión y actualización](VERIFICATION_REPORT.md#s19-25).

[S19-26 · Preferencias de sesión persistentes](VERIFICATION_REPORT.md#s19-26).

[S19-27 · Teclado, foco y nombres accesibles](VERIFICATION_REPORT.md#s19-27).

[S19-28 · Firma de versiones de Windows](VERIFICATION_REPORT.md#s19-28).

[S19-29 · Tráfico de actualizaciones parciales](VERIFICATION_REPORT.md#s19-29).

[S20-01 · Registro y visibilidad inicial](VERIFICATION_REPORT.md#s20-01).

[S20-02 · Renovación autenticada](VERIFICATION_REPORT.md#s20-02).

[S20-03 · Vigencia del anuncio](VERIFICATION_REPORT.md#s20-03).

[S20-04 · Ocupación y privacidad del jugador](VERIFICATION_REPORT.md#s20-04).

[S20-05 · Metadatos persistentes del anuncio](VERIFICATION_REPORT.md#s20-05).

[S20-06 · Etiquetas públicas](VERIFICATION_REPORT.md#s20-06).

[S20-07 · Idiomas publicados](VERIFICATION_REPORT.md#s20-07).

[S20-08 · Regiones del directorio](VERIFICATION_REPORT.md#s20-08).

[S20-09 · Búsqueda por términos](VERIFICATION_REPORT.md#s20-09).

[S20-10 · Paginación estable](VERIFICATION_REPORT.md#s20-10).

[S20-11 · Filtros combinados](VERIFICATION_REPORT.md#s20-11).

[S20-12 · Descubrimiento privado separado](VERIFICATION_REPORT.md#s20-12).

[S20-13 · Invitación vinculada al dedicado](VERIFICATION_REPORT.md#s20-13).

[S20-14 · API v1 y clientes propios](VERIFICATION_REPORT.md#s20-14).

[S20-15 · Límites del servicio HTTP](VERIFICATION_REPORT.md#s20-15).

[S20-16 · Identidad de la publicación](VERIFICATION_REPORT.md#s20-16).

[S20-17 · Integridad de los campos del anuncio](VERIFICATION_REPORT.md#s20-17).

[S20-18 · Vigencia de la caché pública](VERIFICATION_REPORT.md#s20-18).

[S20-19 · Salud y métricas del descubrimiento](VERIFICATION_REPORT.md#s20-19).

[S20-20 · Capacidad y arquitectura del directorio](VERIFICATION_REPORT.md#s20-20).

**20 de diciembre de 2026 · Bloque 3 verificado.** La auditoría aprobó `53f5ee7` tras corregir eventos Lua y reanudación y separación de voz. Se verificaron los 118 requisitos y los 12 controles. [Acta y resultados](VERIFICATION_REPORT.md#acta-de-cierre-del-bloque-03). El bloque 4 continúa sin iniciar.

**16 de diciembre de 2026 · Entrada del bloque 3.** Se cotejaron los 118 criterios con
los apartados 11 a 15 del plan. Se archivó el cierre anterior y se comprobaron
SDK, perfilado y almacenamiento. [Registro](VERIFICATION_REPORT.md#entrada-del-bloque-03).

[S11-01 · Inventario de contratos Lua](VERIFICATION_REPORT.md#s11-01).

[S11-02 · Conversión de recursos Lua](VERIFICATION_REPORT.md#s11-02).

[S11-03 · Diagnóstico de manifiestos literales](VERIFICATION_REPORT.md#s11-03).

[S11-04 · Validación nativa en ambos contextos](VERIFICATION_REPORT.md#s11-04).

[S11-05 · Entradas de servidor en orden](VERIFICATION_REPORT.md#s11-05).

[S11-06 · Entradas de cliente aisladas](VERIFICATION_REPORT.md#s11-06).

[S11-07 · Módulos compartidos antes de cada lado](VERIFICATION_REPORT.md#s11-07).

[S11-08 · Dependencias en el destino](VERIFICATION_REPORT.md#s11-08).

[S11-09 · Exports declarados de cliente](VERIFICATION_REPORT.md#s11-09).

[S11-10 · Exports declarados de servidor](VERIFICATION_REPORT.md#s11-10).

[S11-11 · Archivos declarados de recursos](VERIFICATION_REPORT.md#s11-11).

[S11-12 · Carga aislada de ui_page](VERIFICATION_REPORT.md#s11-12).

[S11-13 · Configuración Lua y valores predeterminados](VERIFICATION_REPORT.md#s11-13).

[S11-14 · Eventos migrados en cliente y servidor](VERIFICATION_REPORT.md#s11-14).

[S11-15 · Callbacks migrados por dependencia](VERIFICATION_REPORT.md#s11-15).

[S11-16 · Comandos migrados por contexto](VERIFICATION_REPORT.md#s11-16).

[S11-17 · Estado de recursos migrados](VERIFICATION_REPORT.md#s11-17).

[S11-18 · Inventario de llamadas compatibles](VERIFICATION_REPORT.md#s11-18).

[S11-19 · Diferencias de compatibilidad por llamada](VERIFICATION_REPORT.md#s11-19).

[S11-20 · Funciones dependientes del adaptador](VERIFICATION_REPORT.md#s11-20).

[S11-21 · Origen de dependencias ausentes](VERIFICATION_REPORT.md#s11-21).

[S11-22 · Cambios necesarios por recurso](VERIFICATION_REPORT.md#s11-22).

[S11-23 · Revisión de permisos y archivos](VERIFICATION_REPORT.md#s11-23).

[S11-24 · Incompatibilidades funcionales](VERIFICATION_REPORT.md#s11-24).

[S11-25 · Caso 1 de migración · consulta de roles](VERIFICATION_REPORT.md#s11-25).

[S11-26 · Caso 2 de migración · registro de respuestas](VERIFICATION_REPORT.md#s11-26).

[S11-27 · Caso 3 de migración · utilidades para consumidores](VERIFICATION_REPORT.md#s11-27).

[S11-28 · Caso 4 de migración · consumo de inventario](VERIFICATION_REPORT.md#s11-28).

[S11-29 · Caso 5 de migración · acceso a datos](VERIFICATION_REPORT.md#s11-29).

[S11-30 · Criterio de compatibilidad por caso](VERIFICATION_REPORT.md#s11-30).

[S11-31 · Medición de esfuerzo de migración](VERIFICATION_REPORT.md#s11-31).

[S12-01 · Descubrimiento automático](VERIFICATION_REPORT.md#s12-01).

[S12-02 · Validación antes del inicio](VERIFICATION_REPORT.md#s12-02).

[S12-03 · Resolución del grafo de recursos](VERIFICATION_REPORT.md#s12-03).

[S12-04 · Restricciones de versión](VERIFICATION_REPORT.md#s12-04).

[S12-05 · Inicio ordenado](VERIFICATION_REPORT.md#s12-05).

[S12-06 · Activación y registros](VERIFICATION_REPORT.md#s12-06).

[S12-07 · Parada individual](VERIFICATION_REPORT.md#s12-07).

[S12-08 · Reinicio individual](VERIFICATION_REPORT.md#s12-08).

[S12-09 · Recarga de una rama](VERIFICATION_REPORT.md#s12-09).

[S12-10 · Instalación en carpeta nueva](VERIFICATION_REPORT.md#s12-10).

[S12-11 · Actualización y versión activa](VERIFICATION_REPORT.md#s12-11).

[S12-12 · Desinstalación sin pérdida de archivos](VERIFICATION_REPORT.md#s12-12).

[S12-13 · Validación de contenido antes de iniciar](VERIFICATION_REPORT.md#s12-13).

[S12-14 · Estado y tareas aislados](VERIFICATION_REPORT.md#s12-14).

[S12-15 · Ajustes y valores predeterminados](VERIFICATION_REPORT.md#s12-15).

[S12-16 · Permisos efectivos por contexto](VERIFICATION_REPORT.md#s12-16).

[S12-17 · Presupuesto de CPU](VERIFICATION_REPORT.md#s12-17).

[S12-18 · Memoria por máquina Lua](VERIFICATION_REPORT.md#s12-18).

[S12-19 · Persistencia del error](VERIFICATION_REPORT.md#s12-19).

[S12-20 · Recuperación explícita](VERIFICATION_REPORT.md#s12-20).

[S12-21 · Diagnóstico operativo](VERIFICATION_REPORT.md#s12-21).

[S12-22 · Firma e integridad de paquetes](VERIFICATION_REPORT.md#s12-22).

[S12-23 · Fallo inyectado en el dedicado](VERIFICATION_REPORT.md#s12-23).

[S12-24 · Matriz de fallos y recuperación](VERIFICATION_REPORT.md#s12-24).

[S13-01 · Registro modular](VERIFICATION_REPORT.md#s13-01).

[S13-02 · Identificadores explícitos](VERIFICATION_REPORT.md#s13-02).

[S13-03 · Validación previa de argumentos](VERIFICATION_REPORT.md#s13-03).

[S13-04 · Validación del retorno](VERIFICATION_REPORT.md#s13-04).

[S13-05 · Tipos del contrato](VERIFICATION_REPORT.md#s13-05).

[S13-06 · Catálogo reproducible](VERIFICATION_REPORT.md#s13-06).

[S13-07 · Versión y cambio de contrato](VERIFICATION_REPORT.md#s13-07).

[S13-08 · Permiso de invocación](VERIFICATION_REPORT.md#s13-08).

[S13-09 · Errores de invocación contenidos](VERIFICATION_REPORT.md#s13-09).

[S13-10 · Compatibilidad del contrato](VERIFICATION_REPORT.md#s13-10).

[S13-11 · Contextos autorizados](VERIFICATION_REPORT.md#s13-11).

[S13-12 · Invocación desde Lua](VERIFICATION_REPORT.md#s13-12).

[S13-13 · Interfaz alternativa JSON](VERIFICATION_REPORT.md#s13-13).

[S13-14 · Separación por procedencia](VERIFICATION_REPORT.md#s13-14).

[S13-15 · Procedencia comprobable](VERIFICATION_REPORT.md#s13-15).

[S14-01 · Renderizado HTML](VERIFICATION_REPORT.md#s14-01).

[S14-02 · Estilos calculados](VERIFICATION_REPORT.md#s14-02).

[S14-03 · Interacción JavaScript](VERIFICATION_REPORT.md#s14-03).

[S14-04 · Compilación TypeScript y ejecución](VERIFICATION_REPORT.md#s14-04).

[S14-05 · React opcional](VERIFICATION_REPORT.md#s14-05).

[S14-06 · Puente NUI con Lua del cliente](VERIFICATION_REPORT.md#s14-06).

[S14-07 · Orden y tipos del puente](VERIFICATION_REPORT.md#s14-07).

[S14-08 · Resultados y fallos de callbacks](VERIFICATION_REPORT.md#s14-08).

[S14-09 · Transferencia y devolución del foco](VERIFICATION_REPORT.md#s14-09).

[S14-10 · Apertura y actualización de ventanas](VERIFICATION_REPORT.md#s14-10).

[S14-11 · Ciclo de vida de la interfaz](VERIFICATION_REPORT.md#s14-11).

[S14-12 · Rutas de archivos declarados](VERIFICATION_REPORT.md#s14-12).

[S14-13 · Aislamiento entre interfaces](VERIFICATION_REPORT.md#s14-13).

[S14-14 · Origen y navegación del puente](VERIFICATION_REPORT.md#s14-14).

[S14-15 · Permisos de interfaz](VERIFICATION_REPORT.md#s14-15).

[S14-16 · Inspección y prueba del SDK](VERIFICATION_REPORT.md#s14-16).

[S14-17 · Traza de diagnóstico](VERIFICATION_REPORT.md#s14-17).

[S14-18 · Recarga con reversión y nueva sesión](VERIFICATION_REPORT.md#s14-18).

[S14-19 · Comparativa de ejecución NUI](VERIFICATION_REPORT.md#s14-19).

[S14-20 · Plataformas y API de interfaz](VERIFICATION_REPORT.md#s14-20).

[S14-21 · Memoria privada de las interfaces](VERIFICATION_REPORT.md#s14-21).

[S14-22 · Licencias de anfitriones NUI](VERIFICATION_REPORT.md#s14-22).

[S14-23 · Terminal independiente](VERIFICATION_REPORT.md#s14-23).

[S14-24 · Inventario con límites](VERIFICATION_REPORT.md#s14-24).

[S14-25 · Indicadores del recorrido](VERIFICATION_REPORT.md#s14-25).

[S14-26 · Teléfono simulado](VERIFICATION_REPORT.md#s14-26).

[S14-27 · Menú de moderación](VERIFICATION_REPORT.md#s14-27).

[S14-28 · Selección de personajes](VERIFICATION_REPORT.md#s14-28).

[S14-29 · Garaje del personaje activo](VERIFICATION_REPORT.md#s14-29).

[S14-30 · Banco de prueba](VERIFICATION_REPORT.md#s14-30).

[S15-01 · Audio de proximidad](VERIFICATION_REPORT.md#s15-01).

[S15-02 · Miembros del canal privado](VERIFICATION_REPORT.md#s15-02).

[S15-03 · Sintonía de radio](VERIFICATION_REPORT.md#s15-03).

[S15-04 · Pulsar para hablar](VERIFICATION_REPORT.md#s15-04).

[S15-05 · Silencio local y por participante](VERIFICATION_REPORT.md#s15-05).

[S15-06 · Volumen por participante](VERIFICATION_REPORT.md#s15-06).

[S15-07 · Entrada de audio seleccionada](VERIFICATION_REPORT.md#s15-07).

[S15-08 · Salida de audio seleccionada](VERIFICATION_REPORT.md#s15-08).

[S15-09 · Compresión y calidad de audio](VERIFICATION_REPORT.md#s15-09).

[S15-10 · Latencia local de extremo a extremo](VERIFICATION_REPORT.md#s15-10).

[S15-11 · Reproducción con retardo variable](VERIFICATION_REPORT.md#s15-11).

[S15-12 · Continuidad tras pérdida](VERIFICATION_REPORT.md#s15-12).

[S15-13 · Permisos de voz](VERIFICATION_REPORT.md#s15-13).

[S15-14 · Cuotas y moderación](VERIFICATION_REPORT.md#s15-14).

[S15-15 · Comparación con PCM y licencia](VERIFICATION_REPORT.md#s15-15).

[S15-16 · Prototipo aislado de túnel](VERIFICATION_REPORT.md#s15-16).

[S15-17 · Decisiones de audio](VERIFICATION_REPORT.md#s15-17).

[S15-18 · Sincronización concurrente](VERIFICATION_REPORT.md#s15-18).

**15 de diciembre de 2026 · Bloque 2 verificado.** Los 178 requisitos de S06–S10
y los 12 controles quedan vinculados al [acta](VERIFICATION_REPORT.md#acta-de-cierre-del-bloque-02).
La revisión `46300da` resuelve ambos hallazgos de Lua. Pasaron las suites de Windows
y Ubuntu, la matriz de 50 pruebas en cinco iteraciones y el ensayo de 500 observadores.
El bloque 3 continúa sin iniciar.

Base revisada `6c49a27`. La auditoría de referencia contrastó código, revisiones fijadas,
pruebas y evidencia de ejecución. El diagnóstico público describe VIMP y sus límites.
[Auditoría técnica](TECHNICAL-AUDIT.md) · [Hoja de ruta](ROADMAP.md).

El [inventario por bloques](BLOCK_STATUS.md) fija la línea base y distingue las
capacidades comprobadas de las pendientes. El [registro de procedencia](../THIRD_PARTY.md)
identifica el material incorporado y los avisos aplicables.

El bloque 1 conserva su acta archivada. El [informe de verificación](VERIFICATION_REPORT.md)
recoge la auditoría independiente, la evidencia por revisión y los pendientes. Las
[acciones de reanudación](NEXT_ACTIONS.md) mantienen su orden de ejecución.

S04-19 avanzó con el [catálogo funcional de VIMP](BLOCK_01_CATALOG.md). La auditoría
encontró dos fallos reproducibles en el alcance de la verificación, la ausencia de archivos
de procedencia en el paquete y una lectura bloqueada durante la emisión de invitaciones
en Windows. [Evidencia y correcciones](VERIFICATION_REPORT.md).

El bloque 1 cerró con 60 requisitos y 12 controles verificados después de la aprobación
independiente y de la CI satisfactoria del mismo SHA. La puerta de VIMP registra el cierre
en el historial antes de permitir el avance. [Acta de cierre](VERIFICATION_REPORT.md).

El bloque 2 comienza por la arquitectura de VIMP. El [informe de entrada](VERIFICATION_REPORT.md#bloque-2-revisión-de-entrada)
fija los cinco apartados, la línea base de pruebas y el primer criterio de aislamiento.

En `S06`, CTest ejecuta protocolo y SQLite sin iniciar el transporte. El dedicado pasó
su prueba con un adaptador alternativo. El almacén acepta envíos mientras entrega
resultados y conserva cuota y orden de los pendientes. [Evidencia de arquitectura](VERIFICATION_REPORT.md#arquitectura-pruebas-aisladas-y-adaptador-alternativo).

El dedicado mide el tick completo a 30 Hz y registra el tiempo de publicación de
estado. Doce ejecuciones con 16 y 500 observadores sumaron 2.120 ticks sin plazos
incumplidos. Lua siguió avanzando cuando un proceso externo bloqueó cuatro
escrituras SQLite. [Medición](BENCHMARK_RESULTS.md#resultados-de-12-ejecuciones-en-windows) ·
[Regresión de contención](VERIFICATION_REPORT.md#progreso-del-tick-durante-la-contención-de-sqlite).

El inventario de compatibilidad conserva las rutas de capacidades, instantáneas
compactas y Lua por CLI. Pasaron las pruebas en ambas direcciones entre la
rama principal y la Alpha pública 0.1.10. El envío fragmentado comparte el
registro de revisión y refresco entre las vistas globales y espaciales.
[Consumidores y regresiones](VERIFICATION_REPORT.md#consumidores-de-las-rutas-de-compatibilidad).
La medición de memoria con el puerto Lua registró el conjunto residente y la
memoria privada del proceso del dedicado en tres ejecuciones con 16 observadores
y tres con 500. Otras tres ejecuciones con 500 observadores midieron el mismo
proceso con el mundo vacío. [Línea base de memoria](BENCHMARK_RESULTS.md#memoria-del-dedicado-con-lua-y-hasta-500-observadores).

En `S06-19`, el historial de pings del dedicado se ajusta al intervalo y
al plazo configurados. Con 500 observadores, la mediana del pico privado
bajó 432 KiB y se cumplieron los plazos de los 2.240 ticks medidos.
[Perfil de asignaciones y comparación](BENCHMARK_RESULTS.md#s06-19--asignaciones-de-500-conexiones-y-comparación-antes-y-después).
El dedicado mantuvo sus sesiones y recuperó la publicación de estado tras
un bloqueo temporal de lectura en Windows. [Perfil durante la contención](BENCHMARK_RESULTS.md#publicación-de-estado-con-un-lector-concurrente).
El dedicado y la consola cliente comunican la solicitud de cierre mediante
una bandera atómica sin bloqueo. Se comprobó el cierre con Ctrl+C en dos
consolas aisladas de Windows. [Revisión de concurrencia](VERIFICATION_REPORT.md#cierre-por-señal-y-rutas-concurrentes).
En un mismo dedicado, seis lotes de 500 observadores dejaron cero
objetos UDP, nodos de sesión e historiales de ping vivos al final de cada
espera de limpieza. [Ciclos y muestras de memoria](BENCHMARK_RESULTS.md#ciclos-de-conexión-y-limpieza-en-el-mismo-dedicado).
El perfil por fase identificó que la recepción y el despacho concentran
el p99 del tick con 500 observadores. La codificación en un solo búfer
redujo el tiempo por mensaje en el banco aislado y se conservó la
comparación del tick completo. [Mediciones](BENCHMARK_RESULTS.md#perfil-por-fase-y-coste-de-codificación).
La entrada al motor de red comprobó sesiones UDP, publicación autoritativa,
compatibilidad con la Alpha pública y el banco de cuatro tipos de mensajes.
[Evidencia de entrada](VERIFICATION_REPORT.md#entrada-a-la-verificación-del-motor-de-red).
El dedicado selecciona la compresión de fragmentos por destinatario y por
carga. El primer estado de la prueba UDP pasó de 52 a 33 bytes con la
misma vista en el cliente. [Medición y límites](BENCHMARK_RESULTS.md#compresión-negociada-por-udp).
Las pruebas UDP confirmaron el orden de los eventos fiables tras pérdida y
la llegada invertida de datagramas con retardo inducido. [Casos de transporte](VERIFICATION_REPORT.md#transporte-fiable-y-no-fiable-bajo-pérdida-y-retardo).
Los fragmentos de mundo usan una prioridad de transporte inferior a la de
los mensajes de control. La prueba verificó el evento fiable y el ping
mientras se aplazaban fragmentos. [Resultado bajo saturación](BENCHMARK_RESULTS.md#prioridad-bajo-saturación-de-fragmentos).
El reensamblado descarta rangos y sesiones incompatibles sin perder una
vista válida que se está reuniendo. [Pruebas de límites](VERIFICATION_REPORT.md#límites-del-reensamblado-de-mundo).
Tras un retraso registrado en Windows CI, la publicación periódica de
estado pasó a un trabajador con una actualización pendiente. El bucle
recoge sus resultados y el cierre publica el estado fuera de línea al
terminar el trabajador. [Evidencia de la revisión](BENCHMARK_RESULTS.md#publicación-de-estado-con-un-lector-concurrente).
Al restablecer el ancho de banda tras saturar la réplica, el cliente reunió
la vista actualizada de 64 entidades en la misma sesión.
[Prueba de recuperación](BENCHMARK_RESULTS.md#recuperación-al-restablecer-el-ancho-de-banda).
Se midió la recuperación diferenciada de eventos fiables, sondas no
fiables e instantáneas completas tras pérdida de envío controlada.
[Mediciones por clase](BENCHMARK_RESULTS.md#recuperación-por-clase-con-pérdida-controlada).
El cliente incorpora reintentos opcionales después de un corte en una
sesión pública. Las pruebas verificaron la nueva sesión, la cancelación
y la reconexión de la consola a otro proceso dedicado.
[Evidencia de reconexión](VERIFICATION_REPORT.md#reconexión-automática-del-cliente).
El dedicado puede restaurar la sesión pública o privada, junto con la
entidad y el asiento autorizados, mediante una credencial temporal que
se rota al reanudar. [Pruebas de restauración](VERIFICATION_REPORT.md#restauración-autorizada-de-la-sesión).
El cliente puede estimar el desfase de su reloj monotónico respecto del
dedicado mediante las marcas negociadas de heartbeat. Se verificó con
desfases conocidos y con retardo inducido en UDP.
[Medición de reloj](VERIFICATION_REPORT.md#desfase-de-reloj-bajo-retardo).
El cliente ajusta el margen de interpolación bajo retardo sostenido y reanuda
el movimiento desde la última posición mostrada después de una pausa.
La prueba UDP también verifica la posición predicha antes de confirmar el movimiento.
[Mediciones de interpolación](VERIFICATION_REPORT.md#interpolación-con-latencia-variable) ·
[Evidencia de predicción y reconciliación](VERIFICATION_REPORT.md#predicción-local-y-reconciliación).
La réplica negociada puede enviar solo los cambios respecto de la última vista completa.
Con 24 entidades y un cambio, una actualización bajó de 463 a 58 bytes VIMP.
El cliente recuperó la vista en la misma sesión tras perder la referencia.
[Escenario de ahorro y recuperación](VERIFICATION_REPORT.md#ahorro-delta-y-recuperación-de-la-referencia).
El dedicado admite una cadencia opcional de reposo y recupera la frecuencia
activa con la primera conexión. Las seis mediciones del puerto con Lua
y hasta 500 bots completaron 1.155 ticks dentro de sus plazos.
[Cadencia medida en ambos modos](BENCHMARK_RESULTS.md#cadencia-adaptable-del-dedicado).
Las pruebas de relevancia comprobaron el cruce de área y el cambio de suscripción
al ocupar un asiento con el mundo inmóvil. Los latidos ahora toleran una cola de
envío llena y mantienen el plazo de inactividad.
[Cambios de suscripción](VERIFICATION_REPORT.md#relevancia-suscripción-y-cruce-de-área) ·
[Congestión en latidos](VERIFICATION_REPORT.md#latidos-con-la-cola-de-transporte-llena).
El banco de relevancia comprobó las mismas vistas con índice y búsqueda completa.
El índice redujo el coste por consulta en el mundo disperso de 1.024 entidades.
[Resultados por tamaño y densidad](BENCHMARK_RESULTS.md#coste-de-consultar-la-partición-espacial).
Las pruebas UDP comprobaron que un cambio se entrega al observador que lo
tiene en su área mientras la vista distante conserva su secuencia anterior.
[Verificación de la entrega selectiva](VERIFICATION_REPORT.md#relevancia-suscripción-y-cruce-de-área).
El presupuesto de réplica reserva la actualización completa por conexión.
La prueba conservó el evento fiable y los latidos mientras la vista agotaba su
cuota, y recibió el cambio al empezar la ventana siguiente.
[Prueba bajo presupuesto](BENCHMARK_RESULTS.md#presupuesto-de-réplica-con-tráfico-crítico).
Los rechazos y cierres conservan el motivo y los códigos que entrega el
dedicado. El cliente identifica el vencimiento local y el dedicado registra
los aplazamientos de la réplica.
[Diagnósticos verificados](VERIFICATION_REPORT.md#diagnóstico-de-rechazos-cortes-y-congestión).
El cliente de consola muestra estadísticas periódicas durante la sesión.
Las pruebas contrastaron el RTT, los contadores y la última vista con los
mensajes observados por el cliente y el dedicado.
[Verificación de estadísticas](VERIFICATION_REPORT.md#estadísticas-de-red-durante-la-sesión).
El apartado de red completó sus 33 criterios. La auditoría con revisiones
fijadas midió un perfil UDP común y el banco reúne las condiciones y
mediciones de los incrementos del apartado.
[Perfil de VIMP](BENCHMARK_RESULTS.md#perfil-udp-con-cuatro-jugadores-inmóviles) ·
[Reproducción de las pruebas](BENCHMARK_RESULTS.md#reproducción-de-la-verificación-de-red).
Las pruebas de sincronización verificaron el alta, movimiento y retirada de
avatares en su área. Un observador independiente comprobó el estado del
vehículo antes y después de un corte durante la entrada de un pasajero.
[Evidencia de jugadores y vehículos](VERIFICATION_REPORT.md#alta-movimiento-y-retirada-de-jugadores).

El adaptador simulado de VIMP permite cambiar el estado de un peatón incluso
fuera del área visible. Al volver, el cliente recibe el estado vigente con el
mismo identificador. [Pruebas de continuidad](VERIFICATION_REPORT.md#peatones-entre-zonas).

Los NPC del adaptador simulado pueden trabajar, conversar y volver al reposo.
La proyección por capacidad conserva los estados reconocidos en una vista mixta.
[Estados independientes para NPC](VERIFICATION_REPORT.md#actividades-de-npc).

El escenario `MockTraffic` mueve vehículos en rutas lineales con duración
individual y retira cada ID al finalizar el trayecto. Admite hasta 32
trayectos simultáneos dentro de la capacidad del mundo.
[Ciclo de vida del tráfico simulado](VERIFICATION_REPORT.md#tráfico-simulado).

El dedicado conserva la actividad de cada agente policial durante el traspaso
entre dos zonas de interés.
[Agentes según la zona de cada observador](VERIFICATION_REPORT.md#agentes-por-zona).

Los animales simulados cambian de actividad al caminar, pastar, correr y
detenerse. Cada ID mantiene una actividad independiente.
[Movimiento y actividad de animales](VERIFICATION_REPORT.md#animales-simulados).

El almacén conserva el estado como componente opcional y lo libera al volver
al reposo. El cliente muestra la actividad de los objetos de su área.
[Objetos activos por zona](VERIFICATION_REPORT.md#objetos-activos).

El escenario simulado identifica cada prop por ID y generación y comprueba
el alcance de la interacción antes de abrir o cerrar la instancia elegida.
[Interacción dirigida por ID de prop](VERIFICATION_REPORT.md#interacción-con-props).

El ensamblador mantiene la posición y la actividad de cada ID en la misma
secuencia aunque lleguen actualizaciones antiguas.
[Estados en movimiento con deltas retrasados](VERIFICATION_REPORT.md#estados-en-movimiento).

Los clientes nuevos y existentes muestran el mismo catálogo estático incluso
cuando abarca varios fragmentos.
[Alta y coherencia de entidades estáticas](VERIFICATION_REPORT.md#entidades-estáticas).

VIMP guarda las entidades elegidas en una base SQLite independiente. El
dedicado permite cargar el estado al iniciar con `--restore-world`.
[Restauración transaccional de entidades](VERIFICATION_REPORT.md#recuperación-de-entidades).

El adaptador caduca entidades por ID y generación según un reloj monotónico.
El dedicado procesa los vencimientos antes de simular el mundo en cada tick.
[Alta y vencimiento de entidades temporales](VERIFICATION_REPORT.md#entidades-temporales).

El gesto y su fase se transmiten sin sustituir la actividad del actor.
La caché separa las vistas cuando difiere la capacidad de ver gestos.
[Animación y fase por observador](VERIFICATION_REPORT.md#animaciones-simuladas).

El dedicado deriva la marcha de pasos aceptados y el estado a bordo de la
plaza asignada. El cliente conserva la identidad del avatar al cambiar de modo.
[Transiciones de marcha y asientos](VERIFICATION_REPORT.md#movimiento-del-avatar).

VIMP valida la salud en el adaptador, al decodificar y al restaurar una
copia SQLite. La actividad y el gesto se mantienen al cambiar la salud.
[Salud validada y recuperada](VERIFICATION_REPORT.md#salud-de-actores).

El adaptador permite equipar mochila y radio, juntas o por separado.
Una entidad conserva su equipo al cambiar de zona y al restaurar su copia.
[Equipamiento por zona y persistencia](VERIFICATION_REPORT.md#equipamiento-simulado).

El cliente solicita un gesto y el dedicado identifica al actor por su sesión.
La entrega fiable tiene una secuencia independiente por observador.
[Orden de acciones autorizadas](VERIFICATION_REPORT.md#acciones-de-avatar).

El adaptador valida los daños numéricos antes de aplicar una reducción
de salud. Solo el estado resultante se envía a los observadores.
[Daños simulados y coherencia entre clientes](VERIFICATION_REPORT.md#daños-simulados).

La visibilidad y el viento se replican incluso si no cambian las entidades.
Cada conexión recibe la revisión vigente al incorporarse.
[Condiciones ambientales entre zonas](VERIFICATION_REPORT.md#condiciones-ambientales).

El servidor fija el origen del día simulado y su ritmo. El cliente usa el
desfase estimado del reloj del dedicado para calcular la hora local del mundo.
[Hora compartida y entradas escalonadas](VERIFICATION_REPORT.md#hora-del-mundo).

Cada cliente recibe el clima de la última revisión. Una variación de
intensidad no altera el viento ni la visibilidad configurados por separado.
[Clima e intensidad por revisión](VERIFICATION_REPORT.md#clima-simulado).

El cliente solicita abrir o cerrar un prop. El servidor comprueba el alcance
y comunica la identidad del actor solo a quien comparte la vista de ambos.
[Interacciones entre actor y prop](VERIFICATION_REPORT.md#interacciones-con-participantes).

S08-24 distribuye eventos fiables por suscripción y visibilidad del origen.
[Eventos globales y por entidad](VERIFICATION_REPORT.md#eventos-del-mundo).

S08-25 vuelve a validar sesión y conexión del conductor al consumir cada orden pendiente.
[Propiedad de movimiento](VERIFICATION_REPORT.md#propiedad-de-movimiento).

S08-26 verifica la continuidad de la posición y del asiento de pasajero durante el relevo.
[Relevo con pasajero](VERIFICATION_REPORT.md#relevo-con-pasajero).

S08-27 comprueba la entrada y retirada espacial con tres clientes y pérdida de una actualización.
[Altas y bajas espaciales](VERIFICATION_REPORT.md#altas-y-bajas-espaciales).

S08-28 comprueba la recuperación de un NPC tras cambios fuera de la vista.
[Reentrada con estado vigente](VERIFICATION_REPORT.md#reentrada-con-estado-vigente).

S08-29 mide la selección de tres entidades entre 1024 durante 128 vistas consecutivas.
[Presupuesto de prioridades](VERIFICATION_REPORT.md#presupuesto-de-prioridades).

S08-30 comprueba el reciclaje de una plaza con todos los componentes opcionales del actor.
[Reutilización limpia](VERIFICATION_REPORT.md#reutilización-limpia).

S08-31 cubre activación, cambios de actividad válidos, vencimiento y retirada.
[Transiciones del ciclo de vida](VERIFICATION_REPORT.md#transiciones-del-ciclo-de-vida).

S08-32 contrasta una conexión nueva con la reanudación de una sesión reservada.
[Identidad de red al reconectar](VERIFICATION_REPORT.md#identidad-de-red-al-reconectar).

S08-33 verifica el estado inicial de observadores tardíos y la recepción de cambios posteriores.
[Estado inicial y cambios confirmados](VERIFICATION_REPORT.md#estado-inicial-y-cambios-confirmados).

S08-34 verifica el orden de aplicación de dos escrituras opuestas sobre la misma puerta.
[Órdenes incompatibles sobre una puerta](VERIFICATION_REPORT.md#conflictos-sobre-una-puerta).

S08-35 valida la recuperación del último guardado correcto tras reiniciar el servidor.
[Recuperación del mundo persistente](VERIFICATION_REPORT.md#recuperación-del-mundo-persistente).

S08-36 invalida ocupantes y reservas si el adaptador retira un vehículo.
[Retirada con ocupantes](VERIFICATION_REPORT.md#retirada-con-ocupantes).

S08-37 contrasta vistas simultáneas de jugadores, observadores y clientes con capacidades distintas.
[Visibilidad por sesión](VERIFICATION_REPORT.md#visibilidad-por-sesión).

S08-38 verifica ocupación exclusiva y continuidad del mundo ante peticiones simultáneas y desconexión.
[Consistencia concurrente](VERIFICATION_REPORT.md#consistencia-concurrente).

S08-39 enlaza cada criterio funcional de sincronización con una prueba del adaptador simulado.
[Matriz de simulación](VERIFICATION_REPORT.md#matriz-de-simulación).

S08-40 finaliza las 40 comprobaciones del mundo con una comparación del filtrado espacial.
[Estabilidad en el límite de zona](VERIFICATION_REPORT.md#estabilidad-en-el-límite-de-zona).

S09-01 incorpora la retirada de vehículos por ID y limpia las referencias externas en el siguiente tick.
[Retirada de flota](VERIFICATION_REPORT.md#retirada-de-flota).

S09-02 asocia cada plaza SQLite a una entidad viva sin renumerar al retirar otra.
[Identidad de flota persistente](VERIFICATION_REPORT.md#identidad-de-flota-persistente).

S09-03 replica rumbo, cabeceo y balanceo junto a la posición en vistas completas y deltas.
[Posición y orientación de vehículos](VERIFICATION_REPORT.md#posición-y-orientación-de-vehículos).

S09-04 transmite la rapidez del vehículo en centímetros por segundo a clientes compatibles.
[Velocidad autoritativa](VERIFICATION_REPORT.md#velocidad-autoritativa).

S09-05 integra aceleración constante, conserva fracciones de velocidad entre ticks y limita el tramo acelerado al alcanzar 150 m/s.
[Aceleración simulada](VERIFICATION_REPORT.md#aceleración-simulada).

S09-06 aplica el rumbo de cada paso validado del conductor sin alterar el cabeceo y el balanceo.
[Rumbo y trayectoria](VERIFICATION_REPORT.md#rumbo-y-trayectoria).

S09-07 calcula la distancia hasta detenerse sin invertir la marcha cuando la frenada termina entre dos ticks.
[Frenado simulado](VERIFICATION_REPORT.md#frenado-simulado).

S09-08 replica el estado del motor y reconcilia los pasos del conductor cuando está apagado.
[Encendido y apagado](VERIFICATION_REPORT.md#encendido-y-apagado).

S09-09 contabiliza un mililitro por diez metros de recorrido con motor encendido y conserva la distancia parcial entre pasos.
[Consumo y reposición](VERIFICATION_REPORT.md#consumo-y-reposición).

S09-10 acumula daño validado por vehículo e impide encender un motor inutilizado.
[Daño de vehículos](VERIFICATION_REPORT.md#daño-de-vehículos).

S09-11 sincroniza cuatro puertas por vehículo con una máscara validada.
[Puertas independientes](VERIFICATION_REPORT.md#puertas-independientes).

S09-12 separa la apertura de cada ventana de las puertas y de los demás vehículos.
[Ventanas independientes](VERIFICATION_REPORT.md#ventanas-independientes).

S09-13 valida el titular del asiento activo para las órdenes de luces en la API del servidor y replica cuatro indicadores.
[Luces y autoridad](VERIFICATION_REPORT.md#luces-y-autoridad).

S09-14 replica el daño y la recuperación de cada una de las cuatro ruedas por entidad.
[Estado de las ruedas](VERIFICATION_REPORT.md#estado-de-las-ruedas).

S09-15 sincroniza alerón, portaequipajes, faldones y parachoques especial como cuatro opciones independientes del adaptador simulado.
[Componentes instalados](VERIFICATION_REPORT.md#componentes-instalados).

S09-16 sincroniza color RGB de 24 bits y cuatro acabados del adaptador simulado sin alterar los componentes.
[Pintura y acabado](VERIFICATION_REPORT.md#pintura-y-acabado).

S09-17 valida la asignación del asiento de conductor y sus permisos sobre la flota actual.
[Conducción exclusiva](VERIFICATION_REPORT.md#conducción-exclusiva).

S09-18 verifica el desplazamiento de pasajeros en el dedicado y en vistas con capacidad reducida.
[Pasajeros en marcha](VERIFICATION_REPORT.md#pasajeros-en-marcha).

S09-19 verifica la capacidad de tres pasajeros y un conductor, la ocupación exclusiva y la reasignación de vacantes.
[Capacidad y liberación de asientos](VERIFICATION_REPORT.md#capacidad-y-liberación-de-asientos).

S09-20 confirma que se puede caminar, entrar, conducir y salir con la sesión original.
[Entrada y salida en una sesión](VERIFICATION_REPORT.md#entrada-y-salida-en-una-sesión).

S09-21 verifica que la autoridad del nuevo conductor excluye al anterior en dirección y luces.
[Traspaso de conducción](VERIFICATION_REPORT.md#traspaso-de-conducción).

S09-22 guarda posición y atributos por clave estable en una misma transacción del dedicado.
[Guardado integral de flota](VERIFICATION_REPORT.md#guardado-integral-de-flota).

S09-23 comprueba que una interrupción entre escrituras y confirmación conserva el último lote de la flota.
[Recuperación tras interrupción](VERIFICATION_REPORT.md#recuperación-tras-interrupción).

S09-24 añade el ajuste opcional de abandono por tiempo sin ocupantes, desactivado por defecto.
[Abandono configurable](VERIFICATION_REPORT.md#abandono-configurable).

S09-25 centraliza la creación y restauración en la operación ensure_vehicle, indexada por plaza estable.
[Creación idempotente por plaza](VERIFICATION_REPORT.md#creación-idempotente-por-plaza).

S09-26 interpola posición, rapidez y los tres ángulos por el arco corto, conservando los atributos discretos hasta el fotograma correspondiente.
[Interpolación de vehículos](VERIFICATION_REPORT.md#interpolación-de-vehículos).

S09-27 reconcilia conducción predicha durante pérdida total y retardo con un cambio de motor en el servidor.
[Predicción tras pérdida de red](VERIFICATION_REPORT.md#predicción-tras-pérdida-de-red).

S09-28 contrasta solicitudes simultáneas del único asiento de conductor.
[Control simultáneo del volante](VERIFICATION_REPORT.md#control-simultáneo-del-volante).

S09-29 añade detección continua de contacto entre un vehículo móvil y otro estacionado en el adaptador simulado.
[Colisión contra vehículo estacionado](VERIFICATION_REPORT.md#colisión-contra-vehículo-estacionado).

S09-30 distingue estacionamiento, ralentí, marcha con motor, inercia y avería. Impide repostar si todavía hay movimiento por debajo de la resolución de red.
[Estados físicos simulados](VERIFICATION_REPORT.md#estados-físicos-simulados).

S09-31 completa la matriz de vehículos y separa las pruebas de red y simulación de las funciones pendientes del juego.
[Alcance del simulador de vehículos](VERIFICATION_REPORT.md#alcance-del-simulador-de-vehículos).

S10-01 comprueba la ejecución Lua de servidor mediante los perfiles de recursos y almacenamiento del dedicado.
[Lua en el dedicado](VERIFICATION_REPORT.md#lua-en-el-dedicado).

S10-02 ejercita el script local con comandos y comprueba los límites del contexto de cliente.
[Lua en el cliente](VERIFICATION_REPORT.md#lua-en-el-cliente).

S10-03 comprueba el orden compartido, código local e inicio por VM.
[Carga de Lua compartido](VERIFICATION_REPORT.md#carga-de-lua-compartido).

S10-04 expone el tiempo simulado de cada VM y ordena vencimientos por plazo con desempate por registro.
[Orden del planificador Lua](VERIFICATION_REPORT.md#orden-del-planificador-lua).

S10-05 incorpora creación y espera de corrutinas con referencias acotadas y temporizadores ligados a la VM principal.
[Corrutinas de Lua](VERIFICATION_REPORT.md#corrutinas-de-lua).

S10-06 limita la reanudación a cuatro tareas por tick con rotación entre las 16 plazas de la VM.
[Turnos cooperativos](VERIFICATION_REPORT.md#turnos-cooperativos).

S10-07 confirma el vencimiento único, la cancelación y los límites de temporizadores en el planificador actualizado.
[Activación y cancelación de temporizadores](VERIFICATION_REPORT.md#activación-y-cancelación-de-temporizadores).

S10-08 añade cancelación local de tareas y verifica entrega de resultados por recurso y generación.
[Cancelación y entrega asíncrona](VERIFICATION_REPORT.md#cancelación-y-entrega-asíncrona).

S10-09 confirma que los eventos locales se entregan al recurso declarado dentro del límite del tick.
[Eventos locales tipados](VERIFICATION_REPORT.md#eventos-locales-tipados).

S10-10 verifica el origen de la sesión en una petición Lua y la respuesta dirigida con dos clientes conectados.
[Ida y vuelta de Lua por red](VERIFICATION_REPORT.md#ida-y-vuelta-de-lua-por-red).

S10-11 incorpora callbacks correlacionados y reserva espacio para sus respuestas.
[Resultados por solicitante](VERIFICATION_REPORT.md#resultados-por-solicitante).

S10-12 comprueba resolución, publicación y respuesta diferida.
[Contrato de exports](VERIFICATION_REPORT.md#contrato-de-exports).

S10-13 valida comandos locales y comandos dirigidos por el anfitrión.
[Comandos por contexto](VERIFICATION_REPORT.md#comandos-por-contexto).

S10-14 añade State Bags por recurso con suscripciones de servidor.
[Estado replicado con autorización](VERIFICATION_REPORT.md#estado-replicado-con-autorización).

S10-15 verifica serialización de valores lua.
[Serialización de valores Lua](VERIFICATION_REPORT.md#serialización-de-valores-lua).

S10-16 verifica aislamiento de errores en ejecución.
[Aislamiento de errores en ejecución](VERIFICATION_REPORT.md#aislamiento-de-errores-en-ejecución).

S10-17 verifica watchdog de lua.
[Watchdog de Lua](VERIFICATION_REPORT.md#watchdog-de-lua).

S10-18 comprueba el límite de trabajo finito.
[Presupuesto por turno](VERIFICATION_REPORT.md#presupuesto-por-turno).

S10-19 comprueba el agotamiento de memoria en inicio y ejecución.
[Recuperación tras agotar memoria](VERIFICATION_REPORT.md#recuperación-tras-agotar-memoria).

S10-20 verifica aislamiento de máquinas lua.
[Aislamiento de máquinas Lua](VERIFICATION_REPORT.md#aislamiento-de-máquinas-lua).

S10-21 verifica permisos efectivos de scripts.
[Permisos efectivos de scripts](VERIFICATION_REPORT.md#permisos-efectivos-de-scripts).

S10-22 verifica el informe de tiempo y memoria.
[Perfilado por recurso](VERIFICATION_REPORT.md#perfilado-por-recurso).

S10-23 comprueba la localización de un fallo sin detener otra VM.
[Diagnóstico de fallos Lua](VERIFICATION_REPORT.md#diagnóstico-de-fallos-lua).

S10-24 añade recarga del grupo de recursos entre turnos.
[Recarga en ejecución](VERIFICATION_REPORT.md#recarga-en-ejecución).

S10-25 verifica registro de eventos de red.
[Registro de eventos de red](VERIFICATION_REPORT.md#registro-de-eventos-de-red).

S10-26 añade eventos con varios manejadores.
[Alta de manejadores](VERIFICATION_REPORT.md#alta-de-manejadores).

S10-27 añade bajas por identificador durante el despacho.
[Retirada de manejadores](VERIFICATION_REPORT.md#retirada-de-manejadores).

S10-28 verifica entrega de argumentos locales.
[Entrega de argumentos locales](VERIFICATION_REPORT.md#entrega-de-argumentos-locales).

S10-29 verifica petición lua al servidor.
[Petición Lua al servidor](VERIFICATION_REPORT.md#petición-lua-al-servidor).

S10-30 verifica respuesta dirigida al cliente.
[Respuesta dirigida al cliente](VERIFICATION_REPORT.md#respuesta-dirigida-al-cliente).

S10-31 verifica argumentos de comandos lua.
[Argumentos de comandos Lua](VERIFICATION_REPORT.md#argumentos-de-comandos-lua).

S10-32 verifica inicio de trabajo cooperativo.
[Inicio de trabajo cooperativo](VERIFICATION_REPORT.md#inicio-de-trabajo-cooperativo).

S10-33 verifica espera cooperativa.
[Espera cooperativa](VERIFICATION_REPORT.md#espera-cooperativa).

S10-34 verifica ejecución al vencer el plazo.
[Ejecución al vencer el plazo](VERIFICATION_REPORT.md#ejecución-al-vencer-el-plazo).

S10-35 verifica resolución de exports publicados.
[Resolución de exports publicados](VERIFICATION_REPORT.md#resolución-de-exports-publicados).

S10-36 comprueba el identificador público.
[Identificador decimal de sesión](VERIFICATION_REPORT.md#identificador-decimal-de-sesión).

S10-37 comprueba la lista de jugadores conectados.
[Enumeración de jugadores](VERIFICATION_REPORT.md#enumeración-de-jugadores).

S10-38 incorpora players.name.
[Nombre por sesión](VERIFICATION_REPORT.md#nombre-por-sesión).

S10-39 registra el RTT validado de cada sesión.
[Latencia por sesión](VERIFICATION_REPORT.md#latencia-por-sesión).

S10-40 añade world.get_position.
[Lectura de coordenadas](VERIFICATION_REPORT.md#lectura-de-coordenadas).

S10-41 verifica actualización de coordenadas.
[Actualización de coordenadas](VERIFICATION_REPORT.md#actualización-de-coordenadas).

S10-42 añade world.exists.
[Existencia de entidades](VERIFICATION_REPORT.md#existencia-de-entidades).

S10-43 añade creación de vehículos mediante el adaptador.
[Vehículos de recursos Lua](VERIFICATION_REPORT.md#vehículos-de-recursos-lua).

S10-44 verifica retirada de entidades propias.
[Retirada de entidades propias](VERIFICATION_REPORT.md#retirada-de-entidades-propias).

S10-45 añade world.owner para entidades del recurso.
[Propietario de red vigente](VERIFICATION_REPORT.md#propietario-de-red-vigente).

S10-46 verifica semántica de state bags.
[Semántica de State Bags](VERIFICATION_REPORT.md#semántica-de-state-bags).

S10-47 clasifica las 22 operaciones de la matriz.
[Alcance técnico de Lua](VERIFICATION_REPORT.md#alcance-técnico-de-lua).

S10-48 especifica entradas, salidas y errores de las operaciones del mundo.
[Contratos del mundo simulado](VERIFICATION_REPORT.md#contratos-del-mundo-simulado).

S10-49 verifica pruebas de contratos de mundo.
[Pruebas de contratos de mundo](VERIFICATION_REPORT.md#pruebas-de-contratos-de-mundo).

S10-50 delimita los resultados reproducibles de la API.
[Reproducción de la matriz Lua](VERIFICATION_REPORT.md#reproducción-de-la-matriz-lua).

| Bloque | Implementación | Verificación |
|---|---|---|
| Recepción de red | Lectura de hasta 32 mensajes por llamada con un máximo de 256 por ciclo. Los mensajes de cada lote quedan bajo RAII antes de procesarse | Pruebas de red y métricas del laboratorio |
| Sincronización | Cuadrícula de relevancia horizontal, prioridad de la entidad controlada, margen de salida y compatibilidad con dos formatos del protocolo. El panel puede iniciar un dedicado con capacidad de 1024 entidades | Dos zonas, un mundo denso de 1024 entidades con límite de vista, supervisión y medición de bytes sobre el mismo mundo |
| SDK | Análisis de manifiestos Lua locales que identifica entradas trasladables, dependencias y elementos a revisar | Casos positivos, entradas dinámicas y límites de lectura en el SDK |
| Escalabilidad | Banco en loopback para 1000 sesiones con mediciones de RTT, tiempo de ciclo, CPU y memoria | Resultados con las condiciones exactas del ensayo |
| Movimiento en carga | Cuatro grupos activos, comprobación de visibilidad en cada cliente y reutilización de fragmentos codificados para vistas idénticas | Prueba de CI con 16 personajes, ejecución local de 256 personajes durante 30 segundos y contadores de serialización |
| Recuperación de relevancia | Un estado periódico completo reemplaza una vista obsoleta tras perder el mensaje que retira la última entidad | Prueba de pérdida temporal en el transporte durante una salida de zona |
| Cierres simultáneos | Banco reproducible con dedicado en un proceso separado, comprobación del registro del servidor y diagnóstico al primer fallo | CTest con 16 sesiones y pruebas locales de 1.000. La intermitencia sigue presente cuando se comparte el proceso |
| Rendimiento Lua | Perfil local por recurso para servidor y cliente con tiempo por tick, memoria y fallos. El dedicado puede publicar las métricas periódicamente en su registro | Un recurso detenido sin afectar a otro, 120 ticks del puerto en ambos modos del SDK y una sesión del puerto con métricas periódicas. [Comandos del SDK](SDK.md#perfil-de-ejecución-lua) |
| Flota simulada | Hasta 32 vehículos de demo con asientos exclusivos, movimiento autoritativo y reasignación al desconectarse | Reasignación desde la última posición y ejecución de 32 conductores simultáneos con 32 vehículos distintos y todos los cierres confirmados en el mismo equipo |
| Persistencia de la flota | Coordenadas por vehículo en SQLite, con guardado transaccional en segundo plano y recuperación al arrancar | Un observador comprobó las tres coordenadas de dos vehículos tras un reinicio normal y tras interrumpir el dedicado de prueba. La prueba de reinicio normal también pasó con el cliente público 0.1.10 Alpha. [Flota de prueba](ADAPTER.md#flota-de-prueba-y-recuperación) |
| Operación de la flota | El panel supervisa la demo con una flota configurada y su archivo SQLite | Inicio, observación de dos vehículos, reinicio y cierre mediante el panel autenticado. [Configuración del panel](PANEL.md) |
| Asientos durante una sesión | Entrada y salida fiables con conductor exclusivo y tres pasajeros. El avatar se conserva al volver a pie | Dos consolas reales comprueban teclado, viaje conjunto y reingreso. Las pruebas nativas comprueban cupo, distancia, reasignación y continuidad de los movimientos. [Protocolo de asientos](PROTOCOL.md#entrada-salida-y-pasajeros) |
| Cierre del dedicado en Windows | El estado final se vuelve a publicar si una lectura en curso bloquea brevemente el reemplazo atómico. Los reintentos ocurren al terminar el bucle del servidor | La prueba abre el archivo durante el cierre y comprueba que el dedicado marque el estado como fuera de línea y que el directorio retire el servidor |
| Recuperación de asientos y movimiento | Primera comprobación del bloque 2 con una interrupción de 120 ms y 40 ms de retardo de envío al recuperar el transporte | Dos clientes de loopback conservan sus sesiones. El dedicado aplica el movimiento del conductor, el cliente del pasajero recibe su posición, y el pasajero puede salir y caminar en la misma sesión. [Caso de prueba](../tests/network_tests.cpp) |

La conducción al conectar pasó en ambas direcciones entre los binarios de `main` y los
de la Alpha pública 0.1.10. Los asientos de la sesión usan la capacidad negociada del protocolo 2.
Una prueba de loopback con cinco consolas ocupó los cuatro asientos de un coche, comprobó
el rechazo de la quinta solicitud y cambió el conductor durante la sesión. Un pasajero
que seguía sentado recibió el movimiento posterior y los cinco clientes confirmaron su desconexión.
[Pruebas de asientos en Windows y Ubuntu](https://github.com/ROCLIC/VIMP/actions/runs/49212140817).

La fase de simulación mide por separado las sesiones y la replicación de entidades.
[Método y resultados de carga](BENCHMARK_RESULTS.md).

El incremento de relevancia, movimiento y recuperación pasó los trabajos de Windows
y Ubuntu, incluidos los sanitizadores de direcciones y comportamiento indefinido en
Linux. [Ejecución de CI](https://github.com/ROCLIC/VIMP/actions/runs/49158730089).

La siguiente medición de escala requiere dos máquinas y tráfico en cuatro zonas durante
al menos 30 segundos. Los datos de interés son la tasa de pérdida y el tiempo de recuperación
de la vista tras una interrupción. En el escenario de cierre simultáneo, queda medir las
llamadas al transporte con dedicado y clientes en máquinas distintas. El siguiente bloque de
vehículos debe ampliar el estado autoritativo con orientación y velocidad y comprobar su
replicación e interpolación. La persistencia de entidades completas, las interfaces de juego
y la voz siguen abiertas.

## Core 01. Ensayo interrumpido del 1 de enero de 2027

[Resumen parcial](validation/core-interrupted-ee91a98.json). Se comprobaron 45 de 96 rondas del mismo proceso, 20.250 segundos de carga efectiva. El proceso original ya no existe y el equipo registra un arranque posterior al final del registro. No se conoce la causa de la interrupción. Sin informe de cierre ni perfil final no se acredita el objetivo de 12 horas ni el retraso de entrega. No sumar rondas de procesos diferentes. Se mantiene la nota de Core.

## Core 01. Recuperación comprobada en carga prolongada

[Resumen parcial](validation/core-recovered-ebb44fe.json). Se cotejaron 77 rondas con el registro externo antes de resumir la evidencia. Al interrumpirse el proceso sin informe final se recuperaron 1.051.535 ticks. El tick 285.864 empezó 237,167667 ms tarde y consumió 0,5215 ms. Su retraso final de 204,355834 ms supera el presupuesto de 100 ms. No se conoce la causa de la interrupción ni de la espera. El ensayo posterior requiere 96 rondas nuevas.
