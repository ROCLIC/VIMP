# Informe de verificación de VIMP

## Estado del bloque 08

**BLOCK INCOMPLETE**. Se verificaron 27 de 28 requisitos (96,4 % de esta lista). Hay 11 de 12 controles verificados. S36-05 está bloqueado por la falta de un entorno compatible de juego para PC y una vía de integración autorizada. G12 queda pendiente hasta poder validar ese requisito y repetir los controles aplicables. [Matriz de resultados](#cross-platform-verification-of-3ee394d) · [Evidencias](BLOCK_08_EVIDENCE.md) · [Lista](BLOCK_08_CHECKLIST.md).

## Auditoría independiente del bloque 08

**Auditoría independiente bloque 08** `APPROVED` `c8114a1066f3428f60ac76ed5c6cc8230877f7d5`

La revisión estática verificó el cálculo del marco, la espera de la portada antes de mostrar la ventana y el control de límites del pie. Se cotejaron los resultados de geometría y rendimiento, las huellas de los tres ZIP y la del instalador de c51638a. Cada vista previa tiene carpeta y acceso propios. La revisión no cubre pruebas físicas en otros monitores, la CI ni la firma. S36-05 y G12 siguen pendientes.

## Auditoría del instalador de vista previa del bloque 08

**Auditoría independiente bloque 08** `APPROVED` `6d4231d9abaf22559d4ffc4737976436c5711875`

La revisión estática del instalador de vista previa comprobó la selección de paquete, las dos sumas fijadas, las carpetas y los accesos separados y el modo portátil obligatorio. El ensayo protege testigos de la Alpha y no prueba dos instalaciones completas simultáneas. El perfil de preferencias sigue compartido. El dictamen no acredita publicación, firma de producción ni la CI. S36-05 y G12 continúan pendientes.

## Auditoría del control de sesión del bloque 08

**Auditoría independiente bloque 08** `APPROVED` `51f9ad228a87430748fa8509937abfa3363593f1`

La revisión estática de 51f9ad2 conserva el primer campo de RTT, verifica el cierre normal del cliente y limita el selector de reintentos a conexiones de consola sin invitación. La prueba automatizada comprueba fase activa, cierre observado por el dedicado y limpieza de indicadores. Las versiones mixtas y los cortes de transporte se evalúan por separado. No constituye validación de la CI, de la distribución ni de redes externas. S36-05 y G12 continúan pendientes.

## Auditoría de la interfaz de escritorio del bloque 08

**Auditoría independiente bloque 08** `APPROVED` `713a1bfeb21423bbd8b4070400ce06f95d28704d`

La revisión independiente desde 1c9affe solicitó corregir el despacho de Intro y describir correctamente la sesión temporal de Luna. El recorrido de teclado conserva los campos anteriores y comprueba el foco de las cinco vistas. Se revisaron el enlace para operadores y los cambios transaccionales de metadatos del directorio. La aprobación de c051d70 se revalidó tras renombrar la fuente secundaria para evitar una colisión del SDK de Windows en 713a1bf. Dictamen estático. La CI, la distribución y las pruebas de escritorio se acreditan por separado. S36-05 y G12 siguen pendientes.

## Auditoría del instalador del bloque 08

**Auditoría independiente bloque 08** `APPROVED` `e143d355c6f4ec95cd081cdb248f610358b3a794`

La revisión independiente del instalador desde 514c99c detectó un posible fallo parcial al desinstalar un original de solo lectura y un ejecutable omitido. En e143d35 se verifican los seis ejecutables y, antes de retirar el acceso, el marcador y los originales que se van a retirar. La prueba de regresión conserva el enlace y los 210 archivos ante el rechazo. La revisión fue estática. No certifica la publicación, la firma, la CI ni la tolerancia de la desinstalación ante cambios concurrentes. S36-05 y G12 siguen pendientes.

## Auditoría de la Alpha portátil del bloque 08

**Auditoría independiente bloque 08** `APPROVED` `fe8705ae23326ef4b1984bd859145c6b4e17d766`

La revisión desde 494cf72 aprobó la Alpha portátil en fe8705a tras corregir un enlace de instalación y preparar un personaje temporal antes de la entrada. Se comprobó el ZIP en un escritorio aislado. La comprobación del perfil consultó una copia con el servidor instalado. El clic sobre el botón de perfil y la diversidad de instalaciones de Windows requieren comprobaciones separadas. El dictamen es independiente de la publicación, la CI y la firma. S36-05 y G12 continúan pendientes.

## Auditoría del acceso local desde el launcher del bloque 08

**Auditoría independiente bloque 08** `APPROVED` `bf7f615ff4cd01d3d2de1447338a31b16fe02794`

La revisión de 8ebcd31 a bf7f615 aprobó el [acceso local desde el launcher](SDK.md#roleplay-local-en-el-launcher) tras corregir la cancelación durante la preparación y vincular la duración del dedicado de prueba a su supervisor. El dictamen cubre la instalación de desarrollo, la entrega por tubería, las restricciones de identidad y la retirada de los procesos. La prueba opcional se realiza en Windows con una cuenta de laboratorio y un escritorio aislado. La revisión no certifica el canal de distribución ni la operación por internet. S36-05 y G12 siguen pendientes.

## Auditoría del ensayo de capacidad del bloque 08

**Auditoría independiente bloque 08** `APPROVED` `cc736e1718edbb9ea7faf1b1e41d3c1806ba6b54`

La revisión desde d8d0202 aprobó el [ensayo de capacidad de los recibos](RECEIPT_CAPACITY.md) de cc736e1. Se verificaron el aislamiento de la base temporal, las cuotas de dos comunidades, la reversión ante errores y los controles de recuperación. La [muestra local](validation/receipt-capacity.json) incluye tablas de cuotas y contadores. El dictamen se limita al ensayo y no acredita un archivo de producción. S36-05 y G12 siguen pendientes.

## Auditoría de la ventana del SDK del bloque 08

**Auditoría independiente bloque 08** `APPROVED` `46c9243a2d6a350df3ee73c026c9bfc93da9c400`

La revisión de lectura desde a2105bf aprobó la ventana opcional del SDK en 46c9243. Cubrió la entrega por tubería de la dirección efímera, las restricciones de navegación, el entorno del proceso, la supervisión de su propietario y la retirada del perfil temporal. El ensayo de WebView2 usa una ventana oculta en Windows. La presentación visible, el rendimiento gráfico y la integración del juego requieren validación aparte. El dictamen es independiente de la integración continua. S36-05 y G12 siguen pendientes.

## Auditoría de los recibos de compraventa del bloque 08

**Auditoría independiente bloque 08** `APPROVED` `9cbd7782f66da5cd9dfbbbc536c561c4740c896a`

La revisión desde c1a273e comprobó el historial limitado de ventas y compras, las seis condiciones de la transacción, la consulta ligada a la cuenta, la interfaz local y las pruebas de recuperación. La revisión inicial detectó una diferencia de permisos durante la suspensión. Tras aplicar la autorización de la cartera a ambas consultas y probar el formato de cinco campos, se aprobó 9cbd778. El dictamen funcional es independiente de la integración continua. S36-05 y G12 siguen pendientes.

## Auditoría de invitaciones locales y copias de vínculos del bloque 08

**Auditoría independiente bloque 08** `APPROVED` `2db13a8d3d0509687346943dd8f6f83b36517a98`

La revisión independiente desde 4aa52ca cubrió la entrega de invitaciones al launcher, la cancelación durante la espera, la comprobación del puerto, el filtrado de datos de presencia y las copias del mapa de cuentas. En la primera revisión se detectó que el ejemplo instalado remitía a archivos ausentes. La prueba de procedencia ampliada reprodujo el problema. Tras incluir los pasos locales en la guía y enlazar la prueba en el repositorio se verificó la instalación temporal. G11 aprobó 2db13a8. Las pruebas en internet, la firma de producción y la integración del juego siguen fuera de esta revisión.

## Auditoría de identidades y comercio del bloque 08

**Auditoría independiente bloque 08** `APPROVED` `f65ab9f716b52b21c32720ae533d556bad8f0835`

La revisión de lectura desde 8df661d aprobó el cambio funcional de f65ab9f. Se revisaron permisos, vinculación de cuentas, concurrencia de almacenamiento, confirmación de ventas, entrada por consola y ciclo de vida del puente local. Se corrigieron el permiso implícito de identidad, los ensayos sin renovación de la concesión, la reserva de cuenta al reanudar, la conversión de caracteres no ASCII en Windows, la consulta de sesión con una operación pendiente y el tipo de excepción al recargar Lua. El dictamen cubre el código. Los resultados automáticos y los ensayos entre equipos se verifican por separado. S36-05 y G12 siguen abiertos.

## Auditoría del contador de CPU del bloque 08

**Auditoría independiente bloque 08** `APPROVED` `b2f50c94d7f9d3ec44afe32236a8ac8ee1da1aa1`

La revisión independiente confirmó que los dos ensayos conservan el campo de segundos, indican si avanzó el contador a la precisión publicada y registran ciclos en Windows cuando ambos extremos de la muestra están disponibles. Linux conserva la medición temporal del proceso. Se corrigió la definición del inicio de las muestras del ensayo por tandas. Los ejecutables de 89a1415 se conservan sin cambios.

## Auditoría de expansión del bloque 08

**Auditoría independiente bloque 08** `APPROVED` `47e17529231c114deb2d61a3f5cab1c9e63df13c`

La revisión independiente del intervalo desde f781dff detectó que el filtro de operaciones pendientes incluía la propia petición de búsqueda. La corrección 7be7aa8 excluye solo ese identificador. La prueba del panel confirmó que otros pendientes siguen visibles y que la búsqueda se puede consultar al terminar. Se cotejaron los cálculos y las muestras del [perfil UDP de 120 segundos](validation/expansion-udp-windows.json) y la copia validada del objetivo de presentación. La revisión de código finalizó sin otros hallazgos materiales. El [registro](DEVELOPMENT_PROGRESS.md) distingue ensayos locales y validaciones externas pendientes. El dictamen no certifica el paso a producción ni la integración oficial.

## Auditoría de distribución del bloque 08

**Auditoría independiente bloque 08** `APPROVED` `a8b5416cf448d9ea5d827d6e38930e24afb070d0`

La revisión técnica independiente de la [fase 0](EXPANSION_AUDIT.md) comprobó la incorporación de la [licencia de ROCLIC](../LICENSE.md), la continuidad del uso comunitario, la separación entre plantillas originales y recursos generados, la instalación por CMake, los avisos de terceros y el control de enlaces locales. El dictamen no es una revisión jurídica ni acredita la integración con el juego. Los ensayos se registran por separado.

## Auditoría de ScriptGuard del bloque 08

**Auditoría independiente bloque 08** `APPROVED` `bf02ee4ac731317023b4e81cfa109dafb247d13b`

Se revisó [ScriptGuard](SCRIPTGUARD.md) como incremento de la plataforma. En af8c6c1 quedaron abiertos el arranque sin ruta de red, la renovación indebida de licencias perpetuas y la sustitución de la clave de autor. La revisión de bf02ee4 confirmó las tres correcciones y el estado explícito de una instalación vacía. Este dictamen funcional se limita a la implementación y sus pruebas de regresión. La ejecución multiplataforma se comprueba por separado. Quedan fuera el despliegue público, una auditoría criptográfica externa, S36-05 y G12.

## Verificación de ScriptGuard

La [guía](SCRIPTGUARD.md) describe los límites de operación y cómo repetir el ensayo. Los resultados de ScriptGuard se contabilizan por separado de CTest.

| Prueba local en Windows x64 | Resultado |
|---|---|
| LLVM-MinGW y CTest | 52 de 52 en 435,98 s. El panel en navegador pasó en 60,64 s. |
| Identidad de pruebas nativas | 349 casos distintos al unir los tres XML de GoogleTest sin duplicar el protocolo. |
| Distribución y ejecución | 13 grupos de comprobaciones en tests/scriptguard_integration.py, con claves efímeras y comunicaciones en 127.0.0.1. |
| Instalación local y ZIP de laboratorio | Se repitió el recorrido desde una carpeta extraída. El plazo firmado avanzó 9 s en un ensayo de 8,7 s con una gracia de 5 s y sincronización cada segundo. |
| Interrupción y revocación | Se detuvo la autoridad durante 4 s con una gracia de 60 s, se reanudó en el mismo puerto y se verificó una nueva autorización. Al revocar la licencia, el motor desactivó Harbor antes del vencimiento y el servidor terminó normalmente. |

Las comprobaciones incluyeron Lua tradicional, separación de los scripts por lado, claves distintas por paquete, archivos privados, validación de autor y emisor, instalación atómica, rechazo de versiones anteriores, límites de plazas y solicitudes, transferencias, denegaciones firmadas, activaciones repetidas, caducidad en ejecución y rotación de claves. Se comprobaron los cinco planes mediante concesiones explícitas sin cobros. Se simuló la ausencia de ruta y se distinguió de errores de TLS y almacenamiento. La prueba de desconexión también se realizó contra una autoridad local detenida.

La [ejecución de bf02ee4](https://github.com/ROCLIC/VIMP/actions/runs/52065040673) pasó en Windows MSVC (51 de 51) y Linux (47 de 47). Pasaron también los cuatro grupos instrumentados en Linux. La integración específica de ScriptGuard pasó por separado en [Windows](https://github.com/ROCLIC/VIMP/actions/runs/52065040673/job/160986602662) y [Linux](https://github.com/ROCLIC/VIMP/actions/runs/52065040673/job/160986602438). Se verificaron los SHA-256 de los tres archivos de resultados y se contrastaron los 349 identificadores nativos distintos con la ejecución local. [Registro de comprobación](validation/scriptguard-ci.json).

En la [ejecución anterior de af8c6c1](https://github.com/ROCLIC/VIMP/actions/runs/52064761859/job/160985708136), vimp-nui-bridge-smoke recibió WinError 10053 al esperar el rechazo de un origen no autorizado. El fallo no se reprodujo en diez repeticiones locales consecutivas ni en la revisión bf02ee4. La causa no se confirmó. La prueba y sus plazos permanecen sin cambios.

La repetición local usó los binarios nativos de af8c6c1. El incremento bf02ee4 solo cambió el SDK Python, la prueba de integración y su guía. Se ejecutó la prueba específica con los cambios y se compararon los ejecutables incluidos en el ZIP con los binarios probados. No se utilizaron credenciales de producción ni conexiones a un servidor público.

## Auditoría de operación del bloque 08

**Auditoría independiente bloque 08** `APPROVED` `4b33b0ee5d115c676f9077bb94c878e76488f08e`

La revisión funcional cubre el traslado de imágenes de prueba, la custodia local de claves, las comprobaciones del firmador, los ensayos de carga en el dedicado y los perfiles de red. La revisión de bf7d893 amplió el modo prolongado de UDP y conservó las pruebas cortas. La de fd43498 confirmó la identificación correcta de la ventana inicial de ticks y la opción de referencia con clientes quietos. La revisión de 4b33b0e confirmó la validación de los descartes en cada sentido y la ampliación del flujo de CI. Los resultados de las pruebas se verifican por separado. [Procedimientos](PRODUCTION_OPERATIONS.md).

## Pruebas previas al despliegue

El [informe de integración](validation/operations-ci.json) corresponde a la [compilación 6f707af](https://github.com/ROCLIC/VIMP/actions/runs/52051275523). Pasaron 51 de 51 pruebas de Windows MSVC, 47 de 47 de Linux y cuatro grupos instrumentados en Linux. Se compararon las huellas de los tres artefactos y las identidades de los 349 casos nativos distintos con la ejecución local. En Linux, cuatro procesos cliente y un servidor intercambiaron tráfico por dos espacios de nombres de red unidos por una interfaz virtual privada. Cada cliente produjo 29 muestras en 30 segundos y confirmó la desconexión.

La [ejecución de traslado](https://github.com/ROCLIC/VIMP/actions/runs/52051275578) utilizó tres máquinas de CI. Se confirmó el contenido de los 64 registros de cada imagen, la renovación de accesos, el rol del operador, el perfil de jugador y el aislamiento de la moderación. Se reactivó una sola entrada por destino. La comprobación de una copia de Windows en Linux tardó 1,154 s. La de otra copia de Linux en Windows tardó 2,049 s. Son mediciones únicas del proceso local tras la descarga.

El [informe de Windows](validation/operations-windows.json) recoge las 52 pruebas aprobadas en 448,51 s y 349 casos nativos distintos. El ensayador del launcher generó identidades temporales y probó el rechazo de serie incorrecta, canal modificado, contenido inesperado, clave equivocada y material protegido dañado. El operador conserva la decisión de crear una identidad de distribución definitiva.

Los [ensayos de red](validation/operations-transport.json) incluyen tres repeticiones para cada combinación y seis perfiles cortos de cuatro clientes. La columna de latencia muestra la mediana de las tres medianas de sesión. El descarte se aplica a datagramas en una cola local.

| Retardo por sentido | Pérdida objetivo | Datagramas descartados / observados | RTT |
| --- | --- | --- | --- |
| 0 ms | 0 % | 0 / 695 | 27,605 ms |
| 35 ms | 5 % | 34 / 709 | 95,695 ms |
| 65 ms | 8 % | 56 / 724 | 169,990 ms |

En las [dos sesiones largas de referencia](validation/operations-udp.json), cada una con cuatro clientes durante 600 segundos, se añadieron 35 ms por sentido y un corte de 150 ms por minuto en instantes fijos. Cada cliente mantuvo una sola conexión y cerró limpiamente con 598 muestras. La cola descartó 105 de 46.181 datagramas con clientes quietos y 240 de 119.576 con los clientes en movimiento. Los percentiles 95 de RTT por cliente quedaron entre 125,1 y 129,7 ms en reposo y entre 119,8 y 120,1 ms en movimiento. La concurrencia con otras cargas impide atribuir esa diferencia al movimiento.

Un ensayo adicional de un minuto con clientes quietos falló al no coincidir el corte con un envío de subida. Para poder validar ambos sentidos en cada interrupción, la [prueba actual](../tests/profile_udp.py) espera el primer envío de subida a partir del instante objetivo y cuenta los descartes por sentido de cada corte. Los resultados anteriores conservan su método original. La repetición de 60 segundos pasó tanto en reposo como en movimiento. El archivo de resultados separa estos dos controles en `aligned_checks`.

El [ensayo de memoria del dedicado](BENCHMARK_RESULTS.md#repeated-sessions-on-a-dedicated-harbor-process) registró 768 cierres limpios y un crecimiento de 1,105 MiB de memoria residente al comparar el final de la primera ronda con el de la sexta. El perfil del servidor conserva los primeros 8.192 de 27.766 ticks. Su máximo de escritura de estado en segundo plano fue de 132,85 ms. Conviene revisar los tiempos de almacenamiento en el equipo de destino.

## Revisión del catálogo del bloque 08

**Auditoría independiente bloque 08** `APPROVED` `4b914899db640c0f7794ddcd6db3f2ffa5c4435d`

La revisión independiente confirmó la restauración aislada con renovación de credenciales en 6028dd1, la identificación de la caché en 7c3e5bd y la lectura opcional del catálogo en 4b91489. La aprobación funcional conserva los límites de la revisión inicial. La CI y la publicación web se comprueban por separado.

## Operación del directorio

En Windows con LLVM MinGW se ejecutaron 52 de 52 pruebas y 349 casos nativos distintos en ambas revisiones de los servicios. La [primera batería](validation/directory-ops-windows.json) tardó 452,85 s y la [segunda](validation/catalog-ops-windows.json) 429,55 s. La primera incluyó también una repetición del contrato con los servicios instalados.

En una prueba adicional con dos procesos HTTPS de la web en bucle local, el navegador pudo leer la única entrada pública desde el origen autorizado. Desde el otro origen el navegador bloqueó la lectura. El directorio se ejecutó con un certificado temporal de pruebas. La prueba no acredita el despliegue de un directorio público. [Instrucciones del servicio](DIRECTORY.md#consultar-desde-el-portal).

El [ensayo de recuperación](DIRECTORY_RECOVERY.md#límites-de-la-prueba) utilizó dos procesos de directorio y 500 servidores registrados en un equipo. Mientras una transacción mantenía escrituras pendientes, el origen respondió 200 a la sonda de proceso y 503 a la de disponibilidad. La copia de 270.336 bytes tardó 176,02 ms. Restaurarla en otra base tardó 161,37 ms, incluido el arranque del comando. Ninguno de los 500 servidores apareció conectado inicialmente. Cada proceso rechazó el token del otro. Fue una sola ejecución. Faltan pruebas de traslado entre equipos y tiempos de recuperación con operadores reales.

La [ejecución original](https://github.com/ROCLIC/VIMP/actions/runs/51963551958) recuperó una caché con cero paquetes reutilizables en Windows. La [siguiente](https://github.com/ROCLIC/VIMP/actions/runs/51964434667) guardó la nueva clave tras completar la matriz de Windows y Linux.

## Auditoría inicial del bloque 08

**Auditoría independiente bloque 08** `APPROVED` `93c349842c8e38d8e52e16ec5da0cce973c1db2e`

La aprobación se limita a la revisión funcional. El revisor cotejó las evidencias de los 27 requisitos verificados, los XML y las huellas de las cuatro configuraciones, los 349 casos nativos distintos, las 18 mediciones de rendimiento y la prueba de 500 clientes. Los nueve archivos que cambiaron entre el código probado en 3ee394d y la revisión aprobada son documentación. [Correcciones de la primera revisión](#functional-review-corrections).

La integración con el juego, el lanzamiento público y el cierre del bloque quedan fuera del dictamen. Cualquier modificación funcional requiere otra revisión.

## Entrada del bloque 08

La revisión de entrada 6512a17 coincidía con origin/main. Se cotejaron los [módulos y sus límites](MASTER_AUDIT.md), la [línea base](validation/master-baseline.json) y los controles del bloque 7 antes de editar el proyecto. La comparación externa se entregó por separado para conservar el alcance de la documentación pública.

## Entrada del bloque 07

26 de diciembre de 2026. `e90060e93c8b3684d40e916d7f4688b88e9280f4` coincide con origin/main. Se comprobó el árbol limpio y se ejecutó `python -B scripts/check_blocks.py --close 6` antes de activar el bloque 7. Se conservan los seis cierres y se confrontaron los 94 criterios registrados con las secciones 31 a 35 de la directiva original. La separación de la web se mantiene.

El inventario de entrada contiene 404 archivos versionados y 52 casos CTest de Windows. El punto prioritario es la pérdida intermitente del foco en la prueba de conexión del launcher. Se repetirán la negociación, vistas, entidades, recursos, SDK, interfaz, persistencia, voz, controles defensivos, descubrimiento, panel, roleplay y paquetes antes del laboratorio y la comparación. Los [límites de validación](TECHNICAL_DEBT.md) se mantienen. El adaptador y las voces sintéticas cubren escenarios controlados.

Las referencias de laboratorio son A `60ea182faa435df8e221008595c40b3746dcb779` y B `34287801c51896e4675709ab4ab105f2610c3714`. Se revisaron los inventarios privados S04-19, el arnés S07-31, las capturas de S07 y los cuatro binarios de comparación disponibles. A ordena entregas fiables y conserva poses por entidad. B trocea vistas y usa hora individual de pose. VIMP valida una vista fragmentada antes de reemplazar la anterior. Las tres alternativas resuelven problemas distintos. Las nuevas mediciones compararán solo el tráfico de la misma escena. Las referencias se tratan como cajas negras, sin incorporar su código.

### Foco del launcher

En Windows, la prueba recorría los controles de una ventana oculta en el escritorio interactivo. En 30 arranques del ejecutable de entrada, el hilo perdió el foco tres veces. GetGUIThreadInfo devolvió un control nulo al esperar los identificadores 101, 107 y 122. Eso descarta que el fallo se limite a un control incorrecto del orden de tabulación. El diagnóstico no permite identificar qué aplicación provocó cada pérdida.

[Escritorio de ensayo](../tests/launcher_desktop.py) crea un escritorio Win32 temporal sin cambiar el escritorio visible. El primer intento de heredar solo un identificador dejó el proceso en Default. La versión final establece el nombre mediante STARTUPINFO.lpDesktop y asocia el hilo de prueba y el lector de accesibilidad al mismo escritorio. [La prueba](../tests/launcher_access.py) verifica Tab, el retorno al inicio y los nombres accesibles de los 18 controles. Conserva el plazo de dos segundos y añade diagnóstico del control observado. Los recorridos de conexión se mantienen en [launcher_connect.py](../tests/launcher_connect.py). Los 30 arranques aislados pasaron y el caso de conexión completo pasó en 8,17 s. Se cerraron los procesos y se restauró el escritorio del hilo en cada recorrido. Sin dependencias nuevas.

### Matriz final del bloque 07

Revisión funcional `149d6b3336eac4ff6816a91d7c23f49254cbc111`. Los [resultados de aceptación](validation/S31-phases.json) incluyen los 52 casos locales sin omisiones. [Compilación y pruebas](https://github.com/ROCLIC/VIMP/actions/runs/51920737658) por plataforma. Los conjuntos están definidos en [CMake](../CMakeLists.txt). Linux excluye las cuatro pruebas específicas del launcher de Windows. La prueba de tipos de NUI requiere TypeScript instalado en el SDK y se ejecutó localmente. Los 403 casos nativos (322 generales, 66 de protocolo y 15 de almacenamiento) están incluidos en tres suites, por lo que no se suman a CTest.

| Configuración Release | Resultado CTest | Tiempo en segundos | Panel en segundos |
|---|---:|---:|---:|
| Windows 10 LLVM MinGW | 52/52 | 425,73 | 80,85 |
| [Ubuntu 24.04](https://github.com/ROCLIC/VIMP/actions/runs/51920737658/job/160527119095) | 47/47 | 339 | 55,53 |
| [Windows Server 2022 MSVC](https://github.com/ROCLIC/VIMP/actions/runs/51920737658/job/160527118903) | 51/51 | 397 | 56,59 |

Se cotejaron los XML de los [artefactos de CI](validation/S35-final.json) con sus huellas SHA-256. El launcher de MSVC completó la conexión en 8,86 s. El inventario de MSVC difiere del local únicamente por el caso de tipos de NUI. Ningún caso registrado quedó omitido. En local se suma el tiempo de ejecución de los casos. En CI se usa la duración que registra CTest en el XML. Linux pasó además la instalación y las cuatro pruebas instrumentadas con ASan y UBSan. Los [diagnósticos](https://github.com/ROCLIC/VIMP/actions/runs/51920737653) comprobaron 10 000 mundos por instrumentación de memoria y comportamiento indefinido y ejecutaron el banco de trabajadores con TSan. Pasaron los contratos de [MySQL, MariaDB y PostgreSQL](https://github.com/ROCLIC/VIMP/actions/runs/51920737701).

### Control de publicación del bloque 07

Se revisaron los cambios desde `e90060e` y se limitaron los resultados públicos a los campos necesarios para reproducirlos. Se comprobaron el árbol de trabajo, la evidencia local, los registros de pruebas y los artefactos de diagnóstico disponibles con patrones de claves privadas, tokens de proveedores, datos de acceso en URL y autorizaciones literales. En el paquete Linux se inspeccionaron 165 archivos. Dos alertas en cliente y servidor correspondían a un texto de cabecera OpenSSH terminado en NUL sin cuerpo de clave. El cotejo de los datos de entrega no identificó credenciales expuestas. Este control de patrones no garantiza detectar todos los formatos de secreto. Las pruebas usan rutas temporales y datos efímeros. No se cambió la web, se preservó la alpha y no se añadieron bibliotecas al proyecto.

## Acta de cierre del bloque 07

26 de diciembre de 2026 · **BLOCK COMPLETED — 100% VERIFIED**

94 de 94 requisitos y 12 de 12 controles verificados. Cero requisitos pendientes, bloqueados o parciales. Sin errores de compilación pendientes, pruebas aplicables fallidas ni regresiones conocidas introducidas por el bloque. Para cotejar los siete bloques desde la raíz con el historial completo, ejecuta `python -B scripts/check_blocks.py --close 7`. Los siete bloques reúnen 785 requisitos y 84 controles.

| Apartado | Originales | Verificados | Pendientes | Bloqueados |
|---|---:|---:|---:|---:|
| S31 · Fases de ejecución | 22 | 22 | 0 | 0 |
| S32 · Evaluación continua | 11 | 11 | 0 | 0 |
| S33 · Criterios de aceptación | 25 | 25 | 0 | 0 |
| S34 · Restricciones | 17 | 17 | 0 | 0 |
| S35 · Ejecución y entrega | 19 | 19 | 0 | 0 |
| Total | 94 | 94 | 0 | 0 |

[Lista de control](BLOCK_07_CHECKLIST.md) · [Aceptación](BLOCK_07_EVIDENCE.md) · [Evaluación](COMPETITIVE_MATRIX.md) · [Perfiles](validation/S31-tick.json) · [Resultados de las tres configuraciones](validation/S35-final.json).

La revisión de entrada en `e90060e` dio paso a `b0d94c0c723559d9c10192aaf77af9defc58201b` y al cambio funcional `149d6b3336eac4ff6816a91d7c23f49254cbc111`. El historial distingue la implementación de la consolidación documental. El bloque añade el control de inventario por fase y aísla el recorrido de accesibilidad. La pérdida de foco pasó de 3/30 a 0/30 en el ensayo controlado. Se documentaron la versión de un recurso distribuible y la ruta de la herramienta de instalación. Se preservan los contratos y módulos de la base. No se incorporó código externo ni se cambió la publicación 0.1.10.

Se comprobó la instalación y el movimiento entre revisiones, la recuperación de recursos y datos, la navegación, los permisos, los ejemplos de roleplay y la distribución. El p95 de trabajo del tick con 1024 bots pasó de 27,54 a 21,62 ms en la comparación de variantes. El RTT p95 subió de 72,32 a 75,23 ms. Las cinco instancias de mil bots cerraron con nueve ticks tardíos y convergencia final. La menor cantidad de bytes ofrecidos solo se demostró en la escena inmóvil. Se mantienen los [límites de validación](TECHNICAL_DEBT.md), incluido el uso del adaptador simulado. La integración real con GTA VI queda fuera de esta aceptación.

### Archivos del bloque 07

| Cambio | Rutas |
|---|---|
| Pruebas nuevas | `tests/acceptance.py`, `tests/launcher_desktop.py` |
| Pruebas modificadas | `tests/launcher_access.py`, `tests/launcher_connect.py` |
| Documentación nueva | `docs/BLOCK_07_EVIDENCE.md` |
| Resultados nuevos en `docs/validation/` | `S31-phases.json`, `S31-compat.json`, `S31-scale.json`, `S31-tick.json`, `S31-wire.csv`, `S31-interest.csv`, `S32-loopback.json`, `S35-final.json` |
| Control y seguimiento en `docs/` | `BLOCK_STATUS.md`, `BLOCK_07_CHECKLIST.md`, `VERIFICATION_REPORT.md`, `DEVELOPMENT_PROGRESS.md`, `NEXT_ACTIONS.md` |
| Referencias actualizadas en `docs/` | `IMPLEMENTATION_PLAN.md`, `COMPETITIVE_MATRIX.md`, `TECHNICAL-AUDIT.md`, `VALIDATION.md`, `SDK.md` |

## Auditoría independiente del bloque 07

**Auditoría independiente bloque 07** `APPROVED` `149d6b3336eac4ff6816a91d7c23f49254cbc111`

El 26 de diciembre de 2026 el revisor independiente contrastó las secciones 31 a 35 con los enunciados conservados, el código y los resultados. Recalculó medianas, cotejó las 72 entradas y salidas y revisó los casos de rechazo del ejecutor y la procedencia. Tras finalizar MSVC comprobó los XML y las huellas en las tres configuraciones. Confirmó los 94 criterios y los controles previos sin detectar omisiones, fallos ni regresiones que impidan el cierre. Los cambios posteriores a la revisión funcional se limitan a documentación y evidencia en `docs/`.

## Entrada del bloque 06

25 de diciembre de 2026. La rama principal local y remota coincide en `af0f168`. El control `python scripts/check_blocks.py --close 5` confirmó el cierre antes de cambiar el bloque activo. Se conserva la aprobación funcional de `7bc550c`. Se cotejaron los apartados 26 a 30 de la directiva original con la [lista de 104 requisitos](BLOCK_06_CHECKLIST.md). Ningún resultado anterior se contabiliza automáticamente. La ejecución se limita al mundo simulado de VIMP.

| Orden | Inventario inicial | Evidencia por obtener |
| --- | --- | --- |
| S26 · 18 | El laboratorio de escala ya observa los procesos, la duración del tick y la codificación. Hay bancos de interés y protocolo. | Medir periódicamente, comparar las 15 técnicas en escenarios equivalentes, documentar costes y contrastar el cambio con la base. |
| S27 · 18 | Hay migrador, perfiles Lua, grabación de escenarios, panel y actualizador. | Comprobar recursos y aislamiento, desincronización, herramientas gráficas conectadas a datos efectivos, recuperación, compatibilidad y regresiones. |
| S28 · 20 | CTest y flujos de construcción y almacenamiento, opciones de instrumentación. | Revalidar tras los cambios, análisis, entradas acotadas, sanitizadores compatibles, cobertura, dependencia y entrega trazables en entornos limpios. |
| S29 · 25 | Guías y ejemplos existentes de instalación, protocolo, servicios y SDK. | Contrastar con implementaciones probadas y cubrir contratos, valores, límites y ejemplos que falten. |
| S30 · 23 | Instrucciones, historial, decisiones, control de bloques y mediciones. | Completar matrices, deuda y decisiones, probar reanudación y auditoría incremental. |

Dependencias transversales de cierre. Se requieren el historial completo de Git para G11 y los cierres previos, compiladores Windows y Linux, navegador para los recorridos gráficos, motores de almacenamiento en sus configuraciones y auditoría independiente de la revisión funcional. Los doce controles se comprueban por separado.

### S26-01

25 de diciembre de 2026. [Tres repeticiones con muestreo por segundo](validation/S26-before.json) sobre el motor af0f168, Windows x64, Ryzen 5 3600, 32 GiB, Release LLVM MinGW. El [laboratorio](SCALABILITY.md) ejecutó una instancia con clientes en movimiento y Lua. Repetir tres veces con salidas distintas A.json, B.json y C.json.

```powershell
cmake --build --preset windows-mingw --target vimp-load-bots
python -B tests/scale.py --tool build/windows-mingw/bin/vimp-load-bots.exe --stages 100 500 1024 --duration 8 --out A.json
python -B tests/tick_profile.py --revision af0f168 --out perfil.json A.json B.json C.json
ctest --preset windows-mingw -R '^vimp-scale-smoke$'
```

Medianas independientes en ventanas de ocho segundos. Las tres etapas son tiempo transcurrido acumulado en ticks. La CPU y el pico de RAM incluyen clientes y transporte. El pico incluye la rampa.

| Bots | Lua y lista ms | Sondeo sin codificación ms | Codificación ms | Tick p95 ms | CPU ms | Pico MiB | Tardíos |
|---|---|---|---|---|---|---|---|
|100|1,30|54,86|1,44|1,55|140,63|19,86|0|
|500|1,44|312,85|60,09|9,93|1906,25|57,74|0|
|1024|1,53|861,53|203,43|28,46|6015,63|116,36|2|

El sondeo en Server::poll domina el coste. La preparación de fragmentos en el envío de vistas ya supone cerca del 19 % del tiempo de tick a 1024 clientes. El resto incluye transporte y selección por observador. El banco de interés inicial midió 17,43 µs por consulta densa frente a 14,41 µs de barrido. Se evaluará la selección sobre datos inmutables antes de cambiar el hilo de aplicación. La prueba de escala pasó y verifica la suma de fases y el rechazo de mezclar tiempos de mundos distintos. Se repetirá esta serie tras modificar la ruta de envío.

### S26-02

El [banco](../tests/view_jobs.cpp) ejecuta WorldInterest::select con 1024 jugadores cada 1,8 unidades y 512 observadores sobre el mismo índice inmutable. Cada salida se compara íntegramente con la serie. En Release sobre el equipo de S26-01, 19 vueltas por configuración, [medianas](validation/S26-jobs.csv) de 4151,6 µs en serie y 1319,1 µs con cuatro hilos nuevos. Compilar el objetivo vimp-view-jobs, ejecutar el binario sin argumentos y correr CTest vimp-view-jobs para la regresión corta. Ambos pasaron. La aplicación sigue mutando el mundo en un hilo.

### S26-03

[Planificador experimental](../tests/view_jobs.cpp). Una instantánea de entrada alimenta trabajos por intervalos disjuntos. La comparación depende de que todos terminen. El banco vacía los trabajos pendientes incluso al recibir una excepción. [Mediciones por fase](validation/S26-jobs.csv). Con cuatro trabajadores y cuatro tareas de 128, envío 5,6 µs, ejecución por tarea 1123,8 µs y espera de todas las dependencias tras publicar 1200,5 µs. La espera incluye trabajo concurrente. Con 512 tareas el productor pasa 1241,6 µs publicando y esperando espacio.

### S26-04

[Coste de creación, cola y reutilización](validation/S26-jobs.csv). Workers usa hasta ocho pendientes. Con cuatro hilos de vida larga y lotes de 128, crear el grupo cuesta 70,9 µs. La mediana por ronda baja a 1205,7 µs. El p95 desde el envío hasta el inicio pasa de 108 a 6,9 µs frente a cuatro hilos nuevos. Con tareas de un observador, los grupos de uno, dos y cuatro hilos tardan 5001,8, 2452,8 y 1303,9 µs. El contador incluye el bloqueo del productor. Preservar como laboratorio hasta demostrar beneficio en el tick completo.

### S26-05

[Objetivo vimp-entity-bench](../tests/entity_bench.cpp), sin argumentos en Release del equipo de S26-01. La prueba corta vimp-entity-bench y vimp-tests pasaron. [Contadores de la carga](validation/S26-entities.csv). Cien ciclos de 500 vistas completas de 64 entidades. Crecimiento dinámico, 350000 asignaciones y 96,26 ms. Reserva previa, 50000 y 68,22 ms. Mantener los vectores y vaciarlos, 500 y 11,63 ms. El pico de bytes vivos de los buffers se mantiene en unos 2 MB. El RSS de proceso muestreado al llenar las vistas fue de 5,36 a 5,74 MB, incluye el asignador y arrastre entre escenarios. Se comparan los mismos identificadores mediante suma de control.

### S26-06

[5000 ciclos de vehículo](validation/S26-entities.csv). Crear el almacén cada vez tardó 70,24 ms y reutilizar su ranura 0,93 ms. Se comprueban ID anterior, posición, estado, animación, salud y vehículo al renacer. La prueba de [actores](../tests/entity_tests.cpp) también escribe cada componente opcional y rechaza referencias caducadas. Conservar las generaciones actuales.

### S26-07

[Recorridos](validation/S26-entities.csv) por 64, 500 y 1024 entidades. Se leen 2048000 coordenadas en el último caso, con paso de 72 bytes en el vector de entidades frente a 24 en el de posiciones. 1494 y 1503 µs para la misma suma. No se observa una ventaja consistente al separar posiciones. El paso describe direcciones lógicas, sin atribuir fallos de caché por hardware.

### S26-08

[EntityStore](../engine/entities/entity_store.cpp). En 2000 rondas, actualizar 64, 500 y 1024 posiciones por ronda tomó 1,16, 9,16 y 18,89 ms. Consultar por identificador y verificar las coordenadas tardó 1,09, 8,44 y 17,40 ms. [Datos por tamaño](validation/S26-entities.csv) y prueba de igualdad en components.

### S26-09

VIMP ya usa EnTT. [Comparación](validation/S26-entities.csv) con un vector denso de objetos de idénticas posiciones, validación de coordenadas y salida materializada. A 1024 objetos, 28,72 ms para 2000 instantáneas con EnTT y 5,32 ms para copias densas. La base plana conoce los índices y carece de generaciones y composición opcional. Se conserva EnTT para el ciclo de vida y se trabaja sobre vectores para la lectura de vistas.

### S26-10

[Interés](../tests/interest_bench.cpp), ejecutar vimp-interest-bench. Se comparan las entidades completas con el barrido independiente para 500 observadores, alternando orden en nueve repeticiones. [Medianas](validation/S26-interest-before.csv). A 1024 entidades dispersas, reconstruir cuesta 147,2 µs y cada consulta 1,17 µs frente a 1,81 en barrido. En zona densa, 10,7 µs y 17,11 frente a 14,12. La clasificación por distancia y las consultas de retención son candidatas a simplificación.

### S26-11

[Resultados con cuatro hilos](validation/S26-jobs.csv). Para 512 vistas en lotes de 1, 16 y 128, medianas de 1304, 1197 y 1206 µs por ronda y p95 de 1477, 1390 y 1381 µs. Equivalen a unas 393, 428 y 425 mil vistas por segundo en la mediana. Cada tarea más gruesa reduce coordinación pero retrasa la entrega individual. La salida final se comprueba antes de cada nueva ronda.

### S26-12

[Counter y memory](../tests/entity_bench.cpp) instrumentan solicitudes al asignador subyacente. En [esta implementación](validation/S26-entities.csv) con vistas de 4096 bytes el pool PMR hizo 50000 solicitudes y pidió 206 MB acumulados en 76,37 ms. La reserva ordinaria pidió 204,8 MB en 68,22 ms y tuvo menor RSS muestreado. Conservar el asignador estándar. Evaluar en el camino real la eliminación de asignaciones temporales sin añadir un pool global.

### S26-13

[Prueba de préstamos](../tests/wire_bench.cpp). La vista de PreparedWorldFragment solo se consume dentro de la llamada y antes del próximo cambio de sesión. Lo que deba sobrevivir se copia. Tras cambiar 200000 veces de destinatario se valida la copia original y cada mensaje decodificado. [Resultados](validation/S26-wire.csv), equipo de S26-01. El préstamo evitó 39800000 bytes de copia intermedia y redujo 103,91 a 92,15 ms. No se atribuye copia cero al transporte. Pasaron vimp-protocol-tests y vimp-wire-bench. Ejecutar vimp-wire-bench sin argumentos para el informe completo.

### S26-14

[Distancias al cuadrado](../tests/wire_bench.cpp) de 1024 posiciones por 10000 centros, comparación exacta en cada ronda. En x64 con vectorización automática desactivada en el bucle escalar, [5345 frente a 2844 µs](validation/S26-wire.csv) con SSE2. La ruta normal de selección trabaja con enteros, celdas dispersas y condiciones de retención. La medición con dos vectores contiguos de dobles no justifica convertir el mundo para usar SSE2.

### S26-15

[Loopback UDP](validation/S26-wire.csv), 30000 datagramas por perfil. Se codifica, envía, recibe y decodifica cada fragmento de ocho objetos, comprobando contenido y tamaño. Se miden bytes de aplicación y tiempo de CPU de proceso, sin cabeceras del transporte. Con coordenadas cero, 5970000 a 2279862 bytes, CPU 234,38 a 250 ms y latencia p95 de 8,1 a 8,6 µs. Con campos densos, 5970000 a 5909862 bytes, CPU 234,38 ms en ambas mediciones con la resolución de Windows y p95 de 8,1 a 8,3 µs. Se conserva selección adaptativa negociada con retorno al original si no ahorra espacio. La suite de protocolo cubre ese retorno.

### S26-16

[Cola asíncrona](../tests/view_jobs.cpp) con capacidad ocho y contrapresión. [Ensayo de saturación](validation/S26-jobs.csv). Con cuatro trabajadores y 9728 trabajos individuales, la cola llegó al límite, hubo 5165 esperas del productor, p95 de despacho de 31,8 µs y mediana de drenaje de 54,1 µs por ronda. Cada futuro concluyó antes de comparar las 512 vistas de esa ronda. La prueba corta CTest también cubre los grupos de uno y dos trabajadores.

### S26-17

Repetición del [perfil de entrada](#s26-01) sin variar equipo, preset, clientes, configuración ni duración. Tres ejecuciones en [af0f168](validation/S26-before.json) y tres con [1921588](validation/S26-after.json). El [informe](validation/S26-comparison.json) se reproduce con el [procedimiento de comparación](BENCHMARK_RESULTS.md#selección-de-vistas-y-perfil-de-tick-del-bloque-6). Los dos binarios completaron su movimiento, convergieron a cero mm y cerraron las sesiones.

| Bots | Tick p95 antes y después en ms | Trabajo total antes y después en ms | RTT p95 antes y después en ms |
| --- | --- | --- | --- |
|100|1,55 → 1,26|57,61 → 50,75|31,25 → 32,13|
|500|9,93 → 8,05|374,17 → 321,13|38,67 → 40,05|
|1024|28,46 → 21,62|1062,39 → 841,08|70,79 → 75,99|

El comparador devolvió 1 por los incrementos de RTT, CPU de proceso a 100 y 500 y pico de RAM a 500. Se investigó con una segunda serie ABBA. Se recompiló interest.cpp en [A](validation/S26-control-A.json) y [B](validation/S26-control-B.json) con la misma orden de compile_commands.json y se enlazó el objeto antes de las mismas bibliotecas de vimp-load-bots. A 500 y 1024 el tick p95 bajó de 9,83 a 7,73 y de 26,93 a 20,22 ms. La CPU total bajó de 2008 a 1859 y de 5414 a 5148 ms. Diferencias de RSS de 0,24 MiB. RTT de 39,36 a 36,47 y de 69,07 a 70,02 ms. La variación del RTT y la CPU no permiten concluir una mejora general de transporte o proceso. Con 100 la subida de CPU fue de 62,5 ms en ocho segundos. Mantener estas métricas visibles. CTest de escala pasó con el detector automático, caso de aumento del 25 % e incompatibilidad de perfiles.

### S26-18

Se conserva [el cambio 1921588](https://github.com/ROCLIC/VIMP/commit/1921588b47a5c3af4bc65fb629d5400c88e52b19). La selección consulta la vista previa solo en el anillo exterior, reserva según el tamaño conocido y usa partición cuando hay más candidatos que plazas. El orden estable por ID se aplica al final. [Antes](validation/S26-interest-before.csv) y [después](validation/S26-interest-after.csv) sobre 500 observadores, nueve repeticiones. De 981 a 699 ns para mundo pequeño, 1168 a 855 ns disperso y 17107 a 8885 ns denso. Todos coinciden con el barrido de referencia. Pasaron cinco casos WorldInterest, incluido el [corte con empate](../tests/position_tests.cpp), y vimp-view-jobs. No se introducen otros hilos de aplicación, un nuevo ECS ni conversiones SIMD en la ruta de producción. La simplificación aporta beneficio de tick repetido sin cambiar el contrato de visibilidad.

### S27-01

Revalidación de f6c7b6a en Release. Compilar vimp-resource, vimp-client y vimp-server. CTest vimp-sdk-smoke pasó en 3,77 s. [verify_analysis y verify_manifest_audit](../tests/sdk_smoke.py) distinguen invocaciones soportadas y parciales, funciones de juego, dependencias ausentes y declaraciones inválidas. El caso excluye literales, comentarios y funciones locales homónimas. El mensaje incluye ubicación y motivo para corregir la fuente.

### S27-02

[Corpus del migrador](../tests/migration_cases.py) y [prueba integral](../tests/migrated_resource_smoke.py). CTest vimp-migrated-resource-smoke pasó en 6,21 s. El recurso convertido ejecutó los comandos de ambos contextos, recibió los precios 7 y 19 y confirmó escritura, lectura y evento de ida y vuelta. Se conserva el alcance portátil documentado en el [SDK](SDK.md).

### S27-03

[verify_cpu](../tests/sdk_smoke.py) usa dos VM durante 180 ticks, una inactiva y otra con mil escrituras por paso. Se validan muestras de CPU por recurso, memoria actual y pico. [vimp-resource-profile-smoke](../tests/resource_profile_smoke.py) pasó en 4,15 s con los dos recursos del puerto y al menos dos observaciones de contadores crecientes. Permite identificar el recurso que consume tiempo sin atribuirle el proceso entero.

### S27-04

[Prueba del supervisor](../tests/resource_profile_smoke.py) en modo de fallo. CTest vimp-resource-failure-smoke pasó en 4,13 s. Una sola desactivación de runaway por exceso de ejecución, un tick, memoria liberada y baliza y marcador operativos para el visitante. El perfil conserva nombre y causa.

### S27-05

[Configuración](SCRIPTING.md#presupuestos-de-recursos-del-dedicado) en el dedicado. Los límites de instrucciones y heap se aplican en [ScriptRuntime](../engine/scripting/script_runtime.cpp). [ResourceManager](../engine/resources/resource_manager.cpp) conserva la política del operador al recargar y mide el trabajo de CPU del hilo por tick para cada recurso configurado. El control de CPU actúa al retorno del tick y se complementa con los límites cooperativos de Lua.

Release windows-mingw, objetivos vimp-tests, vimp-server, vimp-client y vimp-resource. Pasaron Config.AcceptsOnlyBoundedResourceBudgets y [ResourceTest.IsolatesCpuInstructionAndHeapBudgetsAcrossReload](../tests/resource_tests.cpp). Se provocaron tres fallos distintos por ciclo en cinco VM y se comprobaron dos vecinas sanas antes y después de recargar. La configuración rechaza nombres sin script, campos desconocidos y excesos de rango. Los cuatro recorridos de S27-01 a S27-04 se repitieron sin fallos. El dedicado ejecutó la prueba de fallo del puerto con el presupuesto del recurso runaway reducido.

### S27-06

[Grabación y reproducción](../tests/scenario.py) con semilla 42, ocho pasos, conductor, pasajero y peatón. CTest [vimp-scenario-smoke](../tests/scenario_smoke.py) pasó en 5,50 s en la misma compilación con vimp-scenario. Se compararon tiempos simulados, recursos, posiciones, acciones, errores y reconexión. Los tiempos de pared se separan del estado determinista. La perturbación de un milímetro se detectó en el cuarto paso.

### S27-07

[Diagnóstico](../tests/scenario.py) y [regresión](../tests/scenario_smoke.py). Las grabaciones guardan cada réplica al converger simultáneamente los clientes. Si se agota el plazo se emiten los estados esperado y observado con tiempo y destinatario. La prueba cambió un milímetro y retiró otra entidad del observador 1 en el paso 3. Se obtuvo código 1, ambos ID y el instante exacto. La referencia íntegra dio una lista vacía. vimp-scenario-smoke pasó en 5,48 s.

### S27-08

[Proceso del laboratorio](../tests/inspect_world.cpp) y [visor](../tests/inspector.html) sobre dos clientes locales. [Instrucciones](SCENARIOS.md#inspector-de-sesiones-locales). CTest vimp-inspect, vimp-scenario-smoke y vimp-inspector-browser pasaron en 21,88 s en Release con Chromium. El recorrido cambia de observador y entidad y verifica estados sucesivos dentro y fuera de la vista. En la primera ejecución la espera con evaluación de texto chocó con la política del navegador. [La prueba](../tests/inspector_browser.py) espera ahora elementos visibles sin relajar esa política.

### S27-09

[Medición de transporte](../tests/transport_conditions.py) desde el [servicio local](../tests/inspector.py). La interfaz ejecutó perfiles de 0 ms y 0 % con mediana RTT 30,5 ms y 0 descartes de 230 y de 35 ms y 5 % con RTT 100,1 ms y 11 de 231. Se comprobaron dos barras y los rechazos de origen ausente y parámetros fuera de rango.

### S27-10

[Selección real](../tests/inspect_world.cpp). El segundo jugador se desplaza dos unidades al este. Se compara cada lista de posiciones recibida con WorldInterest::select sobre el estado autoritativo, incluida la memoria de retención. Se exige que las dos vistas difieran al menos una vez y que el objeto lejano siga excluido. En la muestra del navegador el jugador 3 recibió 3 y 4 y el jugador 4 recibió 1, 3 y 4.

### S27-11

[Client::handle](../client/client.cpp) suma mensajes y bytes entrantes por conexión. El observador activo recibió 418 mensajes, 18844 bytes y 68 respuestas de latido. El segundo recibió 373 mensajes, 18286 bytes y 13 respuestas. Las tasas de transporte mostradas fueron 29,37 y 25,78 paquetes recibidos por segundo. Las cantidades varían con la ejecución.

### S27-12

[Recorrido de capturas](../tests/inspector_browser.py). Se captura el marcador primero dentro y después fuera del radio, se exige un cambio con identificador y se consulta la primera captura para distinguirla de la segunda. La herramienta separa las últimas 16 capturas locales de la grabación persistente del escenario.

### S27-13

En f5b6b75 se compiló windows-mingw completo. [vimp-managed-smoke](../tests/managed_smoke.py) pasó en 15,49 s. El supervisor detecta puerto 0, termina sin PID residual y conserva el diagnóstico. Restaurada la configuración, el proceso vuelve a running y se detiene limpiamente. El recorrido también reinicia una flota persistente de dos vehículos y verifica la base SQLite.

### S27-14

[vimp-launcher-update](../tests/launcher_update.py) pasó en 5,03 s. De la entrega firmada 2 alterada regresa a la 1 manteniendo el máximo 2. Reanuda una transferencia parcial a la 3, rechaza una imagen inválida, manifiestos alterados, llave ajena y datos dañados. Verifica la instalación final 7 y que los originales siguen idénticos. Es una prueba Windows con repositorio de ensayo.

### S27-15

[Laboratorio de medición](BENCHMARK_RESULTS.md#selección-de-vistas-y-perfil-de-tick-del-bloque-6). El mismo ejecutable genera series por segundo, exige movimiento, convergencia, cierre y perfiles de Lua y guarda datos de error si falla la ejecución. Tres repeticiones por carga, dos revisiones y serie alternada en [S26-17](#s26-17). Se volvió a ejecutar vimp-scale-smoke para validar la instrumentación con dos procesos independientes.

### S27-16

[Matriz de compatibilidad](validation/S27-compatibility.json). Se verificó el ZIP público de Windows x64 de la [Alpha](https://github.com/ROCLIC/VIMP/releases/tag/v0.1.10-alpha) contra su SHA-256 publicado. BUILD-INFO.json identifica el código e91b158. La candidata f5b6b75 y la publicada declaran 0.1.10 Alpha con artefactos distintos. [El comprobador](../tests/compatibility.py) contrasta VERSION.txt o los metadatos de la entrega con ambos ejecutables, comprueba el rechazo de una versión deliberadamente falsa y ejercita todas las parejas de cliente y servidor. Cada una produjo dos snapshots distintos durante 1400 ms de cliente, con desconexión limpia. El alcance es el modo de movimiento compartido entre estas revisiones.

```powershell
python -B tests/compatibility.py build/windows-mingw/bin --reference VIMP-0.1.10-windows-x64 --out matriz.json
ctest --preset windows-mingw -R '^vimp-version-matrix$'
```

CTest repite automáticamente la comprobación positiva y negativa de la candidata en cada sistema. El cruce con la entrega histórica necesita además la referencia extraída con su BUILD-INFO.json.

**Ampliación tras la auditoría.** Contra la Alpha 0.1.9 se repitió la misma prueba automática de [cuatro cruces](validation/S30-compatibility-019.json) entre versiones distintas y se verificó el [producto de tres servidores por tres clientes](COMPATIBILITY_MATRIX.md#cruce-de-dos-versiones-públicas-con-desarrollo). El comprobador exige sesiones, snapshots y salida limpia con movimiento solicitado. El control adicional observa el desplazamiento en la consola y no certifica por sí solo convergencia.

### S27-17

[Informe automático](../tests/compare_profiles.py) con revisiones, escenario, tolerancia, valores de cada variante, variación y aviso. [Ejemplo real de comparación](validation/S26-comparison.json). En la regresión controlada de [vimp-scale-smoke](../tests/scale_smoke.py) se incrementa exclusivamente el p95 de tick del perfil de una instancia medida un 25 %. Con tolerancia 10 % solo se señala esa métrica y se comprueba el tamaño de la instancia. También se rechazan cargas incompatibles. Pasaron ambas pruebas CTest de matriz y escala.

### S27-18

| Problema | Ventaja de VIMP y comprobación |
|---|---|
| Scripts incompatibles y conversión manual | [Análisis por línea](#s27-01) y [conversión ejecutada en ambos lados](#s27-02). |
| Un recurso consume el tiempo o la memoria de sus vecinos | [Perfiles](#s27-03), [supervisor](#s27-04) y [cuotas diferenciadas](#s27-05) con recarga. |
| Diferencia difícil de reproducir | [Reproducción](#s27-06) y [diagnóstico por ID](#s27-07), con un milímetro de diferencia comprobado. |
| Dudas sobre movimiento, visibilidad y coste por jugador | [Inspector](#s27-08), [simulación de red](#s27-09), [vistas reales](#s27-10), [tráfico](#s27-11) y [capturas](#s27-12) que separan estado y transporte. |
| Fallos al operar y actualizar | [Recuperación](#s27-13) y [reversión](#s27-14) con daños controlados. |
| Incorporar un cambio con degradación inadvertida | [Perfiles repetibles](#s27-15), [matriz de versiones](#s27-16) y [alertas de regresión](#s27-17). |

### S28-01

Sobre 293a9ab en Windows MinGW Release, cmake --build --preset windows-mingw --parallel 4 y ctest --preset windows-mingw. Los XML de GoogleTest registraron 322 casos en vimp-tests, 66 en vimp-protocol-tests y 15 en vimp-storage-tests, sin fallos ni desactivaciones. Los conjuntos se solapan. [Protocolo](../tests/protocol_tests.cpp), [reensamblado de estados](../tests/world_assembly_tests.cpp) y [códec de persistencia](../tests/resource_database_tests.cpp) se ejercitan aisladamente, con secuencias reproducibles. [CI de la base de cuotas](https://github.com/ROCLIC/VIMP/actions/runs/51762738226) y [CI del incremento](https://github.com/ROCLIC/VIMP/actions/runs/51880887767). La revalidación integral se comprueba al cierre.

### S28-02

El mismo XML principal recoge 134 casos [de red](../tests/network_tests.cpp) sobre las dos caras de la conexión y 32 [de recursos](../tests/resource_tests.cpp) con adaptador, ciclo de carga y comunicación Lua. Los 29 de [ScriptRuntime](../tests/script_tests.cpp) incluyen permisos, fallos y cuotas. Pasaron los tres grupos. Las pruebas de persistencia se ejecutan además en el [flujo de bases de datos](../.github/workflows/storage.yml).

### S28-03

Recorridos con binarios reales de este bloque. [Servidor y cliente de recursos migrados](#s27-02), [dos clientes y navegador](#s27-08), [operación mediante supervisor](#s27-13), [actualización y reversión](#s27-14) y [sesiones entre revisiones](#s27-16). Sus pruebas comprueban resultados de proceso además de los estados visibles.

### S28-04

Regresiones reproducidas. [Empate en el corte de proximidad](#s26-18) con cinco casos WorldInterest, [ciclo de vida de los presupuestos](#s27-05) con pérdida de VM y recarga, [diagnóstico alterado](#s27-07) con posición y entidad ausente. Para el panel se mantienen los [casos de publicación concurrente](#revalidación-del-panel) y la prueba completa de navegador, incluidos en la [CI de Windows](https://github.com/ROCLIC/VIMP/actions/runs/51762738226/job/160021504725).

### S28-05

[Prueba de estrés](#s26-17) hasta 1024 jugadores simulados en una instancia, con rechazo de cargas no admitidas por [el coordinador](../tests/scale_smoke.py). [Saturación asíncrona](#s26-16). Se preservan los tiempos fuera de plazo, picos de memoria y el coste de CPU junto al número de movimientos. No se extrapola a usuarios reales.

### S28-06

[Generador de estados](../tests/state_properties.cpp) en Release LLVM MinGW, objetivo vimp-state-properties. Pasaron 10000 semillas de 1447644496 a 1447654495 y se repitió la última individualmente. Cada semilla genera de 0 a 64 entidades con coordenadas extremas y ordinarias, negociación de compresión, orden y duplicados. Se exige publicar exactamente una vez la instantánea original. Complementa los 10000 buffers acotados de Protocol.RandomInputsStayBounded y la entrega parcial de WorldAssembly. El ejecutable registra cada tramo de 256 antes de ejecutarlo y añade la semilla fallida a state-failures.txt en caso de excepción. Reproducir con vimp-state-properties seguido por el número decimal. [CI](../.github/workflows/build.yml) conserva logs y semillas en caso de fallo.

### S28-07

Clang-Tidy 23.1.7, Windows x64, sobre 293a9ab más el generador anterior. Se analizaron seis unidades y sus cabeceras. Diez advertencias iniciales. Se corrigieron la reserva de hilos por ronda, el paso por referencia de stop_token, los paréntesis de lambda y el vaciado explícito de la salida del generador. Los dos bancos pasaron de nuevo. Se conservan seis avisos revisados en cabeceras. ErrorCode conserva sus 16 bits por el formato del protocolo. Cinco inicializadores redundantes de campos opcionales, texto y máscara mantienen valores predeterminados explícitos en tipos agregados.

```sh
clang-tidy --checks='-*,performance-*,modernize-use-nullptr,readability-redundant-*,bugprone-use-after-move,bugprone-branch-clone,bugprone-narrowing-conversions' engine/synchronization/interest.cpp engine/synchronization/world_assembly.cpp engine/protocol/protocol.cpp tests/state_properties.cpp tests/view_jobs.cpp tests/wire_bench.cpp -- -std=c++23 -I.
```

### S28-08

[Linux 5f631ca](https://github.com/ROCLIC/VIMP/actions/runs/51762738226/job/160021504337). La etapa Test native suite with address and undefined behavior sanitizers terminó correctamente. ASan instrumentó la compilación de pruebas nativas, protocolo y almacenamiento con el preset Linux y los tripletes de cmake/triplets/asan. El [flujo](../.github/workflows/build.yml) ahora añade las propiedades de estado y conserva los resultados del nuevo generador. Revalidar en la revisión de cierre.

### S28-09

[Misma ejecución Linux](https://github.com/ROCLIC/VIMP/actions/runs/51762738226/job/160021504337). UBSan se activó con VIMP_SANITIZERS y UBSAN_OPTIONS=halt_on_error=1. La etapa completó CTest sin interrupción de UBSan. Cobertura limitada a las pruebas instrumentadas. El [flujo adicional](../.github/workflows/native-checks.yml) separa las dos herramientas en el banco de reensamblado.

### S28-10

[Native diagnostics en e0a0df4](https://github.com/ROCLIC/VIMP/actions/runs/51881486260/job/160401613863) pasó en Ubuntu 24.04 con GCC 14.2.0. Se compiló tests/view_jobs.cpp con el selector real de interés, -pthread y -fsanitize=thread. TSAN_OPTIONS=halt_on_error=1. Se completaron las trece variantes de vimp-view-jobs --check sin avisos, incluyendo saturación, creación y destrucción de trabajadores y comparación de resultados. Alcance del control de carreras limitado al banco concurrente Linux. En el mismo trabajo se ejecutaron por separado las 10000 semillas con ASan y UBSan.

### S28-11

[Informe de líneas ejecutadas y ausentes](validation/S28-coverage.json), extraído del [artefacto 17886301014](https://github.com/ROCLIC/VIMP/actions/runs/51881486260/artifacts/17886301014). Los bancos de entrega de fragmentos y trabajo concurrente ejecutaron 189 de 745 líneas instrumentables de protocol.cpp, 41 de 110 de world_assembly.cpp y 62 de 64 de interest.cpp. La medición no representa la suite completa. El informe detalla los huecos por número de línea, entre ellos las rutas de deltas y mensajes ajenos a las posiciones. Se regenera con gcov-14 y [coverage_report.py](../scripts/coverage_report.py) en el [flujo](../.github/workflows/native-checks.yml). Si falta una unidad o ningún contador se ejecutó, falla.

### S28-12

[Construcción y pruebas publicadas](https://github.com/ROCLIC/VIMP/actions/runs/51762738226) con Windows y Linux, empaquetado, recorridos sobre la instalación Linux y carga del artefacto. [Diagnósticos](https://github.com/ROCLIC/VIMP/actions/runs/51881486260), [tres servicios SQL](https://github.com/ROCLIC/VIMP/actions/runs/51881486269) y [despliegue del sitio](https://github.com/ROCLIC/VIMP/actions/runs/51759684436) completados. La creación de una versión pública es una operación independiente. En la revisión 293a9ab pasaron 51/51 pruebas locales de CTest en 422,83 s antes de incluir el banco de semillas.

### S28-13

En e0a0df4, dos árboles CMake nuevos, misma raíz y dependencias, Clang 23.1.7, CMake 4.5.1 y [procedimiento MinGW](DEVELOPMENT.md#repetir-una-compilación-y-actualizar-dependencias). Ambas construcciones completaron 87 pasos y dos snapshots por sesión. SHA-256 idénticos por par, cliente `4c57e75bfd322b2c9f02016b569b86825935fef503cec4d1e530aa33750362a1` y servidor `e9129e78521f2dfa337955f9d49b03dc15303758d2b3f2ba58f733760c8b7d81`. En [Linux](https://github.com/ROCLIC/VIMP/actions/runs/51881486260), dos compilaciones independientes de vimp-view-jobs dieron `f7fdbbed2c64ab521326c1ebda715d4385c09589a7ce40bd153135762960d337`. Comparaciones dentro de cada entorno.

### S28-14

Se cotejaron las 10 dependencias directas y GoogleTest del [manifiesto](../vcpkg.json) con status de x64-mingw-release, incluidas revisiones de puerto. Las once instaladas concuerdan con [versiones y licencias](../THIRD_PARTY_NOTICES.md). El checkout de build.yml coincide con builtin-baseline. [Proceso de actualización](DEVELOPMENT.md#repetir-una-compilación-y-actualizar-dependencias) y [procedencia](../THIRD_PARTY.md).

### S28-15

Revisión local de entradas y ciclo de vida del [inspector](../tests/inspector.py), límites de recursos de S26 y generador de S28. El inspector podía esperar indefinidamente por una lectura y aceptaba cabeceras de longitud ambiguas. Se acotó cada espera de socket a 10 s, se exige longitud decimal única, cuerpo completo de 1 a 128 bytes y Host y Origin únicos al medir. Se rechaza Transfer-Encoding. El [recorrido de Chromium](../tests/inspector_browser.py) pasó en 14,71 s con los cuatro rechazos de formato, origen, rango y dos mediciones reales. El servicio es efímero y exclusivo de loopback. No exponerlo mediante proxy.

### S28-16

Las 19 publicaciones devueltas por GitHub tienen forma vM.m.p-alpha, etiqueta en origin, archivos asociados y versión base idéntica a VERSION.txt leído con git show en su revisión. [Inventario](validation/S28-releases.json) de v0.0.2-alpha a v0.1.10-alpha. En cada entrega actualizar VERSION.txt y version-semver juntos, distinguir protocolo de versión de producto y conservar SHA de compilación y etiqueta por separado como en [S27](validation/S27-compatibility.json).

### S28-17

Se verificó para cada etiqueta la presencia del encabezado de versión en el [historial](../CHANGELOG.md) y el commit de entrega. Se documentó 0.0.1 como antecedente sin etiqueta pública y se separaron los cambios en desarrollo de la descarga publicada. [Correspondencia de revisiones y paquetes](validation/S28-releases.json).


### S28-18

Matriz de 293a9ab. Se compararon los nombres de caso y los contadores de fallo, omisión y desactivación en los XML de Windows MinGW Release y del [trabajo Linux Release](https://github.com/ROCLIC/VIMP/actions/runs/51880887767/job/160399729791) (artefacto 17886625204). Las 46 pruebas de Linux pasaron también en Windows. Incluyen núcleo, protocolo, recursos, persistencia, CLI, SDK, NUI, panel, servicios, red, herramientas y navegador. Windows pasó además las cuatro del launcher nativo y vimp-nui-types-smoke con TypeScript instalado, 51/51. [Condiciones de registro](../CMakeLists.txt). El motor y los ejecutables de distribución siguen iguales desde esa revisión. El banco de propiedades añadido después pasó en [Windows](#s28-06) y en [Linux](https://github.com/ROCLIC/VIMP/actions/runs/51882271001). El cierre G04 y G05 requiere volver a cotejar la matriz final, incluido MSVC.

### S28-19

La diferencia de [build.yml](../.github/workflows/build.yml) desde af0f168 amplía el filtro de instrumentación y guarda semillas y LastTest.log aun si falla el trabajo. La suite principal se ejecuta sin filtro. CMake mantiene todos los casos anteriores y añade siete. [Incidencia del navegador](#s27-08), [avisos de análisis](#s28-07) y [hallazgos de entrada](#s28-15) con corrección o justificación. Un intento de recompilación invocó el envoltorio de Python de CMake sin su módulo. Al anteponer el directorio del binario de CMake 4.5.1 se completaron ambas construcciones. Las diferencias de plataforma y herramientas están identificadas en [S28-18](#s28-18).

### S28-20

Comparación de af0f168 a 8189dda en motor, ejecutables, scripts, pruebas y CI. Sin TODO, FIXME ni casos desactivados añadidos. El [adaptador](ADAPTER.md) representa un mundo simulado, las conexiones y los procesos de [inspección](#s27-08) se ejecutan realmente. Los pass del servidor local suprimen la traza de la URL privada, esperan el fin de la medida bajo cerrojo o cierran al interrumpir la consola. Los experimentos de [rendimiento](BENCHMARK_RESULTS.md) se distinguen del cambio en [selección de vistas](../engine/synchronization/interest.cpp). El [control de cierre](../scripts/check_blocks.py) exige evidencias y auditoría antes de aceptar el bloque.


### S29-01

[Arquitectura](ARCHITECTURE.md) contrastada con [objetivos CMake](../CMakeLists.txt). Se identificaron voz, controladores opcionales de almacenamiento, enlace directo de OpenSSL y la frontera entre bibliotecas, ejecutables y laboratorio.

### S29-02

Se corrigió la cabecera desactualizada de 16 tipos a 26. Comparación por ordinal de [Type y ErrorCode](../engine/protocol/protocol.hpp) con las tablas de [mensajes](PROTOCOL.md#mensajes) y errores, 26/26 y 12/12. Las 32 máscaras base equivalen a 1 desplazado por el bit de la fila. El formato binario sigue en versión 2. [Pruebas de protocolo](#s28-01) y [matriz entre revisiones](#s27-16).

### S29-03

[Recorrido de la red](ARCHITECTURE.md#seguir-una-actualización-de-extremo-a-extremo) desde la negociación hasta el receptor. Cotejado con Server::poll, grupos de 32 y límite de 256, ventana de PingTracker y [dos observadores](#s27-11).

### S29-04

[EntityStore](../engine/entities/entity_store.cpp) y [tipos](../engine/entities/kind.hpp) frente a creación, actualización, reciclado y visibilidad en [la guía](ARCHITECTURE.md#adaptador-simulado). El [banco](../tests/entity_bench.cpp) comprueba el ciclo y los resultados antes de informar tiempos.

### S29-05

[Acciones y respuestas](PROTOCOL.md#entrada-salida-y-pasajeros) frente a [servidor](../server/server.cpp). vimp-vehicle-fleet-smoke y vimp-vehicle-seating-smoke pasaron en ambas plataformas en [la matriz inicial](#s28-18). Conductor, tres plazas, radio de seis unidades y secuencia de solicitud por sesión.

### S29-06

[Frecuencia objetivo, límite por observador y recuperación](ARCHITECTURE.md#seguir-una-actualización-de-extremo-a-extremo). [Retención y desempate](PROTOCOL.md#relevancia-por-observador) cotejados con [el índice](../engine/synchronization/interest.cpp) y la [regresión](#s26-18). [Detección de réplicas distintas](#s27-07).


### S29-07

[Lua](LUA_API.md) y [restricciones](SCRIPTING.md) contrastadas con scripts/lua_reference.py --check sobre vimp-resource Release. 60 símbolos Lua y 3 natives coinciden con el binario. Cuotas y recarga en [S27-05](#s27-05).

### S29-08

[Contratos](SDK.md#registro-de-funciones-nativas) cotejados con vimp-resource natives. runtime_name 1.0 y length_2d 1.1 públicos en ambos lados, owned_exists 1.0 de servidor con world. En native-json, [2,1,1,3,4] devolvió 5 y [3,1,0,1] devolvió wrong_context.

### S29-09

[Selección y ciclo de vida](RESOURCES.md) y [esquema](../sdk/resource.schema.json). Se probaron inicio, comandos, permisos y desactivación de dependientes con [recarga](#s27-05) y [migración](#s27-02).

### S29-10

[NUI](SDK.md#puente-local-de-prueba) describe propietario, temas, tipos, foco y vista previa. vimp-nui-preview-smoke, vimp-nui-bridge-smoke, vimp-nui-demo-smoke y la variante TypeScript local pasaron en [S28-18](#s28-18). La vista previa tiene su propio host de prueba.

### S29-11

[Voz](PROTOCOL.md#extensión-de-voz-de-vimp), extensión 4, tramas PCM y Opus, habilitación, pulsador, permisos, mezcla y pérdida. [Pruebas de audio](../tests/voice_tests.cpp) y [sesiones](../tests/network_tests.cpp) en el ejecutable principal. Cobertura virtual, sin evaluación acústica del equipo del usuario.

### S29-12

[Migración, versiones, copia y restauración](RESOURCES.md#contrato-de-adaptadores-de-almacenamiento) frente a [pruebas SQLite](../tests/resource_database_tests.cpp) y [contratos PostgreSQL, MySQL y MariaDB](https://github.com/ROCLIC/VIMP/actions/runs/51882271569) aprobados. Distinguir esquema de recursos versión 1 y flota versión 2.

### S29-13

Se actualizaron [límites de recepción, credenciales, scripts, firmas y laboratorio](SECURITY.md). [Comprobaciones del inspector](#s28-15), [presupuestos](#s27-05) y [reversión](#s27-14).

### S29-14

[Launcher](LAUNCHER.md) desde el paquete Windows, selección, acceso directo, cuenta, favoritos y recientes. Cuatro recorridos locales de [S28-18](#s28-18) y [actualización](#s27-14).

### S29-15

[Directorio](DIRECTORY.md) y contratos de publicación, descubrimiento y jugador frente al [servicio](../services/directory_server.py). vimp-directory-contract y vimp-directory-smoke pasaron en [ambas plataformas](#s28-18).

### S29-16

[Mapa de rutas](PANEL.md#operaciones-http-del-panel-en-desarrollo) frente a [permisos](../services/panel_roles.py) y [controlador](../services/panel_api.py). El navegador, contención, rechazo y ciclo de vida pasaron en [S28-18](#s28-18). Se distingue aceptación de efecto comprobado.


### Corrección de la instalación en S29

En 8189dda, CTest Windows MinGW Release terminó con 51/52 en 407,05 s. vimp-install-provenance-smoke detectó que los enlaces relativos a las licencias de Barlow Condensed e Inter del inventario actualizado apuntaban fuera del conjunto instalado. Las fuentes pertenecen al sitio. [CMake](../CMakeLists.txt) instala ahora ambos avisos del repositorio con la misma estructura de rutas. Se amplió [la prueba](../tests/install_provenance_smoke.py) para comparar también su contenido byte a byte. Tras regenerar y compilar, la instalación aislada pasó en 0,35 s. La verificación completa de la corrección queda en G04 y G05.

### S29-17

[SDK](SDK.md#primer-recurso-en-una-operación) sobre una instalación nueva de a3e0ba9 en Windows. quickstart recursos piloto paired creó el manifiesto y confirmó Passed piloto en los dos contextos. La [prueba automática](../tests/sdk_quickstart.py) cubre el flujo del generador.

### S29-18

[Recorrido de instalación](DEVELOPMENT.md#arranque-comprobable-desde-una-instalación-nueva) en una ruta nueva con espacios. Tras la [corrección de licencias](#corrección-de-la-instalación-en-s29) el dedicado cargó piloto, escuchó en 127.0.0.1 puerto 30120 y terminó limpiamente tras 90 ticks en tres segundos. cli_smoke abrió dos sesiones. Harbor confirmó su evento de ida y vuelta. El [empaquetado Linux](../scripts/package_linux.sh) también prueba la instalación en [CI](https://github.com/ROCLIC/VIMP/actions/runs/51881486227/job/160401613986).

### S29-19

[Tabla de configuración](DEVELOPMENT.md#configuración-del-servidor) frente a [ServerConfig](../engine/core/config.hpp) y [validación](../engine/core/config.cpp). Faltaban cinco campos, incluido el radio de interés detectado al comparar las listas. Tras corregirlos, 20/20 nombres sin duplicados. Configuración predeterminada, escenario del puerto y [casos negativos de cuotas](#s27-05).

### S29-20

[Herramientas y presets](DEVELOPMENT.md) con las opciones adicionales de navegador, dependencias NUI y sanitizadores. [Dos árboles de construcción](#s28-13) y [checkout Linux con compilación, pruebas e instalación](https://github.com/ROCLIC/VIMP/actions/runs/51881486227/job/160401613986).

### S29-21

[Procedimiento](BENCHMARK_RESULTS.md#selección-de-vistas-y-perfil-de-tick-del-bloque-6). Se repitió compare_profiles sobre los datos publicados. Código 1 previsto por seis incrementos con tolerancia cero. SHA-256 del resultado idéntico al [archivo versionado](validation/S26-comparison.json), 387030a50846629591d8d0447caa0f7c0c00e7f36c266097eb90255b9711d448. [Control alternado](#s26-17) y alcance del RTT.

### S29-22

[Matriz de viabilidad](SDK.md#matriz-de-viabilidad-de-migración) y [ejemplo con proceso](../tests/migrated_resource_smoke.py). En a3e0ba9 vimp-migrated-resource-smoke pasó en 6,19 s, con consultas, comandos, estado compartido y valor almacenado. Los casos de aplicación completa no se certifican.

### S29-23

[Primer arranque](#s29-18), [llamadas nativas](#s29-08), [conversión](#s29-22) y [ejemplos de integración](INTERFACES.md#probar-un-cambio-de-contrato). En la nueva instalación las cuatro combinaciones servidor y cliente con la referencia publicada dieron dos snapshots cada una. Los fragmentos de referencia Lua exigen el contexto de cada función.

### S29-24

[Interfaces, estados y límites](INTERFACES.md) vincula cada familia al contrato y ejemplo correspondiente. Comprobados los [símbolos](#s29-07), [mensajes](#s29-02), [rutas de sesión](DIRECTORY.md#sesiones-de-jugador-de-la-api-v1) y [acciones del operador](PANEL.md#operaciones-http-del-panel-en-desarrollo).

### S29-25

[Cambios en desarrollo](../CHANGELOG.md), cuotas en [scripting](SCRIPTING.md), diagnóstico y tráfico en [escenarios](SCENARIOS.md), vistas y convergencia en [arquitectura](ARCHITECTURE.md), [mediciones](BENCHMARK_RESULTS.md) y [contratos](INTERFACES.md). Comprobación de destino y ancla en 1758 referencias locales de 18 archivos Markdown modificados, sin destinos rotos en esa pasada.


### S30-01

Se contrastaron [AGENTS.md](../AGENTS.md) y [desarrollo](DEVELOPMENT.md) con el árbol actual. C++23, separación de dependencias, mundo simulado, firma de fuente en 261 archivos y pruebas con CTest siguen vigentes.

### S30-02

[Comparación de VIMP](COMPETITIVE_MATRIX.md) con bases, revisiones y fuentes locales. Se identificó el carácter histórico de [la primera auditoría](TECHNICAL-AUDIT.md).

### S30-03

[Entradas y salidas de los incrementos](IMPLEMENTATION_PLAN.md) enlazadas desde [la hoja de ruta](ROADMAP.md). Las decisiones posteriores al bloque requieren instrucción independiente.

### S30-04

[Registro de desarrollo](DEVELOPMENT_PROGRESS.md) y [correspondencia de cambios con Git](validation/S30-revisions.json) desde la entrada hasta la corrección de instalación.

### S30-05

[Decisiones](ARCHITECTURE_DECISIONS.md) con alternativas medidas, efecto sobre los contratos y condiciones para revisarlas.

### S30-06

[Deuda técnica](TECHNICAL_DEBT.md) separa errores de aceptación de límites del ensayo e identifica mediciones necesarias por área.

### S30-07

[Resultados](BENCHMARK_RESULTS.md) y [perfiles de entrada](validation/S26-before.json) y [salida](validation/S26-after.json). [Regeneración del informe](#s29-21).

### S30-08

[Pasos para retomar](NEXT_ACTIONS.md#protocolo-de-reanudación-del-bloque-6) por estado del árbol, requisito, matriz de integración y auditoría.

### S30-09

[Matriz de compatibilidad](COMPATIBILITY_MATRIX.md) por área, contexto, versión y binarios. Los cuatro cruces se reprodujeron en la [instalación de a3e0ba9](validation/S29-installed.json).

### S30-10

[Inventario](../THIRD_PARTY.md), [licencias y versiones](../THIRD_PARTY_NOTICES.md) e [instalación](#corrección-de-la-instalación-en-s29). Sin incorporación de nuevas bibliotecas al motor durante el bloque.


### S30-11

El [comprobador](../scripts/check_blocks.py) reconoció 91/104 requisitos verificados hasta S30-10, uno activo y doce pendientes. Cada fila cerrada tenía enlace a evidencia. Se revisaron también 1908 referencias locales en 25 documentos sin destinos ausentes.

### S30-12

Las filas [pendientes](BLOCK_06_CHECKLIST.md) conservan el resultado que se debe demostrar. Los controles de cierre tienen dependencias de historial, auditoría, compilación y entorno descritas en [la entrada](#entrada-del-bloque-06).

### S30-13

Al cotejar la primera fila IN_PROGRESS con [Reanudar](NEXT_ACTIONS.md), ambas indicaron S30-11 y la conciliación con Git. La referencia cambia al guardar cada incremento.

### S30-14

[Incidencias y controles afectados](NEXT_ACTIONS.md#seguimiento-de-incidencias). Cero requisitos bloqueados en la conciliación. La espera de CI mantiene G04 y G05 abiertos. La instalación incorrecta de 8189dda se conserva como antecedente.

### S30-15

[13 revisiones](validation/S30-revisions.json) desde af0f168 hasta a3e0ba9 con SHA completo, autor y cambio obtenido mediante git show. Los 13 commits llevan la identidad ROCLIC.

### S30-16

Se cotejaron las rutas de cada [revisión](validation/S30-revisions.json) obtenidas con git diff-tree con las de git show --name-only. Coincidieron las 13 listas, 64 rutas distintas, altas y modificaciones sin bajas. Las revisiones de documentación posteriores se identifican en el acta.

### S30-17

[Informe local por prueba](validation/S30-suites.json). a3e0ba9 Windows Release con LLVM-MinGW y navegador. CTest 52/52 en 391,93 s, suite principal 322 casos, protocolo 66 y almacenamiento 15 con solapamiento. Cero fallos, errores, desactivaciones u omisiones en XML. El tiempo global de CTest en XML está truncado a segundos enteros.

### S30-18

[CSP del visor](#s27-08), [análisis estático](#s28-07), [envoltorio de CMake](#s28-19), [lecturas del inspector](#s28-15) y [licencias del paquete](#corrección-de-la-instalación-en-s29). El fallo de instalación de Windows también se reprodujo en [Linux, 46 de 47](https://github.com/ROCLIC/VIMP/actions/runs/51882271075/job/160404163104). La nueva suite local íntegra pasó.

### S30-19

[Siete decisiones](ARCHITECTURE_DECISIONS.md) enlazan el problema medido con el efecto esperado y las condiciones que justifican revisarlo.

### S30-20

El archivo [NEXT_ACTIONS](NEXT_ACTIONS.md) contiene identificador, operación y límites de alcance. Comprobar historial, árbol y resultado del control antes de continuar.

### S30-21

[Historial de cambios](validation/S30-revisions.json) y [progreso](DEVELOPMENT_PROGRESS.md) registran perfilado, bancos, optimización, cuotas, inspector, compatibilidad, calidad y la corrección de instalación. Cada revisión de documentación apunta a los resultados del área que modifica.


### S30-22

Se clonó de nuevo origin desde GitHub en una ruta vacía. La [revisión cb4aa9e](https://github.com/ROCLIC/VIMP/commit/cb4aa9e0b0491b89ac2a5bdba33023c2f5d074df) tenía árbol limpio. El [control](../scripts/check_blocks.py) confirmó los cinco cierres históricos, 102/104 requisitos y 1/12 controles del bloque 6. La fila activa y Reanudar coincidían en S30-22. El intento --close 6 rechazó S30-22, S30-23 y G02 a G12. La lectura terminó sin cambios locales.

### S30-23

Se verificó en esa copia que git diff entre a3e0ba9 y cb4aa9e fuera de docs estaba vacío. La corrección de instalación motivó revalidar las pruebas aplicables. La nueva documentación requiere revisión de enlaces y contratos. Los cierres anteriores permanecen trazados en [estado](BLOCK_STATUS.md) y el árbol de la lista del bloque siguiente es idéntico al de af0f168. Se mantiene la [auditoría independiente](IMPLEMENTATION_PLAN.md) como condición de cierre del bloque actual.


## Verificaciones de cierre del bloque 06

### Inventario del bloque 06

De af0f168 a cb4aa9e, git diff --name-status registra 35 altas, 41 modificaciones y ninguna baja. Se revisaron las 37 rutas fuera de docs, las declaraciones de compilación y los scripts de instrumentación. [Cambios por revisión hasta a3e0ba9](validation/S30-revisions.json) y [documentación de cb4aa9e](https://github.com/ROCLIC/VIMP/commit/cb4aa9e0b0491b89ac2a5bdba33023c2f5d074df). Sin cambios del manifiesto vcpkg, recetas, dependencias del SDK ni lista del bloque 7. El control de marcas verificó 261 archivos. git diff --check no comunicó errores.

La revisión funcional final 2588d26 añade una serie de rendimiento y modifica la prueba del panel tras esa primera conciliación. El [inventario ampliado](validation/S30-inventory.json) identifica 16 commits de ROCLIC hasta la candidata, 36 archivos nuevos y 42 modificados respecto a af0f168. No se eliminó ningún archivo. Las diferencias posteriores se limitan a documentos y evidencias dentro de docs/.

### Procedencia del bloque 06

Sin incorporación de código externo nuevo al motor. Los ensayos se apoyan en las dependencias de VIMP, la biblioteca estándar, Chromium y Playwright. Los diagnósticos usan GCC y gcov del entorno de compilación. El [inventario de terceros](../THIRD_PARTY.md) incorpora los dos avisos OFL de la web ya existentes. La instalación conserva los textos y comprueba su contenido. [Once dependencias directas cotejadas](#s28-14), [prueba de instalación](#corrección-de-la-instalación-en-s29) y [suite local](validation/S30-suites.json).

### Sincronización del panel en el bloque 06

Al revisar el [trabajo de Windows de 8189dda](https://github.com/ROCLIC/VIMP/actions/runs/51882271075/job/160404163497) aparecieron dos fallos en 51 pruebas. El primero fue [la instalación](#corrección-de-la-instalación-en-s29). El segundo fue un EvalError de Chromium en la línea 247 de [panel_browser.py](../tests/panel_browser.py) durante la rotación de credenciales. El recorrido ya había pasado por Harbor y la comprobación de received hello. La traza muestra que el predicado de wait_for_function intentó evaluar una cadena y chocó con script-src 'self'. El plazo todavía no se había agotado.

La prueba marca el documento justo después de capturar la función que libera la respuesta del resumen. Playwright observa el atributo con el mismo límite de 4000 ms. Se sigue exigiendo la revisión 2 durante la baja y el estado final sin la entrada retirada. El bloque finally libera la promesa y limpia la señal. Se comprueba además la cabecera CSP del panel. Sin cambios en el controlador, en los permisos, en los tiempos ni en los casos registrados. Los resultados anteriores de [Linux](validation/S30-suites.json) corresponden a la revisión previa de la prueba y se conservan como referencia.

### Comprobaciones de la revisión 2588d26

[Resultados por caso](validation/S30-final.json). El cambio de prueba del panel pasó tres recorridos consecutivos en Windows con `ctest --preset windows-mingw --output-on-failure -R '^vimp-panel-browser$' --repeat until-fail:3` en 62,15, 55,00 y 59,52 s. Al compilar de nuevo con `cmake --build --preset windows-mingw --parallel 4` y ejecutar el preset completo con salida JUnit pasaron las 52 pruebas en 400,89 s, incluido el panel en 60,08 s. Los 11 casos de block_gate_test.py y la comprobación de 261 marcas pasaron.

[Linux GCC 14](https://github.com/ROCLIC/VIMP/actions/runs/51886288457/job/160417130440) pasó las 47 pruebas de Release, incluidas la de instalación y la del panel en 55,83 s. Se verificaron los XML de CTest y GoogleTest, la instalación desde una carpeta nueva y cuatro casos instrumentados en LastTest.log. El trabajo subió el paquete Linux x64 para comprobaciones de integración.

[Diagnósticos nativos](https://github.com/ROCLIC/VIMP/actions/runs/51886288467) del SHA completo 2588d26c72ff9d48531a5b60695a0f9686b28c85. El artefacto 17888390302 conservó 10000 casos con ASan y otros 10000 con UBSan, el banco de trabajadores con TSan y los dos hashes coincidentes de vimp-view-jobs. La cobertura coincide con [el archivo de S28](validation/S28-coverage.json). Tres [contratos de almacenamiento](https://github.com/ROCLIC/VIMP/actions/runs/51886288486) correctos. No se cambió la configuración de protección de los servicios.

La primera revisión independiente pidió separar la comparación entre revisiones de la comparación entre versiones. Se añadió [la prueba cruzada con 0.1.9](#s27-16). Se corrigieron también [la selección de recursos](RESOURCES.md#elegir-los-recursos-de-un-servidor), [el retardo adaptativo](ARCHITECTURE.md#adaptador-simulado) y [el significado de una vista vacía](PROTOCOL.md#snapshots-de-posiciones).

### Matriz final del bloque 06

Revisión funcional `2588d26c72ff9d48531a5b60695a0f9686b28c85`. [Resultados por prueba y artefactos](validation/S30-final.json). Las tres configuraciones x64 completaron compilación y pruebas con navegación habilitada. En GitHub, CMake 4.5.1 y Python 3.13 con el [flujo de compilación](../.github/workflows/build.yml). Se comprobó el SHA de cada trabajo y se compararon por nombre los casos de suite.xml. Los tiempos de CI son los segundos enteros registrados en JUnit.

| Plataforma | CTest Release | Duración | Panel | Inspector |
|---|---|---|---|---|
| [Windows Server 2022 MSVC](https://github.com/ROCLIC/VIMP/actions/runs/51886288457/job/160417130135) | 51/51 | 393 s | 56,19 s | 14,72 s |
| [Ubuntu 24.04 GCC 14](https://github.com/ROCLIC/VIMP/actions/runs/51886288457/job/160417130440) | 47/47 | 337 s | 55,83 s | 14,66 s |
| Windows 10 LLVM-MinGW | 52/52 | 400,89 s | 60,08 s | 14,68 s |

Los 47 casos de Linux están en ambas configuraciones de Windows. Windows suma cuatro del launcher. El entorno local tiene además instalado el compilador TypeScript para vimp-nui-types-smoke. Los tres XML nativos de cada entorno indican 322, 66 y 15 casos respectivamente, con solapamiento. Cero fallos, errores, omisiones y desactivaciones. Los casos de instalación, red, protocolo, recursos, flota, panel, SDK, persistencia y recuperación pasaron. [Resultados adicionales de la misma revisión](#comprobaciones-de-la-revisión-2588d26).

### Alcance de aceptación del bloque 06

- Integración y estabilidad. [Nueve cruces](validation/S30-movement.json), [aislamiento de Lua](#s27-05), [convergencia](#s27-07), [recuperación](#s27-13), [reversión](#s27-14) y las tres suites completas. El problema de instalación se cubre al verificar contenido y destino de las licencias. [El control de CSP](#sincronización-del-panel-en-el-bloque-06) pasó con el plazo original.
- Revisión defensiva. Límites de datos, origen y espera del [inspector](#s28-15), revisión de [permisos](SECURITY.md), [análisis](#s28-07), instrumentación, registros de error y pruebas negativas. Sin nuevas dependencias de ejecución. La cobertura y los sanitizadores tienen los límites indicados en [las comprobaciones](#comprobaciones-de-la-revisión-2588d26).
- Rendimiento. [Comparación original](#s26-17) y [24 recorridos ampliados](BENCHMARK_RESULTS.md#control-ampliado-en-ventanas-de-veinte-segundos). Se preservan las fluctuaciones y los límites del ensayo. No se ha establecido una regresión repetible de latencia atribuible al código. Queda registrada [su investigación entre máquinas](TECHNICAL_DEBT.md).
- Documentación y evidencias. Se contrastaron los [contratos](INTERFACES.md) con código y ejemplos. En la comparación con af0f168 se mantienen los mismos 104 enunciados en el mismo orden y se añadieron doce controles. Los apartados S26 a S30 de este informe tienen una sección individual por identificador. [Inventario de revisiones](validation/S30-inventory.json) y [ampliaciones de documentación](https://github.com/ROCLIC/VIMP/commit/10a1fffa775515ee39d058ea1f7f4c04cb54bb5d).

## Auditoría independiente del bloque 06

**Auditoría independiente bloque 06** `APPROVED` `5df27d290a0ddb82ad0093f4b754c04ad61318be`

El 26 de diciembre de 2026 la revisión independiente ratificó G11 tras separar el portal en `5df27d2`. Se conserva el dictamen anterior sobre `ae98e92c14eaaaae53a6bd109af7b9f739586019`. Se cotejaron las fuentes originales y la copia del flujo desactivado en el proyecto web independiente. La prueba de instalación comprobó los dos avisos históricos de tipografía en `licenses/fonts/` sin cambios de contenido. Se conservan los 104 criterios del motor, los controles y la lista del bloque 7 intacta.

El 26 de diciembre de 2026 se ratificó G11 en `ae98e92` tras la revisión independiente del cambio desde `5681f68`. Se mantiene la aprobación anterior del portal en `972ed25f7bb3dbd675c1a285b50307eaf90755c3`. El generador conserva la etiqueta anterior y añade la de la propiedad de Cloudflare exclusivamente en la portada de producción. La revisión local comprobó la presencia única de la nueva etiqueta, su ausencia en los otros 58 HTML, las 58 páginas del mapa y 8561 destinos internos. No hubo cambios en el motor ni en el bloque 7. El dictamen técnico es independiente del estado de indexación de Google.

El 25 de diciembre de 2026 se ratificó G11 para el [portal de VIMP](https://vimp-roclic.pages.dev/documentacion/portal/) en `972ed25`. La revisión independiente del cambio desde `91cbdf8` confirmó que los doce archivos modificados o añadidos se limitan al generador y las herramientas del portal, el enlace principal y la exclusión de la caché de publicación. Se mantienen el motor, las pruebas nativas, los originales de la web y la aprobación funcional de `2588d26c72ff9d48531a5b60695a0f9686b28c85`. La revisión local comprobó las marcas en 268 archivos, las huellas de los cuatro paquetes y la navegación en Chromium, incluidos buscador, copia, filtros, datos inválidos, imágenes y reproducción de la portada a 1440 y 390 píxeles. La guía de publicación se añadió después de esta revisión documental. El verificador necesita Playwright incluso para su modo local.

### Dictamen original del motor

La revisión independiente cotejó S26 a S30 con el código, los ensayos, los XML locales, los informes de GitHub y las revisiones de Git. Comprobó la conservación del texto y orden de los 104 requisitos, el inventario de 16 revisiones y 2008 referencias locales de 26 documentos en la pasada de auditoría. Confirmó las [correcciones de compatibilidad y documentación](#comprobaciones-de-la-revisión-2588d26) incorporadas en 10a1fff y la [matriz de las tres plataformas](#matriz-final-del-bloque-06). La revisión aprobó los 104 requisitos sin hallazgos pendientes. El alcance incluye el mundo simulado, el movimiento observado y la convergencia por separado, con la cobertura y los límites de medición declarados.

## Acta de cierre del bloque 06

25 de diciembre de 2026 · **BLOCK COMPLETED — 100% VERIFIED**

| Apartado | Originales | Verificados | Pendientes | Bloqueados |
|---|---:|---:|---:|---:|
| S26 · Optimización profesional | 18 | 18 | 0 | 0 |
| S27 · Herramientas de VIMP | 18 | 18 | 0 | 0 |
| S28 · Calidad del software | 20 | 20 | 0 | 0 |
| S29 · Documentación | 25 | 25 | 0 | 0 |
| S30 · Continuidad del desarrollo | 23 | 23 | 0 | 0 |
| **Total** | **104** | **104** | **0** | **0** |

[Lista de aceptación](BLOCK_06_CHECKLIST.md) con 12/12 controles. Se preservan los 104 criterios originales y los cinco cierres anteriores. El bloque 7 conserva su contenido y no se inicia.

**Alcance.** Se optimizó la selección de entidades y se incorporaron límites por recurso Lua, diagnóstico de réplicas, inspección gráfica de dos jugadores y tráfico, pruebas de compatibilidad, generación de estados y comparación de regresiones. Se verificaron las herramientas de migración, recuperación y actualización existentes. Los ensayos de trabajadores, asignadores y SIMD permanecen en el laboratorio. [Decisiones](ARCHITECTURE_DECISIONS.md) y [contratos](INTERFACES.md).

**Archivos y revisiones.** Desde af0f168 hay 40 archivos nuevos y 43 modificados, sin bajas. El [inventario de 16 revisiones](validation/S30-inventory.json) enumera los SHA y archivos por incremento hasta el código aprobado. [10a1fff](https://github.com/ROCLIC/VIMP/commit/10a1fffa775515ee39d058ea1f7f4c04cb54bb5d) agregó en docs/validation los archivos S30-compatibility-019.json, S30-movement.json, S30-inventory.json y S30-final.json y revisó también RESOURCES.md. Este cierre actualiza el estado, la lista, el progreso, la reanudación, el informe y la matriz final, todos dentro de docs. [Procedencia y licencias](#procedencia-del-bloque-06). Se conservaron las dependencias existentes y sus avisos. Sin código de terceros nuevo en el motor.

**Compilación y pruebas.** [Matriz de 2588d26](#matriz-final-del-bloque-06) con 52/52 en Windows LLVM-MinGW, 51/51 en MSVC y 47/47 en Linux GCC. Contratos SQL, panel, instalación, voz virtual, recursos, SDK, red y casos de regresión correctos. [Diagnósticos y alcance](#comprobaciones-de-la-revisión-2588d26). Se corrigieron [los enlaces de instalación](#corrección-de-la-instalación-en-s29), [la espera del panel](#sincronización-del-panel-en-el-bloque-06) y [la validación de entradas del laboratorio](#s28-15). Los fallos anteriores permanecen registrados.

**Rendimiento.** A 500 clientes, la mediana del p95 de tick pasó de 9,93 a 8,05 ms en la [serie de ocho segundos](#s26-17). A 1024, el [control aislado](BENCHMARK_RESULTS.md#control-ampliado-en-ventanas-de-veinte-segundos) pasó de 24,63 a 19,24 ms, con RTT de 72,82 a 74,00 ms. La variación de RTT cambió de signo entre parejas. El resultado de rendimiento se limita al tick local con clientes simulados. Los [límites documentados](TECHNICAL_DEBT.md) incluyen el entorno de red, la cobertura parcial y la integración futura con GTA VI.

**Cierre.** [Dictamen independiente](#auditoría-independiente-del-bloque-06), sin hallazgos de aceptación pendientes. Validar con `python scripts/check_blocks.py --close 6` desde la raíz del árbol con el historial completo. El [punto de reanudación](NEXT_ACTIONS.md) queda detenido en el bloque 6.

**Comprobación del acta.** El control --close 6 devolvió BLOCK COMPLETED — 100% VERIFIED. El control --close 7 rechazó el cierre porque el bloque activo sigue siendo el 6. Pasaron los once casos de la puerta, el control de marcas y git diff --check. Se cotejaron los 116 estados de la lista y las cifras de cada sección. La pasada previa a publicar verificó 2037 referencias locales de 26 documentos sin destinos ausentes.

## Revisión del panel en Windows

23 de diciembre de 2026. El [fallo de Windows MSVC](https://github.com/ROCLIC/VIMP/actions/runs/50987675384/job/158253430066) muestra tres arranques de Harbor y el acuse de reinicio número 5. Falta la entrada de publicación de la orden siguiente, anterior al envío a Lua. Otra ejecución falló al comprobar el rechazo de una orden. El registro histórico no conserva el estado HTTP de esas solicitudes.

En Windows se reprodujo un fallo de sustitución de request.json con un lector abierto. WinError 5 interrumpía la operación antes de publicar la secuencia y el servicio lo presentaba como HTTP 429. En un ensayo adicional de 45 ciclos de navegador se observó un reinicio con HTTP 429 y la secuencia 181 ausente entre las 180 y 182. La comprobación de «Activo» y «confirmada» podía aceptar el estado de la operación anterior antes de procesar el cierre del diálogo.

El lector libera el archivo antes de interpretar la petición. El supervisor vuelve a intentar únicamente la sustitución todavía no realizada en Windows dentro del presupuesto existente de tres segundos, con la misma secuencia y comprobando la generación. Los fallos de archivo se distinguen del límite de autenticación. La prueba exige el acuse HTTP de cada operación y conserva la comprobación del texto recibido a los cuatro segundos. Los mensajes Lua de nivel informativo ya se vacían al escribirlos. El supervisor lee la salida combinada por líneas en un hilo independiente.


### Regresión de la lista de servidores

En [Windows MSVC sobre 7e97995](https://github.com/ROCLIC/VIMP/actions/runs/51347729481/job/158635042726) pasó el recorrido de Harbor. La misma prueba falló después al retirar la entrada de demostración. La [suite de Linux](https://github.com/ROCLIC/VIMP/actions/runs/51347729481/job/158635042033) completó los 40 casos.

Para aislar el segundo fallo se retuvo la respuesta real del resumen tras renovar el token. El navegador envió la retirada con la revisión 1 después de que el servidor hubiera guardado la 2. Se reprodujo HTTP 409 localmente. El panel aplica la revisión confirmada en la renovación antes de mostrar el token. Tras una escritura solicita una lectura nueva y descarta respuestas anteriores. Se conserva la validación de revisión del servidor. La prueba exige que la retirada lleve la revisión 2 y responda HTTP 204 aun cuando la lectura anterior siga pendiente.


### Revalidación del panel

**23 de diciembre de 2026.** La [corrección de Harbor](https://github.com/ROCLIC/VIMP/commit/7e97995d86465691f8de5ba25da39eeffaea20fc) y la [corrección de la revisión de directorio](https://github.com/ROCLIC/VIMP/commit/d96370bfb00c78ba27c35cddd4a37a1a57cdad3e) se verificaron juntas. El código de cierre corresponde a `d96370b`. Las mediciones y los commits del 22 de diciembre se conservan como historial.

- **S21-03 y S21-04.** En una serie local de 45 ciclos antes del arreglo hubo una respuesta 429 entre 135 solicitudes de recursos. Al repetir el ensayo tras corregir la publicación se recibieron 135 de 135 respuestas 200 y 45 de 45 órdenes aceptadas con un eco distinto por ciclo. Cada reinicio y comando se cotejó por secuencia. La prueba habitual mantiene la comprobación de `received hello` en 4000 ms. La [guía de operación](PANEL.md#cómo-comprobar-una-orden-tras-reiniciar-un-recurso) distingue el acuse y la ejecución.
- **G04 a G06.** Con `cmake --build --preset windows-mingw --parallel 4` y `ctest --preset windows-mingw --output-on-failure` se completaron [45 de 45 pruebas locales](validation/panel-d96370b.json) en 378,36 s. La [matriz remota](https://github.com/ROCLIC/VIMP/actions/runs/51354557348) completó [44 de 44 en Windows MSVC](https://github.com/ROCLIC/VIMP/actions/runs/51354557348/job/158658585555) y [40 de 40 en Linux](https://github.com/ROCLIC/VIMP/actions/runs/51354557348/job/158690824898). El navegador tardó 51,67 s y 55,79 s respectivamente. El cotejo por nombre conserva los 40 casos originales de Windows y los 36 de Linux. Los cuatro nuevos comprueban ciclo de vida, archivo ocupado, concurrencia y rechazo. Las cuatro pruebas del launcher son exclusivas de Windows. El entorno local tiene además la comprobación opcional de tipos de la interfaz.
- **G07 a G10.** Las tres suites instrumentadas y los [contratos de almacenamiento](https://github.com/ROCLIC/VIMP/actions/runs/51354557434) pasaron. En el [primer intento de Linux](https://github.com/ROCLIC/VIMP/actions/runs/51354557348/job/158658586142) pasó el panel y se agotó el plazo del acuse de desconexión con pérdida de datagramas en vimp-transport-conditions. Se repitió esa prueba 14 veces en Windows local y la suite completa en Linux sobre el mismo código. Todas las repeticiones pasaron. Se conserva la incidencia intermitente sin atribuir una causa ni modificar el transporte, sus plazos o las condiciones de pérdida.
- **G11 y G12.** [Dictamen actualizado](#auditoría-independiente-del-bloque-05). Frente al acta original se añadió tests/panel_commands.py y el informe local panel-d96370b.json. La comparación de código abarca CMakeLists.txt, server/panel_bridge.hpp, services/directory_server.py, managed_server.py, panel_api.py, panel/app.js y las pruebas managed_smoke.py, panel_browser.py, panel_commands.py y panel_smoke.py. No se eliminaron archivos ni se introdujeron dependencias nuevas. Se mantienen 105 de 105 requisitos y 12 de 12 controles.


## Entrada del bloque 05

21 de diciembre de 2026. Base publicada [c680415](https://github.com/ROCLIC/VIMP/commit/c6804153b53a210765740f85b648de6a46766eae). Se confirmó la coincidencia de main con GitHub y el cierre del bloque 4 con `python scripts/check_blocks.py --close 4`. La compilación Windows MinGW estaba actualizada. Pasaron las cinco pruebas de referencia de SDK, bots, tick completo, panel y servidor gestionado en 24,42 s.

Se cotejó el texto original de los apartados 21 a 25 con los 105 criterios del [inventario versionado](BLOCK_05_CHECKLIST.md). Las prestaciones heredadas requieren comprobación en sus recorridos antes de acreditarse.

| Sección | Cantidad | Base y dependencias |
|---|---:|---|
| S21 · Administración | 21 | Panel web, autenticación, presencia, supervisor y baneos. Ampliar la vista operativa, el control del proceso en vivo, los permisos, el historial y la gestión de varias instancias con pruebas de interfaz. |
| S22 · SDK | 19 | CLI de recursos, análisis Lua, esquema, firmas, migración y perfilado. Comprobar la instalación, añadir depuración, ejemplos, tipos y generación verificable de documentación. |
| S23 · Distribución | 14 | Firma y lectura de paquetes existentes. Resolver versiones y dependencias, comprobar instalaciones bloqueadas, caché y reversión con un repositorio propio. |
| S24 · Pruebas | 22 | Clientes sin interfaz, escenarios nativos, bots, pruebas de integración y CI. Instrumentar actividad, grabación, reproducción y diferencias. Documentar alcance y comparaciones equivalentes. |
| S25 · Escalabilidad | 29 | El dedicado admite inicialmente 1.024 sesiones y el banco de bots 1.000. Revisar límites con evidencia, progresar desde 16 y separar sesiones, actividad y resultados experimentales de hasta 5.000 clientes. |

El orden de ejecución comienza por S21-01. Los casos de integración utilizan el adaptador simulado de VIMP y servicios propios aislados.

### S21-01

**Resumen operativo en navegador**

[Panel comprobado](validation/panel-S21-01.png) y [recorrido automatizado](../tests/panel_browser.py) con Chromium en Windows. Al iniciar desde detenido, el servidor anunció 0/32 plazas en el directorio, con muestra, tiempo activo y disponibilidad de la base de datos. Al detenerlo, el listado volvió a cero en línea y el panel dejó de presentar ocupación. Se comprobó el ancho de 390 píxeles, cierre de sesión y ausencia de errores JavaScript. [Reproducción](PANEL.md#resumen-operativo).

### S21-02

**Jugadores y expulsión por sesión**

`tests/panel_browser.py` conectó un cliente al dedicado, mostró su sesión, permitió lectura a un segundo operador y rechazó su expulsión con 403. Se rechazó la generación obsoleta con 409. El operador autorizado expulsó desde la interfaz, el cliente recibió el motivo y un segundo intento devolvió 409. `vimp-panel-smoke` y `vimp-managed-smoke` pasaron en 13,34 s.

### S21-03

**Control de recursos Lua**

En Windows `tests/panel_browser.py` cargó un recurso funcional, consultó el estado activo, detuvo el módulo y comprobó el estado detenido. El operador lo inició y reinició desde el panel con confirmación del motor y el mismo PID del dedicado.

### S21-04

**Consola operativa del dedicado**

El navegador envió `harbor:echo` con argumento `hello` y verificó `received hello` en la salida del proceso en menos de cuatro segundos. Una orden no registrada devolvió 409 y una mal formada 400. Se confirmó la entrega a la cola, con resultado de ejecución visible por separado.

### S21-05

**Programación de reinicios**

La prueba en navegador programó, modificó y canceló un reinicio. Con reloj monotónico controlado `vimp-managed-smoke` comprobó que los plazos reemplazado y cancelado no afectaron al proceso. Al cumplirse el nuevo plazo se ejecutó un solo reinicio auditado, cambió el PID y se invalidó la invitación anterior. Pasó en 11,10 s.

### S21-06

**Edición validada por el dedicado**

La prueba de navegador leyó los valores, rechazó 20 instantáneas por segundo con 10 Hz de simulación, comprobó que se conservó la revisión, guardó 24 plazas, obtuvo 409 al intentar sobrescribir con la revisión anterior y confirmó 0/24 tras arrancar. El formulario se bloqueó durante la ejecución.

### S21-07

**Permisos individuales efectivos**

El operador concedió y retiró la facultad de expulsar en la interfaz. Con la misma sesión de consulta la orden de generación anterior pasó de 403 a la verificación de generación (409) y de nuevo a 403. El dedicado siguió conectado durante la prueba y la expulsión autorizada se comprobó por separado.

### S21-08

**Roles administrativos diferenciados**

`tests/panel_browser.py` alternó moderación, operación y consulta. Se cotejaron autorización de expulsión, control de proceso y rechazo de autoasignación de administrador y de consulta de permisos sin autorización. Las dos pruebas CTest de panel y supervisor pasaron en 14,12 s.

### S21-09

**Suspensión y readmisión**

`tests/panel_browser.py` comprobó la lista privada, la fecha, el levantamiento y una invitación desde el panel. Consulta sin acceso a baneos. `vimp-managed-smoke` verificó rechazo al entrar, expulsión en vivo, vencimiento, aislamiento y persistencia entre procesos. Tras restituir a Visitor, el cliente con movimiento este entró y recibió una entidad. La primera comprobación sin movimiento recibió un mundo vacío válido. Repetición corregida en Windows en 13,10 s.

### S21-10

**Secuencia persistente**

El navegador presentó primero la restitución y después la suspensión. El perfil de consulta recibió una lista vacía. `vimp-managed-smoke` reabrió la base y comparó íntegra la actividad comprobando orden, operador y hora. El directorio conserva las últimas 1000 operaciones y muestra las 40 recientes.

### S21-11

**Registro por operación**

`tests/panel_browser.py` localizó por número la aceptación de harbor:echo en el búfer de 120 líneas. El filtro aisló la acción de la salida Lua y al limpiarlo se vio de nuevo el resultado. El supervisor registra ejecución, número, destino y acuse sin copiar argumentos.

### S21-12

**Muestras del proceso**

La compilación Windows y la prueba web verificaron un intervalo monotónico positivo, bytes de fragmentos de mundo y heap Lua con cliente conectado. El panel divide deltas de entrada y mundo por los segundos entre dos capturas, muestra mensajes/s, B/s y KiB de Lua. El contador de mundo mide encolado de VIMP, excluye cabeceras del transporte.

### S21-13

**Pérdida y recuperación**

El navegador interrumpió la consulta de resumen, observó el aviso y la retirada de métricas, restituyó la conexión y verificó el proceso en marcha. `vimp-managed-smoke` provocó una salida fatal por puerto inválido y verificó recuperación, parada y baja del directorio. Las dos pruebas CTest pasaron en 16,25 s.

### S21-14

**Respaldo verificado de configuración**

`tests/panel_browser.py` creó una copia, guardó 24 plazas, inició y detuvo el proceso, alteró la copia en el entorno temporal y constató el rechazo sin cambiar el archivo activo. Restauró los bytes originales y las 32 plazas desde el panel. Se valida la huella SHA-256, la revisión activa y el resultado del validador nativo antes del reemplazo. El respaldo incluye únicamente el JSON de la instancia.

### S21-15

**Umbral de ocupación**

Un cliente en 32 plazas activó el umbral del 3 % establecido desde la interfaz. Al expulsarlo se retiró la alerta. El servidor rechazó 101 con HTTP 400. SQLite conserva el porcentaje por instancia y el valor inicial es 90.

### S21-16

**Diagnóstico comprobable**

El navegador envió un comando desconocido y observó el rechazo en el aviso y en la línea de registro con número de operación. También distinguió la copia dañada, el error de validación de configuración y la falta de conexión. El acuse de consola solo confirma encolado. Recorrido completo y ambas pruebas CTest de panel y supervisor correctos en Windows.

### S21-17

**Instancias independientes**

`vimp-panel-browser` cargó el inventario con dos configuraciones relativas, inició Puerto y Sierra a la vez, confirmó PID distintos, detuvo Puerto y comprobó la continuidad de Sierra antes de detenerla. En modo múltiple se rechazó el arranque sin selección y con destino inexistente. El directorio reserva los anuncios de todas las instancias supervisadas.

### S21-18

**Aislamiento de sesiones**

`vimp-panel-smoke` verificó fallo de credenciales, rotación de cookie y CSRF, expiración, cierre y revocación por contraseña. El navegador cerró sesión y verificó HTTP 401, historial vacío y consola limpia en la página recargada.

### S21-19

**Auditoría de resultados**

`vimp-panel-smoke` comparó orden, hora, cuenta, acción y códigos 201, 204, 400, 403 y 409 sobre SQLite. Se comprobó la ausencia de los secretos de la prueba. El navegador localizó la denegación de expulsión de la cuenta reader con destino puerto. La auditoría diferencia aceptación, respuesta completada y petición sin resultado.

### S21-20

**Recorrido operativo por interfaz**

Windows MinGW ejecutó `vimp-directory-smoke`, `vimp-panel-browser`, `vimp-panel-smoke` y `vimp-managed-smoke` en 78,25 s, todos correctos. En 57,50 s el navegador recorrió alta, edición, rotación, retirada, arranque, invitación, moderación, expulsión, permisos, recursos, consola, alertas, configuración, copias, reinicios programados y parada sobre instancias temporales. La corrupción de la copia y los fallos de transporte se inyectan solo desde el laboratorio. CTest incorpora este recorrido en los dos trabajos de integración.

### S21-21

**Matriz de permisos y revalidación**

`vimp-managed-smoke` pasó en 13,45 s tras recorrer todas las rutas de escritura de WRITES y las tres lecturas restringidas. Cada denegación del perfil de consulta devolvió 403 y se cotejó con la auditoría. Registros y suspensiones se ocultaron. El supervisor volvió a consultar los permisos antes del reinicio programado. Con revocación conservó el PID y registró 403, con autorización cambió el PID y registró 202.

### S22-01

**Instalación limpia del SDK**

Se instaló con `cmake --install build/windows-mingw --prefix <directorio nuevo>` en Windows y se ejecutó `tests/sdk_smoke.py` contra el ejecutable y el esquema instalados en dos destinos independientes. Incluye las guías de SDK y recursos junto a ejemplos y herramientas. Ambas ejecuciones pasaron.

### S22-02

**Contrato de la CLI**

La prueba del SDK coteja versión, ayuda y operaciones, valida el retorno 0 y el fallo 1 por operación desconocida. Los casos de auditoría y migración con intervención manual comprueban el código 2.

### S22-03

**Generación y carga**

El SDK instalado creó orbit, ejecutó diez ticks, rechazó el segundo intento de creación y conservó el código Lua original. Se comprobaron manifiesto, esquema y tres marcas de autor en el código generado.

### S22-04

**Plantillas de servidor, cliente y ambas partes**

Las pruebas ejecutaron las entradas de world, client y paired en sus lados correspondientes. El generador rechazó una variante desconocida sin crear carpeta. Véase `docs/SDK.md`.

### S22-05

**Errores localizados**

Se introdujo un error de sintaxis en línea 2 de cada entrada de las tres plantillas y un manifiesto sin entrada. La prueba exige causa y referencia al recurso, lado y línea o ruta resource.json. Tras recompilar, `vimp-tests` y `vimp-sdk-smoke` pasaron en 68,43 s.

### S22-06

**Pausa e inspección Lua**

`vimp-sdk-smoke` ejecutó debug y debug-client sobre un recurso generado, detuvo la línea 3 con n igual a 41 y avanzó a la línea 4 con n igual a 42. Tras continue comprobó la finalización. Los casos de línea inalcanzable y bucle infinito fallaron de forma controlada. La suite del SDK pasó en 2,93 s.

### S22-07

**Autocompletado contextual**

`vimp-sdk-editor` abrió el archivo de un recurso paired en Chromium, insertó world.spawn_vehicle, ocultó world en cliente y completó console.info. Descargó una copia y el cliente del SDK ejecutó el resultado.

### S22-08

**Tipos de la versión instalada**

`vimp-sdk-reference` cotejó 60 declaraciones con las tablas y eventos de C++, la versión de la CLI y el catálogo del editor. Se comprobó la sintaxis de las definiciones en Lua. Las anotaciones de parámetros y retornos proceden de la especificación revisada en scripts/lua_reference.py.

### S22-09

**Referencia pública de Lua**

[Referencia de Lua](LUA_API.md) generada para los 60 símbolos con contextos, parámetros, retornos y ejemplos. Se comprobó su cobertura y sintaxis. Los fragmentos de uso dependientes del anfitrión requieren el contexto indicado.

### S22-10

**Catálogo de funciones nativas**

Se generaron las tres firmas desde `natives`. La prueba ejecutó ejemplos para nombre del motor, distancia de 3 y 4 con resultado 5, y existencia de un objeto propio. Se validó el rechazo de esta última operación en cliente.

### S22-11

**Generación y detección de cambios**

La prueba regeneró los tres artefactos en una carpeta temporal y verificó la copia versionada. Modificó el nombre de una función en la referencia de prueba y confirmó el fallo de --check con la ruta afectada.

### S22-12

**Ejemplos ejecutables**

Se ejecutaron orbit, los 18 módulos de rol seleccionados desde rp, el escenario de puerto en los dos lados y la terminal de interfaz. La carga automática inicial del rol superaba ocho raíces. El nuevo selector --entry resuelve su grafo sin cambiar el límite del motor. Los cuatro CTest de SDK y demostración web pasaron en 5,51 s y en una repetición de 6,70 s.

### S22-13

**CPU y memoria por recurso**

En Windows se midieron 180 ticks por recurso con QueryThreadCycleTime. El control vacío registró 541727 ciclos y 30933 bytes de heap Lua frente a 13764347 ciclos y 40619 bytes con una tabla y 1000 actualizaciones por tick. `verify_cpu` exige muestras completas y mayor coste en la carga conocida. El contador Linux usa nanosegundos de hilo.

### S22-14

**Diagnóstico reproducible**

`vimp-resource-lab` produjo informes para un recurso sano, un bucle que agotó el presupuesto y sintaxis inválida. Verificó SHA-256, versión, lado y argumentos y repitió los tres casos cotejando sus resultados. Pruebas de SDK y laboratorio correctas en 4,04 s.

### S22-15

**Migración comprobada**

El corpus de `tests/sdk_smoke.py` y `tests/migration_cases.py` pasó con la CLI recompilada. Incluye scripts cliente, servidor y compartidos, orden de dependencias, exports, callbacks, archivos, ajustes, interfaz y rechazos sin sobrescribir el destino.

### S22-16

**Análisis de compatibilidad**

`verify_analysis` verificó ubicaciones y motivos para operaciones soportadas, parciales, específicas del adaptador, dependencias ausentes y riesgos de archivos y permisos. El corpus comprobó que el analizador excluye comentarios y que se rechaza la conversión insegura.

### Regresión de permisos de S21-20

La ejecución Windows 50918845239 detectó un cambio de rol perdido durante la actualización de los campos. Los selectores y controles quedan bloqueados hasta volver a cargar la cuenta. La prueba coteja el valor aplicado tanto en HTTP como en la selección visible. Dos recorridos completos de navegador consecutivos en MinGW pasaron en 60,35 y 61,33 s.

### S22-17

**Paquete portable firmado**

La CLI produjo un archivo .vimp a partir de un recurso firmado. `tests/package_cases.py` verificó que excluye un archivo privado y que la instalación ejecuta las entradas de servidor y cliente. Una firma nula, ruta de escape, carga alterada y truncamiento se rechazaron antes de publicar el destino.

### S22-18

**Ejecución de suites Lua**

El laboratorio comprobó una suite válida y otra con tres estados distintos. El informe separó passed, failed por watchdog y load_error por sintaxis. Se verificaron códigos y resultados individuales.

### S22-19

**Menos pasos de creación**

`tests/sdk_quickstart.py` alternó nueve parejas en Windows MinGW. La mediana del itinerario paired, de creación a ejecución de diez ticks por lado, pasó de 41,758 ms con tres procesos a 16,273 ms con quickstart. Archivos idénticos y ambos lados aprobados en los dos recorridos. Es una medición local, incluye arranque de los procesos y excluye compilación. Cinco pruebas CTest del SDK correctas en 7,38 s.

### S23-01

**Publicación desde un repositorio propio**

`vimp-repository-smoke` publicó un archivo firmado, rechazó una versión duplicada, consultó el índice local mediante HTTP y comparó los bytes descargados con el original. El servidor de prueba rechazó rutas ajenas al catálogo.

### S23-02

**Versiones estables y rangos**

Se verificó la precedencia numérica de 1.9.0, 1.10.0, 1.10.1 y 2.0.0, versiones exactas, mínimos y compatibilidad para 1.x, 0.x y 0.0.x. El contrato estable del motor rechaza ceros iniciales, versiones incompletas y sufijos preliminares.

### S23-03

**Resolución con retroceso**

El grafo port → lib y bridge descartó lib 1.10.0 y eligió 1.9.0 por restricción transitiva. El caso incompatible identificó el conflicto con 2.0.0. Se verificaron ciclo y ausencia de una dependencia.

### S23-04

**Instalación en destino limpio**

El instalador obtuvo tres paquetes desde la instancia HTTP temporal. Comprobó la clave, el manifiesto, los contenidos y ambos lados del grafo antes de publicar su ruta activa.

### S23-05

**Políticas de actualización**

Desde port 1.0.0, patch seleccionó 1.0.1, compatible activó 1.1.0 con lib 1.10.0 y major permitió 2.0.0 con lib 2.0.0.

### S23-06

**Reconstrucción con bloqueo**

Con el catálogo ya cambiado, una raíz nueva recuperó el grafo inicial en modo offline sin descargas. El bloqueo y el inventario completo de bytes coincidieron con la primera instalación.

### S23-07

**Integridad de contenidos**

Una alteración de un byte en el archivo del repositorio falló por SHA-256 antes de la instalación. Modificar las restricciones del bloqueo sin modificar el paquete firmado produjo rechazo de metadatos.

### S23-08

**Clave de confianza**

Se instalaron paquetes con la clave pública correcta y se rechazó otra clave de 32 bytes sin crear la referencia activa. El SDK también comprobó una firma alterada.

### S23-09

**Caché revalidada**

La prueba mantuvo tres versiones de lib diferenciadas por versión y huella. Al dañar la entrada 1.9.0 repuso únicamente ese archivo y lo cotejó byte a byte.

### S23-10

**Reversión del grafo**

La versión 2.0.1 con bucle Lua fue detenida en la validación previa sin cambiar la versión activa. A continuación se recuperó el conjunto anterior 1.1.0 con su dependencia 1.10.0 y se compararon todos sus archivos.

### S23-11

**Compatibilidad de destino**

El manifiesto firmado admite requiresVimp. Se probó la versión instalada y el rechazo de una versión futura requerida tanto directamente como por una dependencia. El cargador nativo comprueba el destino al abrir recursos.

### S23-12

**Índice versionado**

El catálogo vimp-index-1 incluye esquema distribuido en sdk/index.schema.json. Se cotejaron las propiedades requeridas, la búsqueda y el rechazo de claves desconocidas, digest, tamaño, dependencia y rango inválidos.

### S23-13

**Avisos antes de activar**

El paquete review produjo avisos al publicar y antes de activar por dependencia abierta y combinación de red y almacenamiento. El análisis cubre también dependencias ausentes, permisos por defecto e interfaz.

### S23-14

**Distribución sin servicio central**

El recorrido utilizó únicamente el repositorio local de prueba, la clave pública y la CLI instalada en el árbol de trabajo. La instalación por carpeta y por HTTP produjo el mismo grafo para port 1.1.0. La CLI devolvió su ruta activa. Tras corregir el paso de argumentos en la prueba de reversión, el recorrido completo pasó en 31,29 s y de nuevo, ampliado, en 32,71 s. Seis CTest de SDK y distribución correctos en 40,03 s.

### S24-01

**Clientes sin interfaz**

`vimp-load-smoke` conectó 16 procesos de línea de comandos, ocho con movimiento. El caso pasó en Windows MinGW en 6,63 s y forma parte de la [ejecución CI Linux](https://github.com/ROCLIC/VIMP/actions/runs/50975050338) completada sin sesión gráfica.

### S24-02

**Resultados por bot**

El escenario programable registró por actor asiento, entradas, pings y movimiento confirmado. El perfil de ráfagas con semilla 42 produjo 6, 6 y 7 acciones para conductor, pasajero y peatón, respectivamente.

### S24-03

**Ritmos de los jugadores**

En el modo de paseo se probaron tres cadencias distintas. Las ocho etapas produjeron 4, 2 y 3 acciones. La prueba coteja cada contador con el registro de entradas.

### S24-04

**Tráfico observado**

Ráfagas y paseo alternan esperas mínimas de 120 y 210 ms según el perfil. Se observaron respectivamente 29 y 21 mensajes entrantes, incluidos mensajes de sesión. El último paso comenzó a 1337 y 1933 ms. Los contadores de transporte y tiempos reales se guardan fuera del estado determinista.

### S24-05

**Trayectoria del vehículo**

El cliente conductor solicitó plaza y ejecutó los movimientos por red. El ensayo comparó la posición de cada etapa con la integración esperada de 500 mm por orden, y exigió que el pasajero mantuviese su plaza y posición. Se corrigió la espera de acuses de movimiento para el pasajero, que carece de control del vehículo.

### S24-06

**Ciclo de entidad**

Se creó un marcador, se comprobó su posición en milímetros durante siete movimientos y se retiró en el último paso. Los tres clientes tuvieron que converger al conjunto completo de posiciones autoritativas en cada etapa.

### S24-07

**Aislamiento de scripts en el escenario**

La ejecución combinó el recurso de órbita con un bucle controlado. El watchdog retiró solo el recurso defectuoso. Su causa y paso quedaron registrados y orbit siguió activo en todas las capturas.

### S24-08

**Grabación inspeccionable**

El comando record de tests/scenario.py guarda semilla, acciones e intervalos, huella del script de órbita, tiempos observados, avisos de Lua y posiciones y actores de cada etapa. CTest conserva el archivo scenario.json en el directorio de compilación.

### S24-09

**Reproducción del recorrido**

El comando replay abrió la grabación, inició nuevas sesiones y comparó los ocho estados y el fallo Lua con la referencia original. La CLI informó coincidencia.

### S24-10

**Capturas completas de posición**

Cada captura contiene el conjunto de identificadores y sus tres coordenadas, los actores y los recursos activos. Se exige igualdad de las tres réplicas con el servidor. El alcance es el estado de posición y control seleccionado, excluye el estado interno de la máquina Lua.

### S24-11

**Localización de diferencias**

Se alteró en un milímetro la segunda coordenada de la primera entidad en el cuarto paso. La orden diff terminó con código 1 e identificó `frames[3].positions[0].mm[1]`.

### S24-12

**Retardo medido**

En loopback el control sin retardo presentó mediana de cola 0,037 ms y RTT 26,985 ms. Con 35 ms configurados en ambos sentidos las medianas fueron 43,033 ms y 104,59 ms. Se mide el paso por una cola local y el RTT de aplicación por separado.

### S24-13

**Pérdidas medidas**

El perfil de 5 % de tests/transport_conditions.py descartó 10 de 218 datagramas con acumulador entero, 4,587 %. Dos pendientes al salir se contaron aparte. Sin pérdidas configuradas se descartaron cero de 226 y ambos procesos terminaron su sesión.

### S24-14

**Salida y recuperación**

En cada recorrido el peatón salió, el servidor volvió a dos sesiones y un nuevo cliente con el mismo nombre recibió otra sesión. Se exigió la recuperación de tres sesiones y el retorno final a cero.

### S24-15

**Regresiones de red**

`vimp-tests` ejecutó los casos de reconexión con métricas nuevas, recuperación de vistas tras pérdida y conservación del orden de eventos fiables. En conjunto con protocolo, almacenamiento e integración pasaron 11 pruebas CTest en 102,58 s.

### S24-16

**Acciones simultáneas**

La suite nativa comprobó reclamaciones de asiento concurrentes y desconexión de ocupantes, además de cambios de clima y convergencia de observadores. Pasaron también `vimp-vehicle-seating-smoke` y la reconexión del escenario.

### S24-17

**Controles de acceso y entrada**

Pasaron las pruebas de protocolo, límites de directorio y sesiones del panel. En el bloque también se ejercitaron las rutas restringidas sin permiso y el rechazo de paquetes dañados y firmas no confiables.

### S24-18

**Perfiles de carga**

En Windows `vimp-load-bots` pasó con 500 sesiones, `vimp-load-zones` con 16 bots en cuatro zonas y `vimp-load-dedicated` con un proceso de servidor separado. Duraciones CTest de 5,76 s, 4,87 s y 3,32 s, respectivamente.

### S24-19

**Serie de tres minutos**

La [serie Windows](validation/S24-19-soak.json) cubre 180004,604 ms con 16 actores en movimiento, 180 muestras, 2880 respuestas y 16 cierres limpios. Memoria máxima 12267520 bytes. El perfil de cuatro zonas confirmó como mínimo 1790 entradas por bot incluida la formación.

### S24-20

**Repetición determinista**

`vimp-scenario-smoke` repitió dos veces el recorrido completo, cada vez con una grabación y una reproducción. El plan de semilla 42 y las posiciones y fallos lógicos coincidieron. `vimp-transport-conditions` también pasó dos veces. Tiempo CTest conjunto 20,07 s. Los tiempos físicos y el tráfico variable se analizan por separado.

### S24-21

**Resultados automáticos de CI**

El flujo build-and-test se ejecuta con cada envío y publica los resultados incluso si alguna prueba falla. Se verificó en la [ejecución 50975050338](https://github.com/ROCLIC/VIMP/actions/runs/50975050338) el trabajo Linux aprobado y los artefactos test-reports-linux y test-reports-linux-sanitizers. El commit d1be0c1 añadió la suite JUnit y la grabación al informe.

### S24-22

**Evaluación por cuatro dimensiones**

[Metodología del laboratorio](SCENARIOS.md#evaluación-de-las-herramientas). Dos perfiles por sistema, cuatro clientes y ventanas de cuatro segundos. Se completaron seis corridas de protocolo local y se revisaron las herramientas entregadas en cada versión. VIMP obtuvo 12 de 12 frente a 9 y 10 en la rúbrica de capacidades acreditadas. Evidencia externa privada S24-22, huella del archivo de mediciones 3d7f8b0b56b4048197ca232af1d4c56b87ed935a65a30c75168cc78dd1ea963a.

### S25-01

**16 clientes en una instancia**

[Perfil de movimiento](SCALABILITY.md) y [serie activa](validation/S25-active.json). En 16 sesiones se emitieron 420 movimientos, al menos 26 por bot. Se solaparon 8002.1 ms, con 29.99 Hz y RTT p95 de 25.09 ms. Cierres confirmados 16/16.

### S25-02

**32 clientes en una instancia**

[Perfil de movimiento](SCALABILITY.md) y [serie activa](validation/S25-active.json). En 32 sesiones se emitieron 840 movimientos, al menos 26 por bot. Se solaparon 8002.2 ms, con 29.99 Hz y RTT p95 de 32.97 ms. Cierres confirmados 32/32.

### S25-03

**64 clientes en una instancia**

[Perfil de movimiento](SCALABILITY.md) y [serie activa](validation/S25-active.json). En 64 sesiones se emitieron 1696 movimientos, al menos 26 por bot. Se solaparon 8000.2 ms, con 30.00 Hz y RTT p95 de 32.99 ms. Cierres confirmados 64/64.

### S25-04

**100 clientes en una instancia**

[Perfil de movimiento](SCALABILITY.md) y [serie activa](validation/S25-active.json). En 100 sesiones se emitieron 2625 movimientos, al menos 26 por bot. Se solaparon 8000.8 ms, con 30.00 Hz y RTT p95 de 32.95 ms. Cierres confirmados 100/100.

### S25-05

**250 clientes en una instancia**

[Perfil de movimiento](SCALABILITY.md) y [serie activa](validation/S25-active.json). En 250 sesiones se emitieron 6563 movimientos, al menos 26 por bot. Se solaparon 8001.2 ms, con 30.00 Hz y RTT p95 de 33.19 ms. Cierres confirmados 250/250.

### S25-06

**500 clientes en una instancia**

[Perfil de movimiento](SCALABILITY.md) y [serie activa](validation/S25-active.json). En 500 sesiones se emitieron 13000 movimientos, al menos 26 por bot. Se solaparon 8004.2 ms, con 29.98 Hz y RTT p95 de 36.02 ms. Cierres confirmados 500/500.

### S25-07

**1000 clientes en una instancia**

[Perfil de movimiento](SCALABILITY.md) y [serie activa](validation/S25-active.json). En 1000 sesiones se emitieron 25750 movimientos, al menos 25 por bot. Se solaparon 8007.6 ms, con 29.97 Hz y RTT p95 de 73.49 ms. Cierres confirmados 1000/1000.

### S25-08

**2000 clientes en 2 instancias**

[Perfil de movimiento](SCALABILITY.md) y [serie activa](validation/S25-active.json). En 1000 + 1000 sesiones se emitieron 51250 movimientos, al menos 25 por bot. Se solaparon 8004.1 ms, con 29.98 Hz y RTT p95 de 76.72 ms. Cierres confirmados 2000/2000.

### S25-09

**5000 clientes en 5 instancias**

[Perfil de movimiento](SCALABILITY.md) y [serie activa](validation/S25-active.json). En 1000 + 1000 + 1000 + 1000 + 1000 sesiones se emitieron 125250 movimientos, al menos 24 por bot. Se solaparon 7985.3 ms, con 29.95 Hz y RTT p95 de 92.44 ms. Cierres confirmados 5000/5000.

### S25-10

**Límites de sesión y replicación**

El [inventario](SCALABILITY.md#límites-revisados) relaciona el formato de red con las capacidades de mundo y vista. Se retiró el límite redundante de 1000 de tests/load_bots.cpp y tests/load_dedicated.py. Verificado un proceso con 1024 entidades, 1024 sesiones y cierre completo.

### S25-11

**Progresión controlada**

La [serie inicial](validation/S25-stages.json) completó los nueve escalones. La repetición añadió 1024. tests/scale.py comprueba orden, espera la barrera y valida solapamiento. CTest vimp-scale-smoke pasó dos veces en 11,37 s, incluidas entradas fuera de rango y ventanas incompatibles.

### S25-12

**CPU durante la carga**

ProcessUsage registra serie por proceso. Con 5000 bots se observaron 43 343,75 ms de CPU acumulados entre cinco procesos y 197 169 933 456 ciclos. La serie inicial de 32 bots registró 0 ms y ciclos positivos. [Método y equipo](SCALABILITY.md).

### S25-13

**Memoria residente**

[Serie activa](validation/S25-active.json), campos rss y peak_rss. Cinco máximos de proceso sumaron 592 076 800 bytes, incluidos servidor, clientes y arranque.

### S25-14

**Distribución de latencia**

tests/scale.py agrupa los tiempos de PONG sin promediar percentiles. En el último escalón de ocho segundos hubo 39 616 observaciones. Media 46,10 ms, p95 92,44 ms y p99 113,65 ms.

### S25-15

**Variación entre respuestas**

tests/load_bots.cpp mantiene el último RTT por cliente y agrega diferencias absolutas y número de pares. La serie de cinco instancias dio 27,79 ms por par.

### S25-16

**Entrega de fragmentos**

Los contadores de servidor y cliente dieron 1 163 438 enviados y recibidos en la última corrida, 0 % de pérdida observada de fragmentos de aplicación en loopback. [Ventana y exclusiones](SCALABILITY.md#lectura-de-los-datos). La prueba de descarte de datagramas se registra en [S24-13](#s24-13).

### S25-17

**Ancho de banda**

Client::network_statistics proporciona tasas por sesión. En la ventana experimental se observaron 1 487 905 B/s de subida y 19 327 474 B/s de bajada agregados desde los clientes.

### S25-18

**Paquetes por segundo**

Se muestrearon tasas del transporte cada segundo durante ocho segundos. El máximo escalón dio 17 092 paquetes/s de salida y 46 664 paquetes/s de entrada, medias agregadas.

### S25-19

**Cadencia del servidor**

[Tabla por escalón](SCALABILITY.md#resultados-con-movimiento). Se dividieron los ticks de cada proceso por su ventana efectiva y se promediaron las frecuencias. Se midieron 29,95 Hz para cinco instancias.

### S25-20

**Variación de trabajo por tick**

De 1199 ticks, 148 vencieron el plazo, con 5,77 ms de trabajo medio, desviación de 12,81 ms y p99 de 43,82 ms. El resultado identifica sobrecarga intermitente a pesar de la frecuencia media.

### S25-21

**Serialización de vistas**

ServerStats::serializationNs mide las dos rutas de prepare_fragments con reloj monotónico. En el último escalón se acumularon 1226,30 ms preparando fragmentos de mundo.

### S25-22

**Procesamiento de servidor**

La suma de tiempos de Server::poll fue de 6903,57 ms entre cinco procesos. El tiempo de serialización está incluido. Las duraciones de tick incluyen además lista de jugadores y callback Lua.

### S25-23

**Entidades y vistas**

Se contaron 5000 entidades en los cinco adaptadores y 320 000 apariciones en vistas estabilizadas. Cada cliente confirmó su propia entidad. La serie temporal conserva el recuento de apariciones por proceso.

### S25-24

**Carga Lua activa**

El escenario inicia un ScriptRuntime por servidor, con un reloj acumulador en on_tick. Se comprobó su actividad al cierre. Hubo cinco scripts activos en la prueba de 5000. El [escenario funcional](SCENARIOS.md) cubre por separado recursos más complejos.

### S25-25

**Coste por bot**

Al dividir los agregados de los cinco procesos por 5000 clientes activos se obtuvieron 118 415,36 bytes de pico y 39 433 987 ciclos por bot durante la ventana. El coste incluye los dos extremos de la red.

### S25-26

**Precisión en movimiento y en reposo**

[Serie con movimiento](validation/S25-active.json). Distancia media 91,19 mm y máxima 250 mm en 2 560 000 observaciones. Las 320 000 posiciones visibles al final coincidieron a resolución de milímetros en un máximo de 148,94 ms.

### S25-27

**Estabilidad de conexiones**

tests/load_bots.cpp interrumpe el ensayo si pierde una sesión, falla un cliente, faltan pulsos o no se confirma el cierre. En las dos series se completaron todos los escalones. Se registraron 142 y 148 ticks tardíos a escala máxima.

### S25-28

**Carga continua**

[Serie de 180 segundos](validation/S25-sustained.json) de 100 bots móviles. Hubo 180 muestras, 58 975 movimientos, 5401 ticks y cero plazos vencidos. Los 100 clientes completaron el cierre y se confirmaron las 2500 posiciones finales en menos de 105 ms.

### S25-29

**Alcance del laboratorio**

[Perfiles y conclusiones](SCALABILITY.md) distinguen sesiones básicas, carga móvil con un script Lua por proceso y escenario funcional con tráfico y vehículos. Se acreditan 1024 bots en una instancia y 5000 en cinco mundos independientes de prueba. La capacidad con personas en juego permanece sin medir.

### Reapertura de S21-21 y S22-01 y S22-09

El primer dictamen sobre `27ffd2c` señaló que faltaba registrar accesos autorizados a registros, suspensiones e historial, y que la instalación del SDK tenía enlaces rotos y un ejemplo impreciso. Se reabrieron los tres criterios para la corrección.

- S21-21. DirectoryStore agrupa lecturas por sesión, minuto, operación e instancia en SQLite antes de entregar datos restringidos. La vista pública de auditoría excluye la etiqueta de sesión y los secretos. Los ensayos de panel y servidor gestionado comprobaron permisos, denegaciones, recuento de tres consultas, cambios de rol, ámbito y datos ocultos. Pasaron en 3,46 y 14,45 s.
- S22-01. Se instala SCRIPTING.md y se enlazan al repositorio los destinos externos al paquete. La comprobación de instalación recorre los enlaces locales de las cuatro guías.
- S22-09. La referencia y los dos catálogos se regeneraron con la aclaración de que exports.declare valida la función y registra el nombre. El ejemplo despacha la llamada desde on_export. En el primer ensayo se usó assert, ausente en el entorno restringido. Se corrigió la comprobación para usar una condición Lua y error. Instalación y referencia pasaron dos veces consecutivas en 1,99 s.


### Cierre 05 G02

**Inventario y dependencias**

La comparación de c680415 con a20f2a0 muestra 34 archivos añadidos, 36 modificados y cero eliminados. Se revisaron panel, supervisor, ejecución Lua, SDK, distribución, laboratorio, instrumentación, pruebas, CI y documentación. Se añade la serie S25-sustained.json al completar S25. Los manifiestos y recetas nativas permanecen intactos. Se amplió el rótulo de G05 para incluir explícitamente S21 a S25 junto con el control de regresión anterior.

### Cierre 05 G03

**Procedencia de los cambios**

Se cotejaron [procedencia](../THIRD_PARTY.md) y [avisos](../THIRD_PARTY_NOTICES.md). git diff --exit-code c680415 -- vcpkg.json vcpkg-configuration.json cmake THIRD_PARTY.md THIRD_PARTY_NOTICES.md pasó sin cambios. El código del bloque es propio. Se reutilizan las bibliotecas ya integradas y la biblioteca estándar de Python. La herramienta de pruebas de navegador 1.59.0 declara Apache-2.0 en sus metadatos locales. El navegador y el controlador se instalan en el entorno de pruebas y no se redistribuyen en VIMP. No se incorporaron fuentes ni binarios externos. El repositorio sigue sin licencia general declarada.

### Cierre 05 G04

**Compilaciones de la revisión auditada**

El código de [c683dfb](https://github.com/ROCLIC/VIMP/commit/c683dfbfc1c379c0e96b62b9931ff62c673fe3a9) se compiló con `cmake --build --preset windows-mingw --parallel 4` en Release con VIMP_PANEL_BROWSER_TEST activado. Se verificó `cmake --install build/windows-mingw --prefix <destino nuevo>` probando vimp-resource desde la instalación. La [matriz de compilación](https://github.com/ROCLIC/VIMP/actions/runs/50980744628) ejecutó windows-msvc y linux, además de la variante Linux con comprobación de memoria y comportamiento indefinido. Los tres destinos terminaron sin errores de compilación.

### Cierre 05 G05

**Suite completa sin omisiones**

[Informe local por prueba](validation/block05-windows.json). `ctest --preset windows-mingw --output-on-failure --output-junit build/windows-mingw/block5-audited.xml` completó 41/41 en 385,31 s. Las tres suites nativas incluidas comprenden 319 casos generales, 65 de protocolo y 15 de almacenamiento. No hubo casos omitidos. También pasaron las 11 pruebas de `python -m unittest discover -s tests -p block_gate_test.py`, el SDK instalado y las suites remotas de [Windows](https://github.com/ROCLIC/VIMP/actions/runs/50980744628/job/157387983328) y [Linux](https://github.com/ROCLIC/VIMP/actions/runs/50980744628/job/157387982912). Los registros de CI confirmaron 40/40 en Windows MSVC, 36/36 en Linux y 3/3 con sanitizadores. Se comprobó la publicación de los tres informes de pruebas y del paquete Linux.

### Cierre 05 G06

**Integración y regresión**

Se repitió la suite completa después de la revisión. Pasaron las rutas de persistencia, rol, flota, asientos, invitaciones, conexión, cuenta y actualización, el proceso supervisado y el panel en navegador. El catálogo y el SDK ejecutaron paquetes y plantillas de ambos lados. Los [tres contratos de almacenamiento](https://github.com/ROCLIC/VIMP/actions/runs/50980744919) y el empaquetado de Linux terminaron correctamente.

### Cierre 05 G07

**Revisión defensiva**

Se revisaron origen, sesión, permisos, rechazo de operaciones, revocación de reinicios, validación de configuración, registro de lecturas, separación de instancias y filtrado de secretos. Se verificaron rutas y tamaños de paquetes, firma, contenido alterado, caché dañada, reversión y rechazo de código que excede el presupuesto. Pasaron los casos negativos y las tres suites nativas con ASan y UBSan en CI. [Correcciones de auditoría](#reapertura-de-s21-21-y-s22-01-y-s22-09). El panel presupone una cuenta local de supervisor y un directorio de configuración protegidos.

### Cierre 05 G08

**Mediciones reproducibles**

[Metodología, escalones y límites](SCALABILITY.md). Dos series alcanzaron 5000 bots en cinco mundos. La prueba individual alcanzó 1024. La [serie de diez minutos](validation/S25-500-600s.json) añadió 600 muestras, 971 125 movimientos y 500 cierres. Hubo un tick fuera de plazo entre 18 000. El aumento observado de memoria entre el primer y último minuto no se ha atribuido por completo. Se conservan también los escenarios de [reproducción y red](SCENARIOS.md) y el perfil Lua de [S22-13](#s22-13).

### Cierre 05 G09

**Guías y contratos públicos**

Se cotejaron [panel](PANEL.md), [SDK](SDK.md), [recursos](RESOURCES.md), [scripting](SCRIPTING.md), [API generada](LUA_API.md), [sesiones](SCENARIOS.md) y [escala](SCALABILITY.md). La prueba de instalación compara las cuatro guías del SDK y sus enlaces locales. El generador coteja 60 símbolos y tres funciones nativas. Las pruebas cubren el índice y el paquete firmado. El formato del protocolo binario permanece intacto.

### Cierre 05 G10

**Evidencias por requisito y revisión**

El [inventario](validation/block05-inventory.json) reúne las revisiones desde c680415, los archivos y las 105 referencias de la lista de control, incluidas las tres verificaciones repetidas tras auditoría. La revisión documental [c81bd09](https://github.com/ROCLIC/VIMP/commit/c81bd098c1c83c6bd4962e0efc5bf9ffff9c14ed) contiene el informe de Windows, el inventario y la serie de 500 bots. Se cotejaron las pruebas y los enlaces con `python scripts/check_blocks.py` y las marcas de autoría con `python scripts/check_source_marks.py`.

### Cierre 05 G11

**Auditoría independiente**

[Dictamen](#auditoría-independiente-del-bloque-05) sobre la revisión corregida. Git confirmó que los cambios posteriores al código aprobado están limitados a la documentación.

### Cierre 05 G12

**Acta de cierre**

[Acta consolidada](#acta-de-cierre-del-bloque-05). Se contrastaron los recuentos por área, las evidencias y el resultado de la revisión independiente con la puerta de calidad.

## Auditoría independiente del bloque 05

**Auditoría independiente bloque 05** `APPROVED` `7bc550c9caeb64f4a5793878181180fb6a6f6e25`

El 25 de diciembre de 2026 la revisión independiente de [la web de VIMP](https://github.com/ROCLIC/VIMP/commit/7bc550c9caeb64f4a5793878181180fb6a6f6e25) aprobó el cambio incremental. Desde `d96370b` solo variaron `website/` y `docs/`. Se mantiene el dictamen de los 105 criterios del bloque 5 sobre el mismo motor. El revisor verificó las tres rutas en Chromium con seis anchos, la navegación sin JavaScript, las anclas anteriores, el buscador, la copia, los medios bajo demanda y las capturas. Contrastó la versión publicada, los 587 requisitos y los resultados de carga con los registros del proyecto. La comprobación local adicional de las descargas para Windows y Ubuntu confirmó las dos sumas SHA-256 de la Alpha 0.1.10.

### Dictamen anterior sobre d96370b

Revisión aprobada del motor y del panel `d96370bfb00c78ba27c35cddd4a37a1a57cdad3e`.

En la revalidación del 23 de diciembre de 2026 se revisaron los cambios de publicación en Windows y el control de revisión tras renovar el token. El auditor comprobó la cancelación al cambiar de generación, el límite de reintentos, la ausencia de reenvíos después de publicar y el rechazo de lecturas obsoletas. Aprobó `d96370b` sobre la base del dictamen previo. [Resultados integrales](#revalidación-del-panel).

### Dictamen anterior sobre c683dfb

El revisor independiente examinó los 105 criterios contra la directiva, el código y las pruebas desde c680415. El primer dictamen sobre 27ffd2c dejó abierto el bloque por el registro de lecturas privilegiadas y la documentación del SDK. El revisor cotejó los 14 archivos del [cambio correctivo](https://github.com/ROCLIC/VIMP/commit/c683dfbfc1c379c0e96b62b9931ff62c673fe3a9). Verificó en SQLite la agrupación de lecturas y la separación por sesión, minuto e instancia. Comprobó las guías instaladas, el ejemplo de despacho y la regeneración de 60 símbolos y tres funciones nativas. Aprobó la revisión corregida en el alcance del adaptador simulado.

La revisión también cotejó publicación, resolución, instalación y reversión de recursos, las seis corridas comparativas y los veinte ensayos de las dos series de escalabilidad y la carga inicial de tres minutos. La serie adicional de 500 clientes durante diez minutos y la verificación integral de CI se acreditan por separado en G08 y G05. Los cambios posteriores a la revisión funcional se limitan a docs.


## Acta de cierre del bloque 05

**Revalidación del 23 de diciembre de 2026 · BLOCK COMPLETED — 100% VERIFIED.** Se ratifican los 105 requisitos y 12 controles sobre `d96370bfb00c78ba27c35cddd4a37a1a57cdad3e`. La [revisión del panel](#revalidación-del-panel) amplía el acta original que se conserva a continuación.


22 de diciembre de 2026 · **BLOCK COMPLETED — 100% VERIFIED**

| Apartado | Requisitos originales | Verificados | Pendientes | Bloqueados |
|---|---:|---:|---:|---:|
| S21 · Panel de administración | 21 | 21 | 0 | 0 |
| S22 · SDK | 19 | 19 | 0 | 0 |
| S23 · Distribución de recursos | 14 | 14 | 0 | 0 |
| S24 · Pruebas | 22 | 22 | 0 | 0 |
| S25 · Escalabilidad | 29 | 29 | 0 | 0 |
| **Total** | **105** | **105** | **0** | **0** |

Se completaron los [12 controles](BLOCK_05_CHECKLIST.md) y la [auditoría independiente](#auditoría-independiente-del-bloque-05) aprobó `c683dfbfc1c379c0e96b62b9931ff62c673fe3a9`. La comprobación de cierre es `python scripts/check_blocks.py --close 5`. El bloque activo permanece en 5. El bloque 6 sigue sin iniciar.

### Entrega y trazabilidad

- Se amplió el panel con control del dedicado y de sesiones, recursos Lua, consola, programación, alertas, copias, roles y auditoría por instancia. Se corrigieron la carrera al asignar roles y las omisiones de registro de consultas privilegiadas.
- Se incorporaron el depurador, los tipos, el editor, el diagnóstico reproducible, la generación de referencias y las pruebas de recursos. Se corrigieron enlaces de instalación y la explicación del despacho de exports.
- El catálogo permite distribuir paquetes firmados desde repositorios propios con resolución, bloqueo, caché, actualización y reversión. Se verificaron versiones estables y escenarios de fallo.
- Se añadieron grabación, reproducción, diferencias de estado, pruebas con retardo y pérdida, e informes automáticos. El laboratorio retiró el límite redundante de 1000 bots y comprobó tanto la actividad como el cierre.
- El [inventario por revisión](validation/block05-inventory.json) detalla los hashes y archivos de los 21 commits de ROCLIC entre la base `c6804153b53a210765740f85b648de6a46766eae` y la revisión funcional, con 35 archivos añadidos y 38 modificados. El commit de evidencias `c81bd098c1c83c6bd4962e0efc5bf9ffff9c14ed` añade los informes block05-inventory.json, block05-windows.json y S25-500-600s.json en docs/validation. Con el acta se contabilizan 38 archivos añadidos, 38 modificados y cero eliminados. Se mantienen las [dependencias y avisos existentes](#cierre-05-g03), sin incorporar nuevas fuentes de terceros.

### Resultados y alcance

La [compilación](#cierre-05-g04) y las [pruebas](#cierre-05-g05) pasaron en las tres configuraciones. Se verificaron 41/41 pruebas locales en Windows, 40/40 en Windows MSVC, 36/36 en Linux, 3/3 suites instrumentadas y los contratos de almacenamiento. Los 11 casos del propio control de cierre pasaron.

En una instancia se probaron hasta 1024 clientes. Con 500 bots durante diez minutos se midieron 30 Hz, RTT p95 de 43,12 ms y un tick tardío de 18 000. Con 5000 bots en cinco instancias durante ocho segundos se midieron 29,95 Hz, RTT p95 de 92,44 ms y 148 ticks tardíos de 1199. La [medición de capacidad](SCALABILITY.md) describe el consumo de memoria y sus límites. Estos resultados acreditan un laboratorio con clientes simulados. La integración con GTA VI y la capacidad de un mundo compartido para 5000 jugadores reales quedan fuera de esta evidencia.


## Entrada del bloque 04

20 de diciembre de 2026. Base [9b7d484](https://github.com/ROCLIC/VIMP/commit/9b7d484ff8c29c6ee88caa7933d564db4159a697). El código aprobado es `53f5ee7`. Se confirmó la coincidencia de main y el cierre con `python scripts/check_blocks.py --close 3`. En Windows x64 se comprobó la compilación con `cmake --build --preset windows-mingw --parallel 4`. Pasaron 5/5 en 27,87 s mediante `ctest --preset windows-mingw -R 'storage-tests|resource-storage|directory-smoke|launcher-smoke|invite-smoke'`.

Se cotejaron las líneas 615 a 787 del plan y los 126 requisitos de la [lista](BLOCK_04_CHECKLIST.md). Las capacidades heredadas requieren pruebas antes de contar como verificadas.

| Apartado | Cantidad | Base y trabajo que depende de ella |
|---|---:|---|
| S16 | 29 | ResourceStorage y SQLite asíncrono, flota y puntos de control. Unificar adaptadores, verificar cuatro motores, migraciones, consistencia y latencia |
| S17 | 20 | Manifiestos, Lua y exports. Usar almacenamiento y API pública para 16 recursos sustituibles y un flujo de juego completo |
| S18 | 28 | Validadores, permisos, sesiones y cuotas. Comprobar autoridad, sanciones, trazas, credenciales y pruebas defensivas en VIMP |
| S19 | 29 | Launcher Windows, favoritos, historial, invitaciones y búsqueda. Medir recorridos, completar perfiles, accesibilidad y actualizaciones firmadas |
| S20 | 20 | Servicio de directorio, presencia y clientes propios. Verificar identidad, metadatos, privacidad, consultas, caducidad y operación |

### S16-01

**Conformidad de SQLite**

[ResourceDatabase](../engine/resources/resource_database.cpp) conserva el constructor de ruta y ejecuta la interfaz común mediante `sqlite_storage`. [SqliteStorageContract](../tests/resource_database_tests.cpp) prueba tipos y bytes nulos, límites, entradas inválidas, cuota, sobrescritura, aislamiento, borrado y reapertura. Se compilaron `vimp-server` y `vimp-storage-tests` en Windows MinGW. `ctest --preset windows-mingw -R 'storage-tests|resource-storage' --repeat until-fail:3` pasó 6/6 ejecuciones en 14,51 s.

### S16-02

**PostgreSQL con libpq**

La [ejecución 50590703191](https://github.com/ROCLIC/VIMP/actions/runs/50590703191/job/156103799154) de `74c3694` compiló los adaptadores en Ubuntu 24.04. Pasaron 7/7 pruebas. El mismo contrato tardó 456 ms en PostgreSQL 16.16 y 385 ms en SQLite. `psql` confirmó las 129 filas esperadas en una base aislada tras las operaciones. Windows MinGW sin libpq pasó las seis ejecuciones locales en 14,70 s. [Configuración](RESOURCES.md#postgresql).

### S16-03

**MySQL con InnoDB**

[MySQL 8.0.46 en Ubuntu](https://github.com/ROCLIC/VIMP/actions/runs/50590899880/job/156104400411) pasó las siete pruebas en `29901ab`. `MysqlStorageContract` tardó 373 ms y la consulta posterior validó 129 filas. PostgreSQL también pasó en esa revisión. Compilación de Windows MinGW y seis ejecuciones de regresión local en 14,56 s. [Opciones del servidor](RESOURCES.md#mysql).

### S16-04

**MariaDB en instancia aislada**

En `a3dfeec` la [instancia MariaDB 11.4.14](https://github.com/ROCLIC/VIMP/actions/runs/50591043083/job/156104837615) pasó 7/7 pruebas, con 327 ms para `MariaDBStorageContract`. El cliente SQL confirmó las 129 filas. PostgreSQL y MySQL pasaron sus respectivos trabajos en [la misma ejecución](https://github.com/ROCLIC/VIMP/actions/runs/50591043083). La regresión Windows MinGW pasó 6/6 en 14,78 s.

La [repetición de los contratos SQL en 1114679](https://github.com/ROCLIC/VIMP/actions/runs/50763292885) pasó PostgreSQL, MariaDB y MySQL tras limitar los índices de instalación a Ubuntu. El [fallo previo](https://github.com/ROCLIC/VIMP/actions/runs/50760994283) ocurrió al descargar metadatos de otro proveedor antes de ejecutar MySQL.

### S16-05

**Entrega asíncrona aislada**

Diez rondas de cuatro casos en `vimp-storage-tests` pasaron con el filtro `*AsyncRouting*:*CanSubmit*:*Unacknowledged*:*Undelivered*`. [AsyncRoutingPreservesIdentityAcrossOpenFailure](../tests/resource_database_tests.cpp) induce una excepción de apertura y continúa sobre SQLite real. Se comprobaron hilos de ejecución y entrega, orden, recurso, generación, ID, valor, ausencia de reintento de una escritura y de entregas duplicadas.

### S16-06

**Pool acotado**

`PoolBoundsConcurrentOpensAndReturnsConnections` mantiene una apertura reservada en otro hilo, comprueba `busy`, libera la escritura y lee 52 desde una única conexión SQLite. Se rechazaron capacidades 0 y 33. `AsyncRoutingPreservesIdentityAcrossOpenFailure` cubre la recuperación de la plaza tras excepción. Pasaron tres rondas de almacenamiento e integración en 14,83 s.

### S16-07

**Lotes atómicos**

`submit_transaction` confirmó un lote de dos saldos y revirtió una retirada ausente y el exceso de 128 claves. Se leyeron 75 y 25 tras los fallos y se verificó que la clave parcial no existía. Windows MinGW pasó seis ejecuciones en 15,08 s. [CI de f1692ef](https://github.com/ROCLIC/VIMP/actions/runs/50591414403) aprobó PostgreSQL, MySQL y MariaDB con el mismo contrato, SQLite y recuento externo de filas.

### S16-08

**Reutilización de sentencias preparadas**

El contrato repite escrituras y lecturas alternando cinco valores de distintos tipos y una clave ausente. Verifica la igualdad del contador de preparaciones en cada ciclo tras el primero. Windows MinGW pasó 6/6 en 15,20 s. [CI de 6375e7d](https://github.com/ROCLIC/VIMP/actions/runs/50591643465) confirmó las mismas comprobaciones en PostgreSQL, MySQL y MariaDB.

### S16-09

**Migración transaccional de datos existentes**

`MigratesLegacyValuesAtomicallyAndRetriesAfterFailure` parte del formato SQLite previo con un saldo y datos binarios. El autorizador de SQLite denegó crear los disparadores después de poblar las revisiones. Comprobó cero objetos nuevos y dos filas originales al revertir. Tras reintentar, la revisión pasó de 2 a 3 al modificar el saldo. Al reabrir se recuperaron los bytes nulos y el nuevo saldo. Pasaron seis ejecuciones locales en 15,43 s. El ensayo cubre la transición de SQLite anterior al bloque 4.

### S16-10

**Índice compuesto y coste de búsqueda**

Cinco ejecuciones de `StorageIndex.CompositeKeyAvoidsScansForResourceLookups` con SQLite en memoria y 1.024 lecturas cada una. `EXPLAIN QUERY PLAN` confirmó búsqueda por clave primaria `(resource,key)`. Frente a una copia sin índice y sin índices automáticos, los pasos de recorrido completo bajaron de 1.047.552 a 0 y los pasos de la VM de 3.418.112 a 13.312 en las cinco rondas. Mismos valores y predicados. Se midieron instrucciones y recorridos, no tiempo de disco.

### S16-11

**Coherencia de caché entre conexiones**

`CacheTracksCommittedRevisionsAcrossConnections` verifica aciertos, actualización propia y externa, rollback, eliminación y nueva alta con dos conexiones al mismo fichero SQLite. Las cinco rondas de caché, migración e índice pasaron. Otras seis ejecuciones de almacenamiento y Lua pasaron en 15,04 s. La comprobación de revisión sigue consultando SQLite. Los adaptadores remotos consultan directamente al motor.

### S16-12

**Copias consistentes sin sobrescritura**

[CI de 1b80745](https://github.com/ROCLIC/VIMP/actions/runs/50599919810) confirmó 129 registros en cada exportación PostgreSQL, MySQL y MariaDB. En SQLite, `resource_storage_smoke.py` mantuvo una escritura sin confirmar durante la copia y recuperó exactamente las dos filas comprometidas, incluido un texto binario. Rechazó el destino ocupado sin cambiar sus bytes. Dos intentos locales excedieron el tiempo de inicio anterior a la copia. Pasaron tres repeticiones sin cambios de tiempos en 11,85 s y [la batería remota](https://github.com/ROCLIC/VIMP/actions/runs/50599919673).

### S16-13

**Restaurar y volver a leer**

En `a3a8167` los [tres motores remotos](https://github.com/ROCLIC/VIMP/actions/runs/50757844711) restauraron sus 129 filas en otra base, rechazaron una segunda restauración sobre la tabla ocupada y produjeron archivos idénticos al volver a exportar. El dedicado recuperó saldo y cadena binaria desde otra base SQLite. La copia truncada se rechazó sin publicar el destino y pasó la comprobación de integridad sobre la válida. Tres rondas locales en 10,47 s.

### S16-14

**Reconexión con solicitudes pendientes**

En [57eb05c](https://github.com/ROCLIC/VIMP/actions/runs/50758395964) se configuró el cierre de sesión por un segundo de inactividad en los tres motores remotos. `check_idle_disconnect` esperó 2,2 s y encoló una escritura y una lectura. Hubo un error, dos aperturas en total y una lectura de la generación siguiente con el valor anterior, sin reintentos de escritura. `ReopensAfterLockedWriteWithoutReplayingIt` y `AsyncRoutingPreservesIdentityAcrossOpenFailure` pasaron cinco veces en Windows con SQLite.

### S16-15

**Diagnósticos de almacenamiento para Lua**

El trabajador clasifica fallos mediante `StorageFault` y el gestor entrega un cuarto argumento opcional a `on_storage_result`. Tres rondas de CTest con almacenamiento y dedicado pasaron en 19,06 s. Las pruebas nativas comprobaron apertura fallida, cuota y contención. El recurso Lua recibió `busy` y valor nulo en cuatro escrituras bloqueadas por ronda y ningún diagnóstico en la lectura válida. Se mantienen los argumentos anteriores.

### S16-16

**Control de versión del esquema**

SQLite rechazó la versión 2 sin crear la tabla de valores ni cambiar el indicador de versión. Cinco rondas con migración y reapertura y seis ejecuciones en CTest pasaron (18,85 s para CTest). [CI de 15f2bba](https://github.com/ROCLIC/VIMP/actions/runs/50758990344) estableció la versión futura en las bases desechables de cada motor. El adaptador y la cola rechazaron la escritura con `schema`. Se comprobó la versión intacta y se cotejó una nueva exportación con la anterior una vez restituida la versión de prueba.

### S16-17

**Usuarios entre procesos**

`tests/profile_smoke.py` mediante `vimp-resource-storage-smoke` escribió dos cuentas, cerró el dedicado y verificó ambos nombres y fechas en un proceso nuevo. Tres pasadas y otra tras ajustar la validación de tipos (3,88 s). Incluye acentos, byte nulo, rechazo de versión desconocida, truncamiento, tipo erróneo e identidad cruzada.

### S16-18

**Personajes por cuenta**

`vimp-resource-storage-smoke` con dos procesos dedicados y SQLite. En 4,00 s se comprobaron tres personajes con sus nombres, salud y nivel. Dos conservan la cuenta 7 y el tercero la 8. Una cuenta cero se rechazó antes de enviar.

### S16-19

**Artículos por personaje**

`vimp-resource-storage-smoke` con dos procesos dedicados y SQLite. En 4,17 s se recuperaron tres pilas. El artículo water mantuvo 17 unidades para el personaje 101 y tres para el 102. La radio conservó una unidad y se rechazó la cantidad cero.

### S16-20

**Estado de vehículos**

`vimp-resource-storage-smoke` con dos procesos dedicados y SQLite. Las dos matrículas, propietarios, combustible, integridad y estado de garaje se recuperaron en 4,21 s. Se rechazó combustible 101. CTest de flota y asientos pasó 2 de 2 en 16,20 s.

### S16-21

**Movimientos y saldos**

`vimp-resource-storage-smoke` con dos procesos dedicados y SQLite. En 4,20 s se recuperaron dos abonos y un cargo. La operación 52 mantuvo la referencia a 51 y el saldo de 24550 céntimos tras retirar 450 de 25000. Se rechazó un asiento descuadrado.

### S16-22

**Titularidad de propiedades**

`vimp-resource-storage-smoke` con dos procesos dedicados y SQLite. En 4,68 s se recuperaron las propiedades 71 y 73 del personaje 101 y la 72 del 102 con ubicación y cierre. Se rechazó el titular negativo.

### S16-23

**Organizaciones y miembros**

`vimp-resource-storage-smoke` con dos procesos dedicados y SQLite. En 4,65 s se recuperaron dos organizaciones con responsables distintos y tres relaciones de pertenencia con sus rangos. Se rechazaron nombre vacío y rango 11.

### S16-24

**Preferencias por cuenta**

`vimp-resource-storage-smoke` con dos procesos dedicados y SQLite. En 4,70 s se restablecieron idioma, volumen y avisos de dos cuentas, incluido el silencio a volumen cero. Se rechazó el volumen 101.

### S16-25

**Estado del mundo**

`vimp-resource-storage-smoke` con dos procesos dedicados y SQLite. En 5,19 s se restauraron dos registros completos a ambos lados de medianoche. Se rechazó el minuto 1440. Tres rondas de `*Checkpoint*:*Persistent*:*WorldRestore*` en vimp-tests pasaron 9 de 9, incluyendo salud, reasignación de entidades, estado de red y rechazo de datos inválidos.

### S16-26

**Tick bajo carga de escritura**

[Tres rondas completas](validation/block04-storage-load.json) de `tests/load_dedicated.py --bots 500 --hold-ms 3000 --disconnect paced --storage-load` con los ejecutables Windows MinGW, `configs/server.json`, mundo vacío y red local. Cuatro recursos con una escritura pendiente cada uno, 1200 escrituras en 600 ticks a 30 Hz, integridad comprobada tras cada cierre. P99 del trabajo completo de 3,4643 a 4,2973 ms, máximo 5,0527 ms frente a 33,3333 ms. Cero vencimientos y cero excesos de trabajo. El ensayo separado de contención en `resource_storage_smoke.py` exige progreso del hilo aun con la base bloqueada. Estos datos describen esta máquina y esta duración.

### S16-27

**Cierre con transacciones pendientes**

`OrderedShutdownDrainsTransactionsBeforeReopen` cerró la cola sin consumir las respuestas en tres ciclos de ocho transacciones. Comprobó todos los asientos y los dos saldos opuestos al reabrir. Cinco pasadas junto al cierre por excepción, 10 de 10. En tres rondas de `vimp-resource-storage-smoke` (15,55 s), el dedicado recuperó los registros de Lua en procesos nuevos.

### S16-28

**Salida durante escrituras bloqueadas**

`tests/storage_disconnect.py` lanzó un cliente local durante una reserva de escritura SQLite. Lua mantuvo hasta cuatro solicitudes pendientes y comprobó que había trabajo sin resolver cuando llegó la salida de la sesión correcta. Tras recibir `busy` volvió a leer 7 y una segunda conexión confirmó el mismo valor después del cierre. CTest pasó en 7,16 s. Las tres pruebas de 500 sesiones también mantuvieron escrituras activas durante las salidas sin contención artificial.

### S16-29

**Recuperación tras interrupción**

`tests/storage_recovery.py` interrumpió un escritor SQLite aislado con una actualización y 64 páginas de datos auxiliares sin confirmar. Comprobó el diario pendiente antes de que VIMP realizara la primera reapertura. Coincidieron todos los valores y revisiones, desapareció la tabla sin confirmar y `integrity_check` devolvió `ok`. CTest de almacenamiento y dedicado pasó 6 de 6 en 31,73 s. El ensayo simula la pérdida del proceso escritor en SQLite, sin simular daños del dispositivo.

### S17-01

**Distribución oficial de recursos de roleplay**

[Guía de instalación](../examples/roleplay/README.md) y manifiestos en `examples/roleplay`. CTest pasó tres comandos en procesos separados (1,08 s). Tras compilar e instalar Release en un directorio nuevo, el binario instalado cargó `identity` y `rp` y confirmó `rp stored Luz`. Se mantienen ocho entradas de configuración y se admiten hasta 24 recursos resueltos por dependencias. 39 pruebas de recursos y configuración pasaron, incluida la negativa de 25 antes de activar scripts.

### S17-02

**Arranque independiente**

`tests/roleplay_smoke.py` inició el mismo ejecutable desde un directorio temporal con configuración mínima sin manifiestos, módulos ni base de datos. Alcanzó `Waiting for connections...`, cerró correctamente sin crear la base y pasó luego los tres comandos del ejemplo. La búsqueda de referencias a la ruta del ejemplo y a su comando en `engine` y `server` no produjo coincidencias.

### S17-03

**Sustitución completa por un recurso comunitario**

`vimp-roleplay-smoke` pasó tres rondas en 5,12 s. Un directorio distinto con un solo manifiesto `community`, sin permisos, atendió `community:run join` mediante la API pública. El mismo binario ejecutó la configuración vacía y la oficial en cada ronda. Se comprobó la ausencia de carga de los módulos originales en el caso comunitario.

### S17-04

**Selección de personajes**

`vimp-roleplay-smoke` con reinicio del dedicado entre comandos. En 4,25 s pasó la suite con ocho casos de `characters`. Se crearon dos personajes, se cambió la selección y se renombró uno sin alterar el otro. Se rechazaron las ranuras vacías y una selección desde otra cuenta.

### S17-05

**Inventario persistente**

`vimp-roleplay-smoke` con reinicio del dedicado entre comandos. En 6,49 s se verificaron altas de dos artículos, retirada parcial, rechazo de retirada excesiva y cantidad negativa, lectura posterior y aislamiento de un segundo personaje.

### S17-06

**Economía en céntimos**

`vimp-roleplay-smoke` con reinicio del dedicado entre comandos. En 8,08 s se verificaron un abono y un cargo, el saldo resultante de 4900, el segundo movimiento de −100 y el inventario intacto. Se rechazaron un descubierto y un importe cero.

### S17-07

**Movimientos bancarios**

`vimp-roleplay-smoke` con reinicio del dedicado entre comandos. En 9,60 s se comprobó la conservación de 4900 céntimos tras depósito y retirada, distribuidos en 3400 de efectivo y 1500 de banco. Se denegó exceder cada saldo. El inventario siguió intacto.

### S17-08

**Empleos y turnos**

`vimp-roleplay-smoke` con reinicio del dedicado entre comandos. `--modules jobs` pasó diez comandos, incluidos trabajo fuera de turno y cambio de empleo en servicio denegados, consulta de tareas realizadas y apertura de turnos para dos profesionales diferentes.

### S17-09

**Intervenciones policiales autorizadas**

`vimp-roleplay-smoke` con reinicio del dedicado entre comandos. `--modules jobs police` pasó 17 comandos. Se consultó y liberó una retención persistida con agente y motivo. Se rechazaron oficio incorrecto, repetición, agente desconocido y actuación sobre sí mismo.

### S17-10

**Flujo de atención médica**

`vimp-roleplay-smoke` con reinicio del dedicado entre comandos. `--modules jobs medical` pasó 17 comandos. Comprobó admisión, tratamiento, consulta y alta con el mismo sanitario. Se rechazó el acceso policial, el tratamiento sin admisión y el alta prematura.

### S17-11

**Organizaciones y miembros**

`vimp-roleplay-smoke` con reinicio del dedicado entre comandos. Ocho comandos de `organizations` comprobaron dirección, alta sin duplicados, consulta interna, traspaso con intercambio de plaza, retirada y denegación de lectura tras la baja.

### S17-12

**Bandas y bajas voluntarias**

`vimp-roleplay-smoke` con reinicio del dedicado entre comandos. Dieciséis comandos de `organizations gangs` verificaron que el mismo identificador 5 conserva dos registros independientes, la baja voluntaria y el rechazo de invitación sin autoridad y de abandono por la dirección.

### S17-13

**Propiedades y cambio de titular**

`vimp-roleplay-smoke` con reinicio del dedicado entre comandos. Seis comandos verificaron alta única, apertura, cambio de titular, cierre automático y pérdida de acceso del titular anterior.

### S17-14

**Registro y recuperación en garaje**

`vimp-roleplay-smoke` con reinicio del dedicado entre comandos. Seis comandos de `garage` comprobaron alta, retirada, rechazo de otro titular y de una retirada duplicada, estacionamiento y consulta de la matrícula y el combustible.

### S17-15

**Titularidad compartida con garaje**

`vimp-roleplay-smoke` con reinicio del dedicado entre comandos. Doce comandos de `garage vehicles` comprobaron que el nuevo titular recoge el mismo vehículo con combustible 65, que el anterior pierde acceso y que el traspaso fuera del garaje se rechaza.

### S17-16

**Compra y cobro en una escritura**

`vimp-roleplay-smoke` con reinicio del dedicado entre comandos. Veintitrés comandos de `inventory economy bank shops` comprobaron la compra de una radio por 2500, saldo final 900 y banco 1500. Se rechazaron falta de efectivo, cantidad negativa y producto desconocido. Banco e inventario leyeron el mismo estado.

### S17-17

**Administración desde el anfitrión**

`vimp-roleplay-smoke` con reinicio del dedicado entre comandos. Seis comandos comprobaron suspensión, consulta de motivo y restitución por el operador configurado. Se denegaron autoactuación y acciones con otro identificador.

### S17-18

**Permisos antes de ejecutar acciones**

`vimp-roleplay-smoke` con reinicio del dedicado entre comandos. Veintisiete comandos de `admin jobs properties` comprobaron que la suspensión del actor 6 bloquea asignación de empleo y registro de propiedad. Al restituir el acceso pudo aceptar el empleo.

### S17-19

**Registro de actividad del conjunto**

`vimp-roleplay-smoke` con reinicio del dedicado entre comandos. Once comandos de `admin identity` dieron exactamente un evento de actividad por operación, incluidas las acciones denegadas. La prueba compara los cuatro campos con la acción y el resultado esperado.

### S17-20

**Recorrido integrado de roleplay**

`vimp-roleplay-smoke` completó 103 comandos en 58,36 s. El escenario utilizó los 18 recursos en servidor simulado mediante manifiestos, comandos del anfitrión, callbacks, exports y almacenamiento público. Reinició el proceso para cada acción con una misma base, verificó las salidas exactas y un evento por comando. Incluye selección de personaje, fondos e inventario, servicios, grupos, traspasos, suspensión y restitución. No acredita autenticación de personajes remotos ni integración gráfica.

### S18-01

**Autoridad por frontera**

[Matriz de autoridad](SECURITY.md#fronteras-de-autoridad-de-vimp). Las siete pruebas nativas indicadas pasaron tres veces (21 de 21) en el adaptador simulado y red de bucle local. Los 103 comandos de S17-20 verifican la ruta del anfitrión. Las credenciales del operador y del publicador se contrastan además en S18-03.

### S18-02

**Validación del protocolo**

`vimp-protocol-tests` ejecutó 63 pruebas por ronda, 189 de 189 en tres rondas (30, 22 y 23 ms). Incluye `RejectsEveryTruncatedPrefix`, `RejectsCorruptHeaderAndPayload`, `RejectsInvalidStringsAndSemanticValues` y `ValidatesCapabilityRequirements`.

### S18-03

**Accesos privados y operador**

CTest local `vimp-(invite|directory|panel)-smoke` pasó 3 de 3 en 22,02 s. Se ejercitaron invitaciones privadas, identidad del operador con cookie y credencial de publicación por servidor. El modo de desarrollo abierto admite invitados y la conexión IP directa no verifica certificados de identidad del servidor.

### S18-04

**Uso único de credenciales y mensajes**

Dos rondas de `RejectsDuplicateHandshake`, `ResumeRejectsWrongAndReplayedCredentialsAndExpiresReservations` y `DoesNotReuseSessionIdentifiersAfterDisconnect` pasaron 6 de 6 (16,21 s). `vimp-invite-smoke` también acepta el primer uso válido y rechaza el segundo en el mismo servidor.

### S18-05

**Origen y autorización de eventos**

Dos rondas, 10 de 10 en 241 ms. `RejectsWrongSessionAndDirection`, `ExchangesResourceEventsOnlyWithNegotiatedSessions`, `LuaNetworkRoundTripIdentifiesSenderAndOnlyRepliesToRequester`, `LoadsOnlyTheLocalSideAndLimitsNetworkTopics` y `RoutesTypedEventsOnlyToDirectDependencies`. El formato acotado se comprobó en S18-02.

### S18-06

**Cuotas y recuperación**

Seis ejecuciones correctas en 2549 ms. `EnforcesTrafficLimit` y `EnforcesByteLimitIndependentlyOfMessageLimit` verifican las cuotas duras de mensajes y bytes. `VoiceQuotaContainsBurstsAndRecovers` comprueba que la voz vuelve a circular tras agotar la cuota temporal.

### S18-07

**Límites de mensajes y colas**

Tres rondas de `Protocol.*Bound*` comprobaron seis casos de protocolo por ronda. `DefersIncomingEventsAndBoundsQueueAndDispatch`, `BoundsAndSanitizesConsoleMessages` y `LoadsOnlyTheLocalSideAndLimitsNetworkTopics` comprobaron tres de recursos por ronda. Total 27 de 27 en 65 ms.

### S18-08

**Rechazos por rol y contexto**

`tests/roleplay_smoke.py --modules admin properties` pasó 15 comandos. El registro de actividad distinguió `denied` de `stored` y `read` en cada caso. Incluye operador incorrecto, suspensión activa y pérdida del permiso del titular anterior.

### S18-09

**Movimiento autoritativo**

Doce de doce en dos rondas (1201 ms). `MovementOwnershipRejectsAnotherSessionsInputAndPreservesDriver`, `ObserverCannotSendMovementWithoutAPlayerAssignment`, `VehicleAccelerationIntegratesDistanceAndClampsAtCruiseLimit`, `StoppedEngineReconcilesDriverWithoutMovingOrDroppingSession`, `SweptCollisionStopsAtContactAndReplicatesDamageOnce` y `SteeringFollowsAuthorizedCardinalStepsAndKeepsOtherAxes` cubrieron control, posición, integración temporal, velocidad y colisión.

### S18-10

**Precondiciones de acciones**

Quince de quince (1780 ms) en `ActorActionsRequireAnAssignedPlayerOnTheServer`, `DynamicVehicleEntryChecksDistanceInThreeDimensionsAndKeepsSessionActive`, `DriverLightsRequireCurrentSeatAndRejectPreviousOwner`, `ValidatedDamageReplicatesOnlyTheResultAndNeverUnderflows` y `EngineTransitionsReplicateAndAllowBrakingWhileOff`. Se añadieron a la cobertura de roles y operaciones de S17-20.

### S18-11

**Unicidad de entidades**

Doce de doce en 1563 ms. `ConcurrentSeatClaimsAndDisconnectPreserveWorldInvariants`, `RepeatedFleetCreationAndRestoreKeepOneLiveVehiclePerSlot`, `FreshReconnectRetiresOldNetworkIdInEveryObserverView` y `RetiredVehicleReleasesLegacyDriverAndPassengerWithoutRebindingReplacement` comprobaron asientos, plazas de flota e identidades reemplazadas.

### S18-12

**Autorización y atomicidad de operaciones**

`--modules inventory economy bank shops admin` pasó 36 comandos. Tras suspender al comprador, una compra y una retirada fueron denegadas y registradas. Tras restituirlo, efectivo, banco, cantidades, secuencia e importe coincidieron con el estado previo. `SqliteStorageContract`, `OrderedShutdownDrainsTransactionsBeforeReopen` y `ReopensAfterLockedWriteWithoutReplayingIt` pasaron en 2829 ms.

### S18-13

**Origen autoritativo de la réplica**

Doce de doce en 690 ms, tres rondas de `MovementOwnershipRejectsAnotherSessionsInputAndPreservesDriver`, `ClientCannotPublishWorldPositions`, `ReplicatesBagOnlyToAuthorizedSession` y `AuthorityHandoffKeepsPassengerAndSeparatesFormerDriversInput`. El cliente sin control no publica posiciones y se separan las entradas al cambiar de conductor.

### S18-14

**Renovación e invalidación de sesiones**

El panel sustituye la sesión del mismo operador al volver a autenticarse en ese navegador. `vimp-panel-smoke` pasó tres rondas en 9,97 s, incluido rechazo de la cookie anterior y CSRF antiguo, caducidad forzada en la base temporal, cierre y cambio de contraseña. El juego verifica identidad, caducidad y rotación de la reanudación en S18-04.

### S18-15

**Baneos privados con ámbito y vencimiento**

`vimp-managed-smoke` pasó en 15,46 s y en 10,87 s al ampliar el caso a una sesión activa. Con dos lecturas independientes de SQLite, comprobó nombre normalizado, separación por servidor, expiración, rechazo de una invitación anterior y persistencia al reiniciar. El cliente activo salió con `Access suspended`. El alcance es el nombre validado en ese servidor privado, sin identificación global ni de dispositivo.

### S18-16

**Aplicación y retirada de sanciones**

`vimp-panel-smoke` y `vimp-managed-smoke` pasaron 2 de 2 en 18,37 s. La ruta privada denegó falta de CSRF, tiempo cero, ámbito adicional y cambios duplicados. Tras levantar la sanción se pudo emitir una invitación. `node --check` validó el código de la interfaz y se verificaron 59 identificadores HTML únicos. Prueba de la ruta HTTP y controles estáticos, sin simulación de clics.

### S18-17

**Eventos de seguridad consultables**

`vimp-panel-smoke` pasó dos veces en 5,82 s. La consulta requiere sesión. Se verificaron inicio fallido sin nombre atribuido, acceso correcto, cierre y rechazo CSRF, con hora y contador. La respuesta excluyó contraseña, cookies, CSRF y tokens de publicación. Se conservan como máximo 512 grupos separados del historial administrativo.

### S18-18

**Auditoría de sanciones administrativas**

`vimp-managed-smoke` pasó en 9,51 s. El historial de la API y la reapertura de la base devolvieron las mismas acciones. Se cotejaron `ban` y `unban` una vez cada una, en orden temporal, con el operador autenticado, el ámbito y el nombre normalizado. Las solicitudes rechazadas no crearon acciones exitosas.

### S18-19

**Aislamiento de recursos**

Dieciocho de dieciocho en 139 ms. Tres rondas de `IsolatesGlobalsAndTimersBetweenSiblingResources`, `IntersectsResourcePermissionsWithHostAndSide`, `ExposesOnlyTheSettingsOfTheRunningResource`, `RoutesTypedEventsOnlyToDirectDependencies`, `ClientScriptRunsCommandsWithNoWorldOrPrivateStorage` y `RestartsOnlyLiveBranchAndFiltersLateResultsByInstance`. El aislamiento se aplica entre VM del proceso.

### S18-20

**Acceso a credenciales y exclusión de registros**

Las claves de invitación y bases nuevas del directorio se crean con permisos del propietario. `vimp-invite-smoke` confirmó la DACL protegida de Windows mediante .NET, rechazó un enlace adicional y comprobó que clave e invitación no figuraban en el log (13,57 s tras sustituir la consulta a un módulo de PowerShell no disponible). Directorio, panel y servidor administrado pasaron en la ejecución previa. Las bases anteriores conservan sus permisos.

### S18-21

**Autorización y validación de APIs**

`vimp-(directory|panel|managed)-smoke` pasó 3 de 3 en 17,68 s. Las lecturas públicas excluyen credenciales. Las mutaciones se comprobaron con origen, sesión y CSRF. El panel rechazó un cuerpo fuera de límite, campos adicionales y puerto booleano aun con sesión y CSRF correctos. La publicación manual sobre una entrada administrada quedó denegada.

### S18-22

**Origen verificable de recursos e invitaciones**

`vimp-sdk-smoke` pasó dos rondas en 8,66 s. `tests/package_cases.py` verifica la firma de paquetes con la clave confiable, rechaza otra clave y contenido alterado en instalación y actualización. La invitación de S18-03 se vincula al servidor y al nombre. Las actualizaciones del launcher se evalúan aparte en S19.

### S18-23

**Entorno propio de validación**

[Alcance y reproducción](VALIDATION.md#pruebas-defensivas-del-bloque-4). Se ejecutaron las cinco suites de integración indicadas en S17-20, S18-20 y S18-21 con ejecutables de la rama local, bases de prueba aisladas y procesos de bucle local. Los casos de red nativos de S18-01 a S18-14 usan el adaptador simulado.

### S18-24

**Datos generados para el parser de configuración**

`Config.GeneratedSettingsFollowDeclaredBounds` generó con semilla 18024 256 valores por cada campo de puerto, jugadores, tick y radio. Por valor comprobó aceptación, exceso, tipo incorrecto y duplicado. Tres rondas de 4096 comprobaciones pasaron en 165 ms, sin E/S de red.

### S18-25

**Límites del ciclo de serialización**

`Protocol.GeneratedEventSizesPreserveBinaryPayloads` con semilla 18025 comprobó las 130 longitudes de 0 a 129 con 16 contenidos cada una, 2080 casos por ronda. Verificó la igualdad de bytes al recodificar, el límite de paquete y el rechazo de 129 bytes. Tres rondas junto a `RejectsEveryTruncatedPrefix`, seis de seis en 11 ms.

### S18-26

**Entrega de mensajes y transiciones**

`WorldAssembly.GeneratedDeliverySchedulesMatchCompleteFrames` usó semilla 18026 y 2048 secuencias con orden alterno, pérdida, repeticiones y entregas antiguas. Verificó que solo se publicaran vistas completas una vez. Junto con los 10000 datos sintéticos de `Protocol.RandomInputsStayBounded`, tres rondas de ambas pruebas pasaron en 56 ms.

### S18-27

**Cobertura de valores persistidos**

`StorageCodec.GeneratedValuesCoverLengthAndTypeClasses` recorrió 130 de 130 longitudes previstas y tres de tres tipos del contrato con semilla 18027. Se añadieron números de ambos signos y las ocho entradas inválidas de `RejectsMalformedValuesAndPreservesTypes`. Tres rondas, seis de seis. La medida corresponde a clases de entrada, sin inferir cobertura de líneas de código.

### S18-28

**Revisión de privacidad y controladores**

[Alcance de privacidad](SECURITY.md#privacidad-del-cliente-de-referencia). Se examinaron las tablas de importaciones del cliente, dedicado y launcher de Windows (457, 471 y 237 símbolos), los objetos de bibliotecas y los fuentes. Sin paquetes SYS o INF propios ni uso directo de lectura o escritura de memoria ajena en los módulos revisados. Voz optativa y moderación sin huella de dispositivo.

### S19-01

**Comparación reproducible del launcher**

La revisión interna S19-01 de las funciones documentadas de búsqueda identificó coincidencias literales por campo o sobre texto unido. VIMP añadió intersección de fragmentos sin exigir orden y conservó la tolerancia a tildes. `vimp-launcher-smoke` probó puerto antes del nombre y conexión (7,11 s). [Cinco pares de medidas](validation/launcher-s19.json) comparan el ejecutable previo de VIMP en 6d352f2 con el cambio sobre el mismo recorrido. Mediana del catálogo 206,95 a 51,63 ms, arranque 39,91 a 39,94 ms, filtro mediano 0,582 a 0,592 ms y mediana del p95 1,702 a 1,582 ms. Se midieron únicamente binarios propios, sin atribuir velocidades a terceros.

### S19-02

**Interfaz de exploración y conexión**

[Captura del launcher](validation/launcher-S19-02.png) con datos sintéticos en Windows y selección aplicada a los campos de conexión. Se revisaron ambas columnas y el estado de selección a 96 ppp. Dos rondas de `vimp-launcher-smoke` pasaron en 13,88 s e incluyeron filtro, selección conservada, favoritos, apertura privada, cierre y relectura del historial.

### S19-03

**Perfil de rendimiento en Windows**

[Cinco ejecuciones](validation/launcher-S19-03.json) con `tests/launcher_profile.py`, 500 entradas y 60 filtros por proceso. Medianas de 37,675 ms hasta el primer control disponible, 27,757 ms para el catálogo en loopback, 0,626 ms por filtro, 1,629 ms para el p95 por ronda y 10977280 bytes residentes al terminar. El sondeo añade hasta 25 ms por observación. Ventana oculta y perfil temporal.

### S19-04

**Sesión de jugador en el launcher**

`vimp-launcher-account` usó controles Win32 y directorio HTTP de bucle local. Comprobó credencial errónea, separación de roles, verificación de la sesión, limpieza del campo de contraseña, bloqueo del origen y revocación en SQLite. Junto al acceso como invitado, directorio y panel, 4 de 4 en 18,97 s. El usuario del directorio es independiente de las invitaciones privadas.

### S19-05

**Perfiles de jugador por cuenta**

Dos rondas de `vimp-launcher-account` pasaron en 11,19 s. La prueba guardó dos perfiles en la base del directorio, actualizó uno, verificó la ausencia de perfiles en una segunda cuenta, volvió a entrar y seleccionó ambos comprobando nombre y modo. Al salir se vació la lista y se restauró el nombre de invitado.

### S19-06

**Directorio de servidores utilizable**

`vimp-directory-smoke` y `vimp-launcher-smoke` pasaron en 12,22 s. Se publicaron datos de un dedicado local, se consultó el catálogo por HTTP y se comprobó que la selección y la nueva consulta conservaran la dirección. Se revisó además la ventana con 500 entradas y la cuenta visible.

### S19-07

**Búsqueda reproducible**

La ronda del launcher de S19-06 comprobó ausencia de coincidencias, `ELITE` frente a un nombre acentuado, dirección y puerto, orden inverso separado por ` + ` y consulta vacía, con selección persistente. S19-03 verificó 300 consultas sobre 500 filas.

### S19-08

**Filtros de ocupación y texto**

`tests/launcher_catalog.py` en `vimp-launcher-account` seleccionó cada fila y cotejó el puerto de destino. Con cuatro registros y el texto puerto, obtuvo dos con plazas, dos con jugadores y uno al exigir ambas condiciones. Sin texto se recuperaron dos con ambas condiciones y cuatro al restablecer todo. CTest pasó en 5,88 s.

### S19-09

**Favoritos persistentes**

Dos rondas de `vimp-launcher-smoke` en 14,14 s. Se guardó la dirección seleccionada, se comprobó el JSON, se volvió a abrir el launcher y se retiró el favorito desde su vista. Se verificó la lista vacía sin perder el historial.

### S19-10

**Historial local de conexiones**

En las mismas dos ejecuciones, tras abrir el cliente con invitación se cotejó el destino completo del historial con la dirección esperada. Al reiniciar se consultó la vista Recientes y se confirmó que quitar el favorito conservaba el destino. El historial indica lanzamientos de cliente.

### S19-11

**Conexión rápida persistente**

`tests/launcher_connect.py --quick-only` fijó el destino, reinició la ventana, modificó el puerto y comprobó que una invitación anterior se descartase al cambiar de destino. En el siguiente intento abrió el cliente en el puerto guardado y el servidor registró la conexión.

### S19-12

**Conexión directa al dedicado**

`vimp-launcher-connect` pasó en 7,05 s con dos dedicados temporales en puertos dinámicos. Se verificó la conexión rápida y, con perfil nuevo y sin directorio, la conexión directa introduciendo IPv4 y puerto. En ambas el servidor aceptó al cliente, finalizó y se reactivó el botón.

### S19-13

**Invitación al destino seleccionado**

`vimp-launcher-smoke` pasó en 6,96 s. Se rechazó un código incompleto antes de lanzar el cliente. Una invitación válida para la dirección seleccionada llegó al dedicado con el nombre esperado. No persistió en el historial y el campo quedó vacío.

### S19-14

**Admisión a servidor privado**

`vimp-invite-smoke` y `vimp-launcher-smoke` pasaron 2 de 2 en 20,80 s. Se comprobaron las negativas por falta de invitación, nombre o servidor distintos, caducidad y segundo uso. El recorrido positivo desde la interfaz obtuvo una sesión verificada en el dedicado privado.

### S19-15

**Presencia y transición a desconectado**

`vimp-launcher-account` pasó en 7,32 s. Con un servidor seleccionado se comprobó el estado en línea, la transición a sin conexión tras el cierre anunciado, la retirada en la consulta siguiente y su vuelta al reanunciarlo. El catálogo consultado se actualiza cada 15 s mientras la vista y el origen siguen activos.

### S19-16

**Ping observado de la sesión activa**

El cliente comparte solo su medición de ida y vuelta con la ventana de Windows en una región local de cuatro bytes. `vimp-launcher-connect` registró 34,7 y 34,9 ms en bucle local, con ausencia explícita de muestra antes y después de conectar. CTest pasó en 7,25 s. No se extrapola la medición a otros servidores.

### S19-17

**Ocupación actualizada**

`vimp-launcher-account` pasó en 12,12 s. Se comprobó en el texto del control nativo el cambio de 12/16 a 14/16, la ausencia del valor obsoleto al desconectar y el retorno con 5/16 tras un nuevo anuncio.

### S19-18

**Selección de idioma del servidor**

`vimp-launcher-account` pasó en 7,60 s. Cambió el idioma anunciado en el directorio entre es, en, pt, fr y de. Cada opción seleccionó solo el puerto 31001. Todos devolvió los cuatro registros. Este control filtra por idioma de la comunidad y la interfaz sigue en español.

### S19-19

**Navegación por categorías**

`vimp-launcher-account` y `vimp-launcher-smoke` pasaron en 15,32 s. Roleplay seleccionó dos puertos, Carreras y Libre uno por opción. La intersección con idioma y ocupación produjo un resultado y luego ninguno, según los datos de prueba. [Ventana comprobada](validation/launcher-S19-19.png).

### S19-20

**Actualización automática según política**

`vimp-launcher-update` pasó dos veces en 8,87 s. Sin permiso automático no hubo consultas. Al habilitarlo se aceptaron las series 1 y 2, se probaron los ejecutables y se actualizó la selección sin sustituir los originales. [Operación](LAUNCHER.md#canal-de-actualización-para-windows-x64).

### S19-21

**Integridad de la versión activa**

En las dos ejecuciones, `--verify-only` identificó un cliente ausente con 31 y un launcher modificado con 32, sin realizar consultas de red.

### S19-22

**Reanudación con verificación**

La prueba local `tests/launcher_update.py` interrumpió la descarga tras 262144 bytes. La respuesta 206 aportó los 13714956 restantes. Se comprobó SHA-256 y la igualdad byte por byte.

### S19-23

**Recuperación de una versión válida**

Se recuperó la serie 1 tras dañar la 2 sin bajar el máximo aceptado. Un candidato firmado de la serie 4 con cliente inválido devolvió 7 y mantuvo la serie 3 verificable. La primera prueba agotó el plazo al intentar abrir un formato inválido. Se añadió GetBinaryTypeW y se repitió con éxito.

### S19-24

**Caché de descargas**

`vimp-launcher-update` comprueba la retirada del parcial tras promoverlo y el vaciado de su etiqueta. Al cambiar la huella tras un contenido incorrecto, la nueva transferencia comenzó en cero. La instalación original y las versiones históricas se conservan.

### S19-25

**Diagnósticos de conexión y actualización**

`vimp-launcher-connect` pasó en 7,42 s. La ventana muestra el rango del puerto, cómo corregir la URL del directorio y dónde revisar la clave ante un aviso de firma. El actualizador distingue también interrupción, contenido dañado y fallo de arranque.

### S19-26

**Preferencias de sesión persistentes**

`vimp-launcher-connect` pasó en 7,47 s. Cambió el modo, la ocupación, el idioma y la categoría y recuperó las cuatro selecciones al reabrir la ventana con el mismo perfil local. Conservó el destino rápido.

### S19-27

**Teclado, foco y nombres accesibles**

`tests/launcher_access.py` envió Tab en 18 controles, leyó el foco del hilo de la ventana en cada paso y comprobó el retorno al campo inicial. Windows UI Automation devolvió 18 nombres distintos y no vacíos tras corregir campos que anunciaban el valor o quedaban sin nombre. Prueba de ventana oculta en Windows, sin evaluación humana con lector de pantalla.

### S19-28

**Firma de versiones de Windows**

El firmador nativo y `vimp-launcher-update` probaron claves efímeras Ed25519, rechazo de clave ajena sin activar ni pedir binarios, manifiesto modificado o sin firma, y un binario de tamaño correcto con contenido diferente. Ninguno sustituyó la versión buena.

### S19-29

**Tráfico de actualizaciones parciales**

En Windows MinGW el manifiesto midió 325 bytes. Con cambios aislados se descargaron 13977105 bytes de cliente y cero de launcher, luego 7696917 bytes de launcher y cero de cliente. Repetir la serie no pidió binarios. Se midieron cuerpos HTTP locales, sin cabeceras ni sobrecarga de transporte. Las cuatro pruebas `vimp-launcher-*` pasaron en 25,90 s.

### S20-01

**Registro y visibilidad inicial**

`vimp-directory-smoke` pasó en 4,85 s con un dedicado local y el agente de presencia. `tests/directory_contract.py` comprobó que el alta no publica antes del primer anuncio y que el mismo destino no admite otro registro.

### S20-02

**Renovación autenticada**

La prueba de contrato HTTP rechazó la solicitud sin portador y con clave incorrecta (401). El portador propio obtuvo 204 y renovó la presencia a los 39 segundos. El agente de presencia también publicó el cierre.

### S20-03

**Vigencia del anuncio**

Con reloj controlado en el servicio, la presencia seguía vigente 39 segundos después de renovar y dejó de publicarse a los 40. La vista de operación reflejó la desconexión. El cierre explícito retiró el anuncio de inmediato.

### S20-04

**Ocupación y privacidad del jugador**

La prueba de contrato rechazó ocho registros incorrectos, incluidos booleanos numéricos, exceso de ocupación y una lista de nombres. Aceptó 1024 de 1024 plazas y verificó el conjunto exacto de campos públicos. El ensayo con dedicado verificó un jugador conectado.

### S20-05

**Metadatos persistentes del anuncio**

`vimp-directory-contract` pasó en 0,93 s. Verificó la categoría y la igualdad del catálogo al reabrir la base. Se mantienen registros previos sin metadatos opcionales. El lector Windows admite hasta 768 KiB para 500 entradas enriquecidas.

### S20-06

**Etiquetas públicas**

El contrato HTTP recuperó las dos etiquetas en el orden registrado y rechazó duplicados, caracteres inválidos y nueve etiquetas. El operador controla su escritura.

### S20-07

**Idiomas publicados**

El contrato leyó los cinco idiomas admitidos tras cada cambio del operador y rechazó un idioma ajeno a la lista. S19-18 verifica también su selección en Windows.

### S20-08

**Regiones del directorio**

Se publicó ES, se recuperó por HTTP y tras reabrir SQLite. Se rechazaron códigos fuera del formato de dos letras mayúsculas.

### S20-09

**Búsqueda por términos**

`tests/directory_contract.py` validó términos en distinto orden y caja, caracteres UTF-8 de Montaña, búsqueda por destino completo y una consulta sin resultados sobre cuatro anuncios.

### S20-10

**Paginación estable**

Las dos páginas de dos registros concatenadas coinciden con el listado por identificador. Se comprobaron último elemento, página vacía, límites 0 y 501, repetición de parámetro y desplazamientos negativos o excesivos.

### S20-11

**Filtros combinados**

Región, categoría, idioma y etiqueta con ocupación devolvieron los identificadores previstos para plazas libres, con jugadores y ambas condiciones. La búsqueda adicional redujo el resultado a cero. Se rechazaron 12 consultas incorrectas.

### S20-12

**Descubrimiento privado separado**

Un alta privada nunca apareció en listado ni búsqueda. Solo la credencial específica permitió consultar el anuncio vigente. Se comprobaron ausencia, desconexión, renovación, rotación y separación del token del agente.

### S20-13

**Invitación vinculada al dedicado**

`vimp-invite-smoke` pasó en 13,79 s con dos dedicados. La invitación se rechazó para otro nombre, otro proceso y un segundo uso. El destino correcto admitió al invitado. [Contrato](INVITATIONS.md).

### S20-14

**API v1 y clientes propios**

[API y reglas de publicación](DIRECTORY.md#api-pública-v1). En 24,09 s pasaron las cuatro pruebas de contrato, agente con dedicado, panel e invitaciones. El formato sin consulta conserva el objeto servers utilizado por el launcher.

### S20-15

**Límites del servicio HTTP**

La prueba de contrato aisló lecturas, escrituras y presencia con presupuesto de una petición por minuto. En dos ventanas cada primer intento llegó al servicio, el exceso devolvió 429 con Retry-After 60 y los cupos se recuperaron con reloj monotónico controlado.

### S20-16

**Identidad de la publicación**

El alta corresponde al operador y cada portador se vincula a un registro mediante su resumen. La rotación rechazó el token previo y admitió el nuevo. El agente no pudo modificar una presencia reservada al proceso administrado.

### S20-17

**Integridad de los campos del anuncio**

Se rechazó añadir id, visibilidad, dirección, región, puerto o nombre al anuncio. Dos agentes conservaron sus ocupaciones independientes, 7 y 4. Los contadores proceden del agente autorizado, con validación de tipos y rangos.

### S20-18

**Vigencia de la caché pública**

`tests/directory_contract.py` confirmó un acierto y la invalidación al modificar idioma o visibilidad desde otra instancia SQLite. La lectura en el segundo 39 no prolongó la publicación a los 40. Las respuestas privadas y administrativas nunca se guardan en esta caché.

### S20-19

**Salud y métricas del descubrimiento**

`GET /v1/health` observó aciertos y fallos de caché, respuestas y seis excesos de cuota. Una indisponibilidad simulada de SQLite produjo dos 503 sin datos internos en salud y catálogo. Al recuperar el servicio se contabilizaron ambos errores.

### S20-20

**Capacidad y arquitectura del directorio**

[Medición reproducible](validation/directory-S20-20.json) con `python tests/directory_capacity.py --services services`. Con 500 registros y 80 lecturas por variante, p95 de 6,969 ms sin caché y 2,382 ms con caché. Cuatro trabajadores completaron 80 páginas y 20 heartbeats en localhost a 93,42 solicitudes/s, p95 de 65,536 ms sin errores ni saturación. [Decisión y límites](DIRECTORY.md#operación-y-capacidad).

### Cierre 04 G02

**Inventario de archivos y dependencias**

Sobre `9b7d484`, la primera candidata incluye 75 altas y 48 modificaciones, sin bajas. `git diff --check` pasó. Se revisaron CMake, la matriz SQL, el servidor y sus adaptadores, recursos Lua, servicios, launcher, herramientas, pruebas y documentación. La revisión corrigió el filtro de pruebas por módulos para incluir los pasos previos de estado. `--modules admin properties` pasó 107 órdenes con reinicios y las 11 pruebas del control de bloques pasaron en 5,68 s.

### Cierre 04 G03

**Procedencia y distribución**

Se revisaron [procedencia](../THIRD_PARTY.md) y [avisos](../THIRD_PARTY_NOTICES.md#dependencias-opcionales-del-bloque-4). El bloque incorpora código propio y dos capturas de la interfaz de VIMP. No se añadieron bibliotecas vendorizadas. Se conservan las licencias de vcpkg y las herramientas SQL opcionales usan conectores del sistema. El paquete predeterminado no incluye esos conectores. La revisión se limita a esta configuración de distribución.

### Corrección de invitaciones durante la auditoría

La primera revisión de `fba15e2` reabrió S18-20, S19-13 y S19-14. El cambio manual de destino o identidad y la selección del catálogo podían conservar un código anterior. Se vacía al cambiar IP, puerto o nombre y se comprueba el cambio de destino rápido antes de editar los campos. `vimp-launcher-connect`, `vimp-launcher-account` y `vimp-launcher-smoke` pasaron en 21,84 s. Cubren edición manual, selección en el directorio, destino rápido sin autoconexión con un código previo y una conexión privada válida.

El mismo control se extendió al acceso del launcher. Cambiar de cuenta o de directorio descarta la contraseña escrita antes de cualquier solicitud. Se verificaron dos recorridos de `vimp-launcher-account` en 12,66 s con cero sesiones creadas durante ambas ediciones y acceso normal al reintroducir la contraseña correcta.

### Cierre 04 G04

**Compilaciones de cierre**

Revisión `b6599c0`. En Windows x64 Release se reconstruyeron los objetivos con `cmake --build --preset windows-mingw --parallel 4` y se confirmó el árbol al día antes de repetir la batería. La [matriz de compilación](https://github.com/ROCLIC/VIMP/actions/runs/50902086835) comprobó también MSVC en Windows y GCC en Ubuntu. Los [contratos SQL](https://github.com/ROCLIC/VIMP/actions/runs/50902086767) compilaron las variantes de almacenamiento con clientes del sistema.

### Cierre 04 G05

**Baterías locales y remotas**

La primera pasada de Windows MinGW terminó en 303,03 s mientras se corregía el launcher. Se repitieron todas las pruebas sobre el código fijo. [Resultado de cierre](validation/block04-windows.json) de 32/32 en 326,66 s con 399 casos nativos, 65 de protocolo, 15 de almacenamiento y 319 generales, sin omisiones. Se cotejaron [Windows MSVC](https://github.com/ROCLIC/VIMP/actions/runs/50902086835/job/157124866152), [Linux](https://github.com/ROCLIC/VIMP/actions/runs/50902086835/job/157124865641) y [PostgreSQL, MariaDB y MySQL](https://github.com/ROCLIC/VIMP/actions/runs/50902086767) sobre el mismo código.

### Cierre 04 G06

**Integración y estabilidad**

Se verificaron la instalación temporal de Windows en una ruta con espacios, el arranque del cliente y dedicado, la conexión por invitación, los favoritos y el contrato del directorio contra los servicios instalados. La matriz de Linux cubrió el paquete instalado. CTest comprobó 108 órdenes de roleplay con reinicios, sustitución del conjunto, vehículos, Lua, interfaces, gestión, carga y los cuatro recorridos de launcher. En una comprobación adicional de arranque con un escritorio de Windows aislado, el punto de entrada sin opciones abrió las series firmadas 1 y 2, mantuvo la 2 ante una firma inválida y recuperó la 1 al detectar el cliente alterado. El primer intento del ensayo adicional no pudo localizar la ventana en el escritorio previsto. Se corrigió el arnés local para crearlo y comprobar el ejecutable de destino con las API de Windows.

### Cierre 04 G07

**Revisión defensiva final**

La [revisión de importaciones](validation/block04-inventory.json) cotejó 389 símbolos del launcher, 460 del cliente, 471 del dedicado, 312 del firmador y 359 de la herramienta de recursos. Sin SYS ni INF propios ni importaciones directas de lectura, escritura o creación de hilos en procesos ajenos en estos ejecutables. Se verificaron las correcciones de credenciales, la separación de tokens del directorio, el rechazo de versiones no verificables, el aislamiento de recursos y los casos generados de S18-24 a S18-27. Las tres baterías nativas de Linux se ejecutaron con sanitizadores de direcciones y comportamiento indefinido. Estos controles cubren los escenarios ensayados.

### Cierre 04 G08

**Mediciones de cierre**

[Datos de la revisión auditada](validation/block04-performance.json) y [procedimiento](VALIDATION.md#rendimiento-en-la-revisión-de-cierre). Las tres rondas de 500 sesiones en mundo vacío acumularon 600 ticks y 1.147 escrituras. La de 30 s en el mundo de demostración completó 1.008 ticks, 1.999 escrituras y 500 salidas confirmadas sin vencimientos. El catálogo se mostró antes que en la referencia de VIMP. El arranque, el coste de filtrar y la memoria residente fueron mayores. Se conserva el pico de 1,99 s observado en una de las cinco tandas HTTP.

### Cierre 04 G09

**Contratos revisados**

Se cotejaron [almacenamiento](RESOURCES.md), [recursos de referencia](../examples/roleplay/README.md), [seguridad](SECURITY.md), [panel](PANEL.md), [launcher](LAUNCHER.md), [directorio](DIRECTORY.md), [invitaciones](INVITATIONS.md), [validación](VALIDATION.md) y [avisos de distribución](../THIRD_PARTY_NOTICES.md). La serie de actualización firmada es independiente de la etiqueta de la versión del paquete. El canal automático requiere un origen y una clave pública de confianza instalados localmente.

### Cierre 04 G10

**Trazabilidad de los 126 criterios**

La [lista del bloque 4](BLOCK_04_CHECKLIST.md) contiene 29, 20, 28, 29 y 20 identificadores consecutivos de S16 a S20. Se verificó que cada criterio tiene su propio apartado de evidencia y que los 46 commits hasta el código auditado tienen autor ROCLIC. El [inventario](validation/block04-inventory.json) enumera hashes completos, títulos y archivos. `afb71a8` añade los tres informes de evidencia y el procedimiento. El acta y los estados posteriores solo modifican documentación.

### Cierre 04 G11

**Auditoría independiente**

[Dictamen y alcance de la segunda revisión](#auditoría-independiente-del-bloque-04). La comparación de Git excluyendo documentación debe coincidir con el código aprobado.

### Cierre 04 G12

**Acta de cierre**

[Acta consolidada](#acta-de-cierre-del-bloque-04). Se cotejaron la suma por secciones, los controles, la evidencia por identificador y la coincidencia del código con el SHA auditado.

## Auditoría independiente del bloque 04

**Auditoría independiente bloque 04** `APPROVED` `b6599c03fe6e78c2722e02e8b729b4230bcb97b1`

El revisor independiente cotejó en modo de solo lectura los 126 requisitos de S16 a S20 con la directiva, el código y las evidencias. Detectó en `fba15e2` que una invitación podía conservarse para otro destino. Revisó la [corrección y sus regresiones](#corrección-de-invitaciones-durante-la-auditoría) en `3794f7a` y la protección adicional al cambiar de directorio o cuenta en `b6599c0`. Aprobó esa revisión en el alcance del adaptador simulado sin otros impedimentos. Las ejecuciones de cierre se registran por separado. El ejemplo de roleplay emplea órdenes del anfitrión, los perfiles de rendimiento comparan versiones de VIMP y las pruebas de carga se hicieron en red local.


## Acta de cierre del bloque 04

21 de diciembre de 2026 · **BLOCK COMPLETED — 100% VERIFIED**

| Apartado | Requisitos originales | Verificados | Pendientes | Bloqueados |
|---|---:|---:|---:|---:|
| S16 · Base de datos y persistencia | 29 | 29 | 0 | 0 |
| S17 · Roleplay modular | 20 | 20 | 0 | 0 |
| S18 · Autoridad y seguridad | 28 | 28 | 0 | 0 |
| S19 · Launcher de Windows | 29 | 29 | 0 | 0 |
| S20 · Directorio y servicios centrales | 20 | 20 | 0 | 0 |
| **Total** | **126** | **126** | **0** | **0** |

Se completaron los 12 controles de la [lista de comprobación](BLOCK_04_CHECKLIST.md). El [dictamen independiente](#auditoría-independiente-del-bloque-04) aprobó [b6599c0](https://github.com/ROCLIC/VIMP/commit/b6599c03fe6e78c2722e02e8b729b4230bcb97b1). La comprobación final es `python scripts/check_blocks.py --close 4`. El bloque activo permanece en 4. El bloque 5 sigue sin iniciar.

Se añadieron los adaptadores SQL, las copias y la recuperación de recursos, los registros persistentes para Lua y el conjunto de roleplay sustituible. Se ampliaron la autoridad del servidor, las sanciones, la auditoría y los controles de sesión. El launcher incorporó cuentas, perfiles, filtros, destinos rápidos, ping, accesibilidad y actualizaciones firmadas con recuperación. El directorio incorpora metadatos, búsqueda paginada, descubrimiento privado, límites, caché y salud. La revisión corrigió la conservación de credenciales al cambiar de identidad o destino, el arranque de versiones inválidas y las precondiciones de los ensayos modulares.

El [inventario](validation/block04-inventory.json) enumera los 46 commits de ROCLIC desde el cierre anterior hasta el código aprobado y sus 75 archivos nuevos y 48 modificados. El [commit documental afb71a8](https://github.com/ROCLIC/VIMP/commit/afb71a81f4c971993f318c447ce3d3b3a7adf01a) añade los informes block04-inventory.json, block04-performance.json y block04-windows.json en docs/validation. Con el acta, el diferencial completo suma 78 archivos añadidos, 48 modificados y cero eliminados. Los cambios posteriores al SHA aprobado se limitan a docs. Se revisaron las [dependencias y licencias](#cierre-04-g03) sin incorporar fuentes de terceros al bloque.

Pasaron [las compilaciones y pruebas de Windows y Linux](#cierre-04-g04), [las baterías de almacenamiento y de integración](#cierre-04-g05), [la prueba instalada](#cierre-04-g06) y [los controles defensivos](#cierre-04-g07). Se repitieron [las mediciones con 500 sesiones y 500 anuncios](#cierre-04-g08). El alcance se limita a VIMP, su adaptador simulado, recursos de referencia, pruebas locales y entornos de integración aislados. Las mediciones no acreditan capacidad de producción ni integración comercial. La publicación aquí corresponde al repositorio de código y a sus evidencias.

## Entrada del bloque 03

16 de diciembre de 2026. Base publicada [6375b74](https://github.com/ROCLIC/VIMP/commit/6375b74ffa6a4dbc296b0cf76aff562a72b8e4dc).
El control `python scripts/check_blocks.py --close 2` aprobó el cierre anterior.
En Windows MinGW se compiló la base y pasaron 3/3 pruebas en 7,11 s con
`ctest --preset windows-mingw -R 'sdk-smoke|resource-profile|resource-storage'`.

| Apartado | Criterios | Base disponible y verificación necesaria |
|---|---:|---|
| S11 | 31 | SDK, análisis literal y VM de ambos lados. Probar migración y diagnósticos con recursos propios antes de evaluar bibliotecas |
| S12 | 24 | Gestor con grafo y recarga de grupo. Comprobar versiones, operaciones individuales, permisos, firma y recuperación |
| S13 | 15 | Enlaces Lua y adaptador simulado. Verificar registro tipado, estable y versionado sobre el gestor |
| S14 | 30 | Los archivos y la interfaz declarados en S11 necesitan una prueba aislada de carga. El puente, navegadores y siete demostraciones se verifican aquí |
| S15 | 18 | Sesiones y posiciones autoritativas. Verificar voz, dispositivos, códecs, aislamiento y carga conjunta con el mundo |

Se cotejaron las líneas 442 a 614 del plan por bloques y el [inventario](BLOCK_03_CHECKLIST.md).
Las capacidades previas requieren evidencia por criterio. El bloque 4 conserva su estado inicial.

### S11-01

**Inventario de contratos Lua**

Se cotejaron seis archivos con sus hashes de objeto Git en dos árboles
fijados, A `3853323` y B `18516dd`. El informe privado S11-01 conserva
rutas, revisiones y operaciones. Revisión estática, sin importar código.

| Contrato observado | A | B | Punto de entrada de VIMP en 17e17aa |
|---|---|---|---|
| Declaraciones | Metadatos evaluados y listas | Análisis literal con patrones | SDK audit sin ejecutar el manifiesto. Solo nombres locales |
| Carga | Entradas por lado y página | Compartido previo y archivos por lado | ResourceManager y resource.json, un archivo por ámbito |
| Ejecución | Temporizadores y manejadores | Inicio, parada y comandos | threads, timers y commands con cuotas por VM |
| Eventos | Registro de red y argumentos variables | Despacho asociado al emisor | net.listen y net.send con sesión decimal y valor escalar |
| Exports y estado | Resolución de funciones y estado por ámbito | Pruebas de exports, metadatos y estado | exports.call asíncrono y state por recurso autorizado |
| Interfaz | Página y archivos empaquetados | Selección de archivos de cliente | Diagnóstico manual, pendiente de prueba aislada |

[SDK](../sdk/manifest_audit.cpp) · [Contratos Lua](SCRIPTING.md).
El inventario no acredita migración completa de bibliotecas.

### S11-02

**Conversión de recursos Lua**

El [comando migrate](SDK.md#migración-local-de-recursos-lua) genera el
manifiesto nativo y la capa compartida sin ejecutar el origen. En
[verify_migration](../tests/sdk_smoke.py) clock y notice se convierten y
ejecutan en servidor y cliente con espera de 40 ms y temporizador de 60 ms.
Se comparan los archivos antes y después, se rechaza la sobrescritura y se
rechazan declaraciones dinámicas. Tres ejecuciones de vimp-sdk-smoke pasaron
con Windows MinGW.

### S11-03

**Diagnóstico de manifiestos literales**

[verify_manifest_audit y verify_manifest_diagnostics](../tests/sdk_smoke.py)
comprueban listas, paréntesis, comentarios, BOM, entradas dinámicas, claves
desconocidas, listas vacías y rutas externas. audit y migrate identifican
la línea 3 con finales de línea mixtos, devuelven 2 y no escriben archivos.
Tres ejecuciones correctas en Windows MinGW.

### S11-04

**Validación nativa en ambos contextos**

[verify_native_manifest](../tests/sdk_smoke.py) carga un recurso válido con
check y check-client y exige rechazo de once entradas inválidas por lado.
Incluye claves duplicadas y desconocidas, tipos, nombre, rutas, cupo y
tamaño de 4096 bytes. Tres repeticiones correctas con el
[esquema del SDK](../sdk/resource.schema.json) y ResourceManager.

### S11-05

**Entradas de servidor en orden**

`verify_server_entries` combina server_script y server_scripts. Tres archivos conservan orden, ámbito local, retorno temprano y acceso al mundo solo en servidor. La entrada 17 se rechaza.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-06

**Entradas de cliente aisladas**

`verify_client_entries` comprueba client_script y client_scripts en orden, sin world ni storage y sin ejecutar el recurso desde el servidor.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-07

**Módulos compartidos antes de cada lado**

`verify_shared_entries` ejecuta dos módulos compartidos antes de cada entrada con estado inicial independiente. Se corrigió la separación de sentencias al combinar la capa de compatibilidad y la primera función.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-08

**Dependencias en el destino**

`verify_dependency_order` confirma el arranque único rootlib, zlib y alpha pese al orden alfabético. migrate verifica el grafo transitivo en ambos contextos sin iniciar scripts, y rechaza ausencias y ciclos antes de escribir.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-09

**Exports declarados de cliente**

`verify_export_side` migra exports, llama double desde una dependencia y comprueba en cliente el resultado 42 para 21. En servidor la llamada se rechaza. Un número en lugar de función impide el inicio.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-10

**Exports declarados de servidor**

`verify_export_side` ejercita server_exports desde otro recurso solo en servidor. Confirma proveedor, método y resultado sin exponerlo al cliente. Rechaza valores no invocables.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-11

**Archivos declarados de recursos**

`verify_assets` comprueba lectura binaria con NUL en ambos lados, ausencia de archivos privados y rechazo de rutas externas, enlaces duros, duplicados y excesos de tamaño al migrar o iniciar.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-12

**Carga aislada de ui_page**

[Prueba de navegador](../tests/nui_preview_smoke.py) y
[pruebas del SDK](../tests/sdk_smoke.py) pasaron tres veces en 7,69 s
con Edge y Windows MinGW. El documento cargó el script declarado, confirmó
el aislamiento de localStorage y rechazó dos rutas sin permiso. Se validaron
páginas ausentes, externas e inválidas. [Uso](SDK.md#vista-previa-de-interfaz).

### S11-13

**Configuración Lua y valores predeterminados**

`verify_migrated_settings` conserva Config compartida con decimal, cadena y false, y comprueba GetConvarInt, GetConvarBool y GetConvar sin perfiles en ambos lados.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-14

**Eventos migrados en cliente y servidor**

[vimp-migrated-resource-smoke](../tests/migrated_resource_smoke.py) convierte
el recurso pier y arranca dos procesos en loopback. Un manejador local se retira
al recibir false. El servidor identifica a la sesión 1, recibe 21 y responde
42 exclusivamente al solicitante. También comprueba overrides 0, false y texto.
Tres repeticiones con el SDK pasaron en 12,67 s.

### S11-15

**Callbacks migrados por dependencia**

`verify_callbacks` migra dos recursos y comprueba exactamente tres respuestas por contexto. Devuelve 21 para siete unidades, no_result sin resultado y rejected al pedir un método ausente.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-16

**Comandos migrados por contexto**

`vimp-migrated-resource-smoke` usa el mismo comando en cliente y servidor con distintos argumentos. Comprueba origen local 0, lista y texto original con espacios dobles, además del rechazo de comandos restringidos sin autorización. Tres repeticiones en cada contexto junto con el SDK.

### S11-17

**Estado de recursos migrados**

[vimp-migrated-resource-smoke](../tests/migrated_resource_smoke.py)
comprueba GlobalState sobre la bolsa de cada recurso. El servidor publica
7 y luego 19 para la sesión suscrita. El cliente recibe una vez cada valor y
su escritura de 100 no altera la copia. Tres repeticiones con el SDK en 13,14 s.

### S11-18

**Inventario de llamadas compatibles**

`verify_analysis` confirma archivo y línea de cuatro llamadas soportadas. Ignora literales, comentarios de bloque y redefinición local de Wait. Es reconocimiento estático del nombre, sujeto a los contratos de argumentos.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-19

**Diferencias de compatibilidad por llamada**

`verify_analysis` comprueba diagnósticos PARTIAL de registro restringido, argumentos de evento y configuración. Cada hallazgo especifica la limitación del runtime.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-20

**Funciones dependientes del adaptador**

`verify_analysis` detecta dos llamadas anidadas de entidad y una invocación nativa en su línea, omitiendo el ejemplo comentado. La categoría ADAPTER exige una integración futura comprobada.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-21

**Origen de dependencias ausentes**

`verify_analysis` identifica analysis, línea 2, y las dependencias absent y options. Se distinguen la ausencia de carpeta y la de manifiesto nativo.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-22

**Cambios necesarios por recurso**

`verify_analysis` exige instrucciones CHANGE con recurso, archivo y línea para separar una función del adaptador y corregir una dependencia ausente.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-23

**Revisión de permisos y archivos**

`verify_analysis` identifica solicitudes de permisos, rutas de archivos rechazadas y llamadas privilegiadas. La migración se detiene antes de escribir ante io.open o carga dinámica. Los comentarios no disparan el aviso.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-24

**Incompatibilidades funcionales**

`verify_analysis` separa tres llamadas incompatibles de un comando parcialmente compatible, recomienda un reemplazo y bloquea la conversión incompleta.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-25

**Caso 1 de migración · consulta de roles**

Se revisó el manifiesto y una muestra estática de la revisión `9b3cddc`. El manifiesto necesita ajustar rutas, patrones, interfaz y carga del proveedor SQL. Las funciones de jugador y promesas requieren adaptador. El recurso propio roster recibe dock desde roles mediante comando y callback. El [caso propio](../tests/migration_cases.py) comprueba únicamente el contrato descrito. No se ejecutó la biblioteca externa completa.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-26

**Caso 2 de migración · registro de respuestas**

Se revisó el manifiesto y una muestra estática de la revisión `03c3fc7`. Se exceden las 16 entradas por ámbito. El proveedor externo de callbacks admite espera y argumentos múltiples, además de registro por propietario. El caso bankui verifica propietario, respuesta 125 y rechazo por método ausente. Se deben adaptar llamadas con espera, base de datos y dependencias del juego. El [caso propio](../tests/migration_cases.py) comprueba únicamente el contrato descrito. No se ejecutó la biblioteca externa completa.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-27

**Caso 3 de migración · utilidades para consumidores**

Se revisó el manifiesto y una muestra estática de la revisión `7c49627`. El manifiesto pertenece al paquete 3.43.2 con SHA-256 verificado. La carga dinámica y debug exigen sustitución. El consumidor consulta pertenencia y recibe true y false por la vía de dependencias, conservando el estado ok. El [caso propio](../tests/migration_cases.py) comprueba únicamente el contrato descrito. No se ejecutó la biblioteca externa completa.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-28

**Caso 4 de migración · consumo de inventario**

Se revisó el manifiesto y una muestra estática de la revisión `770e5b1`. El módulo de servidor ocupa 84.141 bytes y excede el máximo de 65.536. Se debe dividir y adaptar UI, patrones, SQL y dependencias. La tienda propia retira dos unidades, rechaza una retirada excesiva y aún puede consumir la unidad restante. Faltan metadatos complejos y transacciones externas para una migración integral. El [caso propio](../tests/migration_cases.py) comprueba únicamente el contrato descrito. No se ejecutó la biblioteca externa completa.
Tres repeticiones correctas de [vimp-sdk-smoke](../tests/sdk_smoke.py) en Windows MinGW.

### S11-29

**Caso 5 de migración · acceso a datos**

Revisión `29dd142` y manifiesto del paquete 2.15.0 con SHA-256 verificado.
La API usa consultas parametrizadas, promesas y un proceso JavaScript.
Un alias local de Await ilustra el límite del análisis léxico. La capa
de almacenamiento de VIMP sirve para valores escalares aislados. El dialecto
SQL externo y las transacciones multioperación requieren un proveedor propio.
[vimp-migrated-resource-smoke](../tests/migrated_resource_smoke.py) almacenó y
recuperó 125 en un recurso convertido. [Prueba del almacén](../tests/resource_storage_smoke.py)
verificó persistencia, aislamiento y contención. Tres repeticiones en 15,57 s.

### S11-30

**Criterio de compatibilidad por caso**

Las tres entradas de [la matriz](SDK.md#matriz-de-viabilidad-de-migración)
pasaron en 6,50 s. Las cinco filas distinguen adaptaciones de VIMP de la
ejecución del paquete íntegro. Ninguna se declara compatible por completo.
Cada cambio futuro de esa clasificación exige identificar la revisión
y comprobar el paquete real, sus dependencias, fallos y reinicio.

### S11-31

**Medición de esfuerzo de migración**

En el [banco de migración](BENCHMARK_RESULTS.md#s11-31--esfuerzo-de-migración)
se redujeron de 12 a 4 los pasos de preparación de cuatro recursos y de 10 a 0
las líneas de Lua modificadas por el autor. Las dos rutas pasaron los mismos
controles de comportamiento en las 40 ejecuciones. Se distingue tiempo de
máquina y trabajo de adaptación.

### S12-01

**Descubrimiento automático**

`DiscoversAllDirectResourcesInStableOrder` pasó cinco veces. Ignora archivos sueltos y carpetas anidadas, incorpora una carpeta nueva en la siguiente exploración y mantiene orden estable.
[Pruebas del gestor](../tests/resource_tests.cpp) en Windows MinGW.

### S12-02

**Validación antes del inicio**

`ValidatesAllDiscoveredManifestsBeforeStartingAnyVm` pasó cinco veces con clave duplicada, nombre incorrecto, ruta externa y tipo de dependencias erróneo. Ninguna VM arrancó antes de corregir el último manifiesto.
[Pruebas del gestor](../tests/resource_tests.cpp) en Windows MinGW.

### S12-03

**Resolución del grafo de recursos**

`RejectsCyclesAndRollsBackAFailedStart`, `StartsOnlySelectedResourcesAndTheirTransitiveDependencies` y `RejectsAnIncompleteOrOversizedSelectionBeforeStartingAnyScript` pasaron cinco veces. Se comprueban ciclos, faltantes, selección transitiva y límite del grafo.
[Pruebas del gestor](../tests/resource_tests.cpp) en Windows MinGW.

### S12-04

**Restricciones de versión**

`ResolvesVersionConstraintsBeforeActivation` pasó cinco veces con versiones exactas, mínimas, compatibles y conflictos entre consumidores. Comprobó el diagnóstico de versión ausente e incompatible y el rechazo de formatos inválidos.
[Pruebas del gestor](../tests/resource_tests.cpp) en Windows MinGW.

### S12-05

**Inicio ordenado**

`StartsInDependencyOrderAndUnloadsOwnedObjects` y `StartsOnlySelectedResourcesAndTheirTransitiveDependencies` pasaron cinco veces cada una. Se verificaron el orden de creación de objetos y la selección transitiva.
[Pruebas del gestor](../tests/resource_tests.cpp) en Windows MinGW.

### S12-06

**Activación y registros**

Cinco pasadas de `SharedModulePrecedesEachSideAndStartWithIndependentState`, `LiveReloadSwapsSubscriptionsAndRollsBackFailedStart` y `CommandsInvokeDependencyExportsInLaterTicks` comprobaron el inicio, las suscripciones y la invocación mediante comandos.
[Pruebas del gestor](../tests/resource_tests.cpp) en Windows MinGW.

### S12-07

**Parada individual**

`StopsOneBranchAndDiscardsItsPendingWork` pasó cinco veces. El gestor retiró tres objetos, dejó a cero los bytes Lua de cada recurso detenido, rechazó eventos y descartó trabajo pendiente. La rama independiente siguió operativa.
[Pruebas del gestor](../tests/resource_tests.cpp) en Windows MinGW.

### S12-08

**Reinicio individual**

`RestartsOnlyLiveBranchAndFiltersLateResultsByInstance` y `IgnoresPendingStorageResultAfterResourceRestart` pasaron cinco veces. Se comprobó el reinicio desde la copia activa, la conservación de la rama independiente, el filtrado de resultados antiguos y la reactivación en orden después de una parada.
[Pruebas del gestor](../tests/resource_tests.cpp) en Windows MinGW.

### S12-09

**Recarga de una rama**

`ReloadsOneBranchWithoutLeakingFailedStartOrOldSubscriptions` pasó junto con las otras 22 pruebas del gestor en cinco repeticiones. Se comprobó reversión tras un fallo de inicio, bloqueo de un cambio de grafo y sustitución de la suscripción de red sin reiniciar el vecino.
[Pruebas del gestor](../tests/resource_tests.cpp) en Windows MinGW.

### S12-10

**Instalación en carpeta nueva**

Se abrió el conjunto instalado con `check` y `check-client`. La instalación excluyó archivos privados, conservó el conjunto anterior y rechazó duplicados, destinos existentes y dependencias ausentes.
Tres pasadas de `vimp-sdk-smoke` en Windows MinGW con [casos de paquetes](../tests/package_cases.py).

### S12-11

**Actualización y versión activa**

`check` informó de lib@1.2.0 en la carpeta nueva y lib@1.0.0 en la original. Se rechazaron una versión idéntica y la incompatible 2.0.0. El manifiesto del dependiente se conservó byte por byte.
Tres pasadas de `vimp-sdk-smoke` en Windows MinGW con [casos de paquetes](../tests/package_cases.py).

### S12-12

**Desinstalación sin pérdida de archivos**

Se bloqueó retirar una biblioteca en uso y un nombre ausente. Al retirar el consumidor, la biblioteca siguió activa y los archivos originales quedaron intactos. También se comprobó la retirada del último paquete.
Tres pasadas de `vimp-sdk-smoke` en Windows MinGW con [casos de paquetes](../tests/package_cases.py).

### S12-13

**Validación de contenido antes de iniciar**

`PreflightsEverySelectedScriptBeforeAnySideEffect` pasó cinco veces con Lua malformado, binario y compartido inválido. Se conservó `std::runtime_error` para errores de compilación. Tres pasadas de `vimp-sdk-smoke` rechazaron también el paquete con cliente inválido.
[Pruebas del gestor](../tests/resource_tests.cpp) en Windows MinGW.

### S12-14

**Estado y tareas aislados**

Cinco pasadas de `IsolatesGlobalsAndTimersBetweenSiblingResources`, `SharedModulePrecedesEachSideAndStartWithIndependentState` y `SuspendedTaskCancellationIsLocalAndCannotCancelRunningSelf` comprobaron globales, temporizadores, lados y cancelación independientes.
[Pruebas del gestor](../tests/resource_tests.cpp) en Windows MinGW.

### S12-15

**Ajustes y valores predeterminados**

Cinco pasadas de `ExposesOnlyTheSettingsOfTheRunningResource`, `ReadsTypedSettingsAndRunsCancellableOneShotTimers` y `KeepsTypedSettingsScopedToEachResource` verificaron tipos y aislamiento. La altura configurada fue 7 para alpha y el valor predeterminado del script fue −2 para beta.
[Pruebas del gestor](../tests/resource_tests.cpp) en Windows MinGW.

### S12-16

**Permisos efectivos por contexto**

`IntersectsResourcePermissionsWithHostAndSide` y `EnforcesOwnershipAndProvidesNoFileOrProcessAPIs` pasaron cinco veces. Se rechazaron permisos de servidor en cliente, duplicados y nombres desconocidos. La política del anfitrión bloqueó el acceso al mundo y el manifiesto deshabilitó red y archivos.
[Pruebas del gestor](../tests/resource_tests.cpp) en Windows MinGW.

### S12-17

**Presupuesto de CPU**

Cinco repeticiones de `StopsAnInfiniteTickAndRemovesItsObjects`, `CooperativeWatchdogInterruptsRunawayTaskAfterYield`, `ResetsBudgetBetweenTicksAndRejectsOversizedFiniteWork` y `StopsDependentsOnTickFailureAndKeepsIndependentResources` comprobaron bucles, reanudación y aislamiento. El presupuesto se basa en instrucciones y tiempo de pared.
[Pruebas del gestor](../tests/resource_tests.cpp) en Windows MinGW.

### S12-18

**Memoria por máquina Lua**

`HeapExhaustionReleasesMemoryAndAllowsRestart` y `RejectsBytecodeMalformedScriptsAndMemoryExhaustion` pasaron cinco veces. Se observó un pico superior a 512 KiB y limitado a 2 MiB, liberación a cero y posterior reinicio. La cuota cubre el asignador de Lua.
[Pruebas del gestor](../tests/resource_tests.cpp) en Windows MinGW.

### S12-19

**Persistencia del error**

`KeepsFailureVisibleAfterTheFailingTick` y `DiagnosticsIdentifyResourceSourceAndLineWithoutStoppingNeighbor` pasaron cinco veces. Las métricas conservaron el fallo tras el tick, diferenciaron al dependiente detenido y mostraron al vecino activo.
[Pruebas del gestor](../tests/resource_tests.cpp) en Windows MinGW.

### S12-20

**Recuperación explícita**

`RecoversAfterQuotaFailureOnlyWhenExplicitlyReloaded` pasó cinco veces. Tras agotar memoria el recurso quedó desactivado. Una corrección fallida conservó el diagnóstico y la válida recuperó las suscripciones sin reiniciar al vecino.
[Pruebas del gestor](../tests/resource_tests.cpp) en Windows MinGW.

### S12-21

**Diagnóstico operativo**

Se comprobó en el JSON de `profile` el nombre de la dependencia, la versión y el estado activo. Para el bucle infinito, `failure` coincidió con el error del watchdog y el vecino conservó su estado sano. [Guía](RESOURCES.md#permisos-y-diagnóstico).
Tres pasadas de `vimp-sdk-smoke` en Windows MinGW con [casos de paquetes](../tests/package_cases.py).

### S12-22

**Firma e integridad de paquetes**

La firma Ed25519 cubre rutas y contenidos declarados, incluido el manifiesto. Se validaron instalación y actualización correctas y se rechazaron la falta de firma, una clave incorrecta, cambios en manifiesto, Lua o datos y una actualización alterada. Se comprueban también el conjunto anterior y la copia escrita.
Tres pasadas de `vimp-sdk-smoke` en Windows MinGW con [casos de paquetes](../tests/package_cases.py).

### S12-23

**Fallo inyectado en el dedicado**

`vimp-resource-failure-smoke` pasó tres veces en Windows MinGW. Un recurso entró en bucle infinito. Se desactivó tras un tick y liberó su memoria Lua. Los dos recursos sanos siguieron sumando ticks y un cliente completó la sesión con eventos y desconexión limpia. [Prueba de integración](../tests/resource_profile_smoke.py).

### S12-24

**Matriz de fallos y recuperación**

[Matriz reproducible](RESOURCES.md#matriz-de-fallos-y-recuperación). En Windows MinGW pasaron los 24 casos de CTest en 160,97 s. La ejecución con salida parcial no cuenta como evidencia. Los 56 casos de ResourceTest y ScriptRuntime pasaron 50 rondas completas con código cero. La prueba de retirada de manejadores pasó también 1000 veces aislada.

### S13-01

**Registro modular**

`ExtendsCoreWithoutChangingExistingModules` pasó cinco veces. Añadió un módulo externo al núcleo, lo invocó y comprobó que el registro rechaza duplicados.
[Pruebas del registro](../tests/native_tests.cpp) en Windows MinGW.

### S13-02

**Identificadores explícitos**

`StableIdsSurviveModuleOrderAndImplementationChanges` pasó cinco veces. Se invirtió el registro, se añadió una función y se cambió otra implementación conservando las correspondencias. Se rechazó la reutilización del identificador 1.
[Pruebas del registro](../tests/native_tests.cpp) en Windows MinGW.

### S13-03

**Validación previa de argumentos**

`ValidatesEveryArgumentBeforeDispatch` pasó cinco veces. Hubo cero llamadas con cantidad incorrecta, tipos cruzados, infinito o texto de 129 bytes. La entrada válida de 128 bytes se admitió una vez.
[Pruebas del registro](../tests/native_tests.cpp) en Windows MinGW.

### S13-04

**Validación del retorno**

`RejectsInvalidReturns` pasó cinco veces. El registro rechazó una respuesta numérica declarada como lógica, un NaN y una cadena de 129 bytes.
[Pruebas del registro](../tests/native_tests.cpp) en Windows MinGW.

### S13-05

**Tipos del contrato**

`ExposesCheckedContractTypes` pasó cinco veces con los tipos `flag`, `number` y `text`. Se rechazó un tipo desconocido. La función de longitud 2D recibió 3 y 4 y devolvió 5.
[Pruebas del registro](../tests/native_tests.cpp) en Windows MinGW.

### S13-06

**Catálogo reproducible**

`vimp-resource natives` obtiene directamente de `catalog()` los contratos JSON ordenados por identificador. Tres pasadas de [vimp-sdk-smoke](../tests/sdk_smoke.py) compararon dos emisiones byte por byte y comprobaron los nombres, argumentos y retornos.

### S13-07

**Versión y cambio de contrato**

`ReportsChangesAndRejectsUnversionedContracts` pasó cinco veces. Tres pasadas del SDK leyeron versión 1.1 y `finite_result` para la longitud 2D, con retorno finito exigido.
[Pruebas del registro](../tests/native_tests.cpp) en Windows MinGW.

### S13-08

**Permiso de invocación**

`DeniesPrivilegedCallsBeforeExecution` pasó cinco veces. Un contrato protegido no ejecutó el manejador sin el permiso de mundo. Con permiso la llamada se completó una vez.
[Pruebas del registro](../tests/native_tests.cpp) en Windows MinGW.

### S13-09

**Errores de invocación contenidos**

`ReportsBoundedFailuresAndKeepsServing` pasó cinco veces con identificador desconocido, argumentos inválidos y excepción del manejador. El resultado incluyó el identificador y un código estable sin detalles internos. La siguiente llamada válida funcionó.
[Pruebas del registro](../tests/native_tests.cpp) en Windows MinGW.

### S13-10

**Compatibilidad del contrato**

`RequiresSameMajorAndSufficientMinorVersion` pasó cinco veces. El contrato 1.1 aceptó 1.0 y 1.1, y devolvió `incompatible_version` para 0.0, 1.2 y 2.0.
[Pruebas del registro](../tests/native_tests.cpp) en Windows MinGW.

### S13-11

**Contextos autorizados**

`ChecksSideEvenForPrivilegedCallers` pasó cinco veces. Se invocó una operación local en cliente y una de mundo en servidor. Las llamadas cruzadas devolvieron `wrong_context` incluso con el permiso solicitado.
[Pruebas del registro](../tests/native_tests.cpp) en Windows MinGW.

### S13-12

**Invocación desde Lua**

Cinco pasadas de [InvokesVersionedNativesWithEffectiveLuaAccess](../tests/resource_tests.cpp) comprobaron cálculos, errores, acceso a objetos propios, permisos por contexto e invocación en coroutine. [Contrato](SDK.md#llamadas-desde-lua).

### S13-13

**Interfaz alternativa JSON**

Tres pasadas del [SDK](../tests/sdk_smoke.py) invocaron `native-json` desde Python sin abrir Lua. Se verificaron los mismos resultados y errores que con el registro C++, límites de cabecera, profundidad y longitud. El núcleo no incluye cabeceras de Lua.

### S13-14

**Separación por procedencia**

`SeparatesCoreFromAdapterContracts` pasó cinco veces. El cálculo del núcleo funciona sin adaptador y la consulta de objetos requiere una implementación del anfitrión. [Matriz](ADAPTER.md#procedencia-del-registro-nativo).
[Pruebas del registro](../tests/native_tests.cpp) en Windows MinGW.

### S13-15

**Procedencia comprobable**

`RejectsUnverifiedOriginsAndUnrestrictedAdapters` pasó cinco veces. Tres pasadas del SDK compararon la lista cerrada de IDs, nombres, permisos, lados, orígenes y campos publicados con la [matriz aprobada](ADAPTER.md#procedencia-del-registro-nativo). No hay referencias internas del videojuego en el catálogo.
[Pruebas del registro](../tests/native_tests.cpp) en Windows MinGW.

### S14-01

**Renderizado HTML**

Tres pasadas de [vimp-nui-preview-smoke](../tests/nui_preview_smoke.py) en Edge sin ventana cargaron la interfaz declarada y comprobaron texto y ancho renderizado positivo de un botón en el contexto aislado.

### S14-02

**Estilos calculados**

Tres pasadas de [vimp-nui-preview-smoke](../tests/nui_preview_smoke.py) cargaron CSS externo declarado y comprobaron con `getComputedStyle` el ancho de 180 px y el color RGB 12, 42, 64.

### S14-03

**Interacción JavaScript**

Tres pasadas de [vimp-nui-preview-smoke](../tests/nui_preview_smoke.py) comprobaron el cambio de texto provocado por `button.click()` en el navegador. El mismo caso confirmó que el almacenamiento local estaba bloqueado.

### S14-04

**Compilación TypeScript y ejecución**

[nui_types_smoke.py](../tests/nui_types_smoke.py) compiló el contador TypeScript 5.9.3 en modo estricto con `noEmitOnError` y lo ejecutó como archivo declarado en Edge. Dos clics llevaron el contador de 0 a 2.

### S14-05

**React opcional**

[vimp-nui-types-smoke](../tests/nui_types_smoke.py) pasó tres veces. Cada ronda compiló y renderizó por separado una variante sin bibliotecas de interfaz y otra con React 18.3.1. Ambas mostraron VIMP · 2 después de dos clics.

### S14-06

**Puente NUI con Lua del cliente**

[DeliversUiOnlyToItsClientOwner](../tests/resource_tests.cpp) pasó cinco veces con dos recursos. [nui_bridge_smoke.py](../tests/nui_bridge_smoke.py) abrió un cliente Lua en el host del SDK y verificó desde el navegador la respuesta `dock/badge`. El destinatario se fija al abrir la sesión.

### S14-07

**Orden y tipos del puente**

Tres pasadas de [nui_bridge_smoke.py](../tests/nui_bridge_smoke.py) lanzaron cuatro solicitudes concurrentes. Se comprobó por respuesta el ID, destinatario, tipo, valor y orden de dos mensajes devueltos desde Lua.

### S14-08

**Resultados y fallos de callbacks**

Tres pasadas de [nui_bridge_smoke.py](../tests/nui_bridge_smoke.py) verificaron `topic_denied`, `no_result` y `callback_failed`. El mensaje pendiente del callback fallido se descartó y el siguiente callback devolvió el valor esperado.

### S14-09

**Transferencia y devolución del foco**

Tres pasadas de [nui_bridge_smoke.py](../tests/nui_bridge_smoke.py) comprobaron `document.activeElement` al pasar del menú a dos ventanas y volver en orden inverso. La ventana secundaria inactiva quedó marcada como inerte.

### S14-10

**Apertura y actualización de ventanas**

Tres pasadas de [nui_bridge_smoke.py](../tests/nui_bridge_smoke.py) comprobaron visibilidad, actualización literal de texto sin interpretar etiquetas, cierre y rechazo de actualizaciones en una ventana cerrada.

### S14-11

**Ciclo de vida de la interfaz**

Cinco pasadas de `DeliversUiOnlyToItsClientOwner` comprobaron suspensión, reanudación y parada en el gestor sin bloquear al vecino. Tres pasadas de [nui_bridge_smoke.py](../tests/nui_bridge_smoke.py) comprobaron suspensión visual, restauración y liberación de ventanas.

### S14-12

**Rutas de archivos declarados**

Tres pasadas de [vimp-nui-preview-smoke](../tests/nui_preview_smoke.py) sirvieron HTML, CSS y JavaScript desde el conjunto inspeccionado. Los intentos de leer un archivo privado o atravesar directorios hacia Lua recibieron 404.

### S14-13

**Aislamiento entre interfaces**

Tres pasadas de [nui_bridge_smoke.py](../tests/nui_bridge_smoke.py) iniciaron dos anfitriones simultáneos. Se comprobaron orígenes distintos, rechazo de rutas cruzadas y contadores Lua independientes con sus propios mensajes y destinatarios.

### Seguimiento de cierre de Lua

El trabajo Windows 153260420622 de la revisión 99879cb registró un estado de salida anómalo del dedicado tras el anuncio de parada limpia. En la revisión posterior 7a8990c la CI pasó. Al revisar la vida de las referencias se corrigió la declaración de los manejadores para destruirlos antes de su VM. No hay un volcado que confirme que este defecto explique por completo la salida remota. La prueba registra ahora el código exacto en caso de fallo. En Windows MinGW pasaron diez rondas de los 59 casos de recursos y scripts con 50 ciclos normales y fallidos por ronda. La migración con servidor y cliente y el puente NUI pasaron cinco veces cada uno.

### S14-14

**Origen y navegación del puente**

Tres pasadas de [nui_bridge_smoke.py](../tests/nui_bridge_smoke.py) rechazaron un Host ajeno, la navegación a un script, una ruta de otra sesión, tres orígenes no permitidos y un mensaje fuera de secuencia. El acceso local combina una ruta aleatoria por sesión y origen opaco de la página aislada. El puente comprueba la URL del documento superior.

### S14-15

**Permisos de interfaz**

Tres pasadas de [vimp-nui-bridge-smoke](../tests/nui_bridge_smoke.py) rechazaron un tema registrado en Lua pero excluido de `uiTopics`, uno declarado sin registro y un intento de operación de mundo. Los temas con ambos permisos siguieron disponibles.

### S14-16

**Inspección y prueba del SDK**

Tres pasadas de [nui_bridge_smoke.py](../tests/nui_bridge_smoke.py) invocaron `--inspect`, cotejaron la página de entrada, archivos y tamaño y ejecutaron `--bridge --test` en un perfil temporal del navegador.

### S14-17

**Traza de diagnóstico**

Tres pasadas de [nui_bridge_smoke.py](../tests/nui_bridge_smoke.py) revisaron once intercambios. La llamada 8 provocó un fallo de Lua, identificado por `callback_failed` sin emisiones. La 11 se completó correctamente. No se registró el dato de carga `cargo`.

### S14-18

**Recarga con reversión y nueva sesión**

Tres pasadas de [nui_bridge_smoke.py](../tests/nui_bridge_smoke.py) rechazaron Lua inválido sin perder la página ni el contador activo. Una recarga válida renovó origen, ruta, HTML y Lua, reinició la secuencia y rechazó la ruta anterior.

### S14-19

**Comparativa de ejecución NUI**

[Doce ejecuciones](validation/s14-windows.json) del mismo anfitrión WinForms oculto en Windows 10 Pro x64. Seis por motor alternando orden con perfiles nuevos. Medianas de arranque y 500 actualizaciones DOM con cálculo de diseño en siete paneles y 84 filas. CEF 158 obtuvo 3870,45 ms y 279,5 ms. WebView2 159 obtuvo 5094,94 ms y 214,5 ms. La medición excluye FPS y composición visible. [Procedimiento](../tests/nui_bench/measure.py).

### S14-20

**Plataformas y API de interfaz**

Las [12 muestras](validation/s14-windows.json) confirmaron en ambos motores CSS Grid, Web Audio, WebSocket, fetch, Worker, foco, MessageChannel y Canvas 2D. Es una detección de disponibilidad, con uso efectivo de DOM, estilo y fetch. El anfitrión WinForms se probó en Windows x64. [WebView2](https://learn.microsoft.com/en-us/microsoft-edge/webview2/) cubre Windows. El [proyecto CEF](https://github.com/chromiumembedded/cef/blob/master/CMakeLists.txt.in) contempla además Linux y macOS, que necesitarían otro anfitrión.

### S14-21

**Memoria privada de las interfaces**

En la misma [carga](validation/s14-windows.json) se sumaron los bytes privados del anfitrión y sus procesos hijos desde el inicio de la interfaz hasta completar los lotes. Mediana de las seis medianas por ejecución y mediana de máximos observados en MiB. CEF 403,72 y 426,24. WebView2 265,85 y 286,84. Son muestras de proceso, no incluyen toda la memoria gráfica.

### S14-22

**Licencias de anfitriones NUI**

Se cotejaron los archivos de licencia de los cuatro paquetes fijados en el preparador con las fuentes de los proyectos y los modelos de distribución del runtime. [Condiciones y límites](NUI_BENCH.md#compatibilidad-y-distribución).

### S14-23

**Terminal independiente**

El anfitrión abrió [la terminal](../examples/nui/terminal) en el navegador sin iniciar el juego. La vista inicial comprobó por el puente el estado de la sesión local. Tres pasadas del [escenario de la terminal](../tests/nui_demo_smoke.py) en Windows con navegador y Lua.

### S14-24

**Inventario con límites**

La interfaz presentó dos unidades, consumió dos a través de Lua, rechazó una tercera y repuso una. Se cotejó cada respuesta con el texto visible. Tres pasadas del [escenario de la terminal](../tests/nui_demo_smoke.py) en Windows con navegador y Lua.

### S14-25

**Indicadores del recorrido**

Se observaron 0, 12 y 24 km/h y la vuelta a 0 en un recorrido simulado. El escenario automático avanza manualmente los mismos pasos que el intervalo de 1,2 s de la vista interactiva. Tres pasadas del [escenario de la terminal](../tests/nui_demo_smoke.py) en Windows con navegador y Lua.

### S14-26

**Teléfono simulado**

Se comprobaron la agenda, el inicio y cierre de una llamada local y la confirmación de turno. Es un flujo de interfaz sin llamadas externas ni transporte de voz. Tres pasadas del [escenario de la terminal](../tests/nui_demo_smoke.py) en Windows con navegador y Lua.

### S14-27

**Menú de moderación**

El rol de moderación de la simulación resolvió un aviso y recibió una denegación al intentar reiniciar la cola. El recuento se mantuvo tras el rechazo. El ejemplo no administra el servidor real. Tres pasadas del [escenario de la terminal](../tests/nui_demo_smoke.py) en Windows con navegador y Lua.

### S14-28

**Selección de personajes**

Se cotejó la lista de dos personajes, el cambio de selección en ambos sentidos y el rechazo de un personaje inexistente. Tres pasadas del [escenario de la terminal](../tests/nui_demo_smoke.py) en Windows con navegador y Lua.

### S14-29

**Garaje del personaje activo**

La interfaz retiró y guardó el vehículo simulado del personaje activo. Lua decide el propietario desde la selección y rechazó una operación ajena sin alterar el estado. Tres pasadas del [escenario de la terminal](../tests/nui_demo_smoke.py) en Windows con navegador y Lua.

### S14-30

**Banco de prueba**

El ingreso simulado transfirió 50 de efectivo a saldo, el siguiente fue rechazado por falta de efectivo y la retirada devolvió ambos valores al estado inicial. Las cuatro pruebas NUI pasaron tres rondas tras el ajuste de vida de archivos Lua. Tres pasadas del [escenario de la terminal](../tests/nui_demo_smoke.py) en Windows con navegador y Lua.

### S15-01

**Audio de proximidad**

Cinco pasadas de [VoiceFollowsAuthoritativeProximityAcrossRadius](../tests/network_tests.cpp) en Windows con dos clientes locales verificaron el contenido PCM de prueba a cinco unidades, silencio al superar el radio en tres dimensiones y reentrada con la secuencia 3.

### S15-02

**Miembros del canal privado**

Cinco pasadas de [VoicePrivateMembershipControlsBothDirections](../tests/network_tests.cpp) con tres clientes verificaron entrega al miembro, ausencia de escucha del tercero, bloqueo de su transmisión y retirada de acceso por servidor.

### S15-03

**Sintonía de radio**

Cinco pasadas de [VoiceRadioSelectionIsIndependentOfPrivateNumbers](../tests/network_tests.cpp) verificaron dos frecuencias fuera del radio de proximidad y el aislamiento respecto a un canal privado con el mismo número.

### S15-04

**Pulsar para hablar**

Cinco pasadas de las [tres pruebas de voz](../tests/network_tests.cpp). Se comprobó apagado inicial, pulsación ignorada en apagado, espera tras habilitar, transmisión al pulsar y bloqueo tras soltar o apagar.

### S15-05

**Silencio local y por participante**

Cinco pasadas de [VoiceFollowsAuthoritativeProximityAcrossRadius](../tests/network_tests.cpp). El silencio local impidió enviar. El receptor silenció la secuencia 4 y volvió a escuchar la 5 tras reactivar al participante.

### S15-06

**Volumen por participante**

Cinco pasadas de [VoiceMixer.GainIsScopedAndSaturates y la prueba de proximidad](../tests/network_tests.cpp). Ganancia 0,5 produjo −1050 y 950 en recepción. A 2,0 se saturaron los extremos de 16 bits sin alterar al otro participante. Se rechazaron valores negativos e infinitos.

### S15-07

**Entrada de audio seleccionada**

`--voice-list 1` enumeró una entrada en Windows. [CapturesFromSelectedVirtualInput](../tests/voice_tests.cpp) pasó cinco veces comprobando ID abierto, transferencia, índice inválido y cierre en el backend virtual de miniaudio. No se capturó audio físico. La captura real requiere `--interactive walk --voice-input índice` y la orden T tras negociar voz.

### S15-08

**Salida de audio seleccionada**

La enumeración combinada devolvió cuatro dispositivos en Windows. [PlaysOnlyThroughSelectedVirtualOutput](../tests/voice_tests.cpp) pasó cinco veces. La salida elegida consumió 80 muestras, la otra cero y el cierre bloqueó nuevos envíos. Se verificó el ID abierto con el controlador virtual, sin reproducción en altavoces físicos.

### S15-09

**Compresión y calidad de audio**

[Banco de voz](../tests/audio_bench.cpp) con 1031 tramas de voz sintetizada y [resultados](validation/s15-codec.csv) para cinco tasas. Se midieron bits de audio y de trama, SNR compensada por 52 muestras y tiempo medio de codificación más decodificación. Cinco pasadas de `VoiceCodec.CompressesAndDecodesBoundedAudio` validaron el paquete.

### S15-10

**Latencia local de extremo a extremo**

[VoiceCaptureThroughPlaybackMeetsLocalBudget](../tests/network_tests.cpp) pasó cinco veces con 50 tramas por ronda. Antes de añadir el búfer de variación, p95 en ms de 26,87, 30,90, 29,79, 25,96 y 27,43 frente al presupuesto local de 120. Se mide desde el inicio estimado del periodo de captura virtual, con audio generado, codificación, dos trayectos de red local, servidor, decodificación y consumo por la salida virtual. No mide Internet ni latencia acústica.

### S15-11

**Reproducción con retardo variable**

[VoicePlayout.SmoothsVariableArrivalAndRejectsLateFrames](../tests/voice_tests.cpp) verificó entregas desordenadas, duplicados y mensajes tardíos con 20, 40 y 100 ms de búfer. Con 30 ms por defecto, cinco rondas de extremo a extremo dieron p95 de 62,22, 61,15, 70,52, 59,58 y 59,85 ms bajo el presupuesto local de 120 ms.

### S15-12

**Continuidad tras pérdida**

[VoicePlayout.ConcealsMissingOpusAndResumesWithoutInventingFutureAudio](../tests/voice_tests.cpp) pasó cinco veces. Al perder 3 y 4 se cubrieron dos huecos, se recuperó señal en 5 y 6, se detuvo la salida sin datos y se reanudó una ráfaga posterior sin fabricar decenas de tramas.

### S15-13

**Permisos de voz**

`NetworkTest.VoiceRightsAreIndependentAndRevocable` pasó cinco veces en Windows con dos clientes. Comprueba administración denegada por defecto, concesión y revocación, canal inválido, bloqueo de emisión y escucha por separado en proximidad y radio, y recuperación sin reconexión. La API de administración pertenece al anfitrión.

### S15-14

**Cuotas y moderación**

`NetworkTest.VoiceQuotaContainsBurstsAndRecovers` comprobó un canal ajeno seguido de 160 envíos con voz revocada. Hubo 110 rechazos antes del límite, descartes por cuota, cero reenvíos y respuestas de control. La misma sesión volvió a transmitir tras renovar la ventana y recuperar permiso. Pasaron cinco rondas de 12 pruebas de voz en Windows. [Contrato](PROTOCOL.md).

### S15-15

**Comparación con PCM y licencia**

[Elección del códec](PROTOCOL.md#elección-del-códec) coteja PCM lineal y cinco objetivos de Opus con los resultados del banco y el aviso instalado. Se conserva el objetivo de 24 kbit/s. La comparación excluye cabeceras del transporte de red.

### S15-16

**Prototipo aislado de túnel**

Cinco rondas de [evaluación del servicio](PROTOCOL.md#evaluación-de-servicio-de-voz-separado) con el esquema oficial, protoc y un tono de 10 ms generado por `vimp-audio-bench --probe-frame`. Ambas direcciones conservaron la trama y se rechazó una longitud de 257 bytes. Alcance limitado al formato sobre loopback.

### S15-17

**Decisiones de audio**

La auditoría privada contrastó cinco módulos de captura, salida, gestión de canal, túnel y cliente. [Decisiones y límites](PROTOCOL.md#decisiones-de-audio). Se corrigió la serialización de voces simultáneas en el dispositivo. `VoiceMixer.CombinesTalkersBeforeClipping` verifica tres emisores y saturación en ambos extremos. Cinco rondas de 13 pruebas de voz pasaron con el cliente recompilado.

### S15-18

**Sincronización concurrente**

`vimp-tests --gtest_filter=*VoiceLoadPreserves* --gtest_repeat=5` pasó en Windows. En las diez fases llegaron 40 mundos en dos segundos. P95 entre mundos en ms, silencio 50,086 / 50,069 / 50,073 / 50,076 / 50,071 y audio 50,080 / 50,068 / 50,072 / 50,128 / 50,074. P95 de `Server::poll` entre 0,0156 y 0,0182 ms en silencio y entre 0,0569 y 0,0748 con voz. Por ronda activa hubo 6.160 reenvíos encolados, 1.040 omitidos y 148 mezclas audibles por encima de cero. [Presupuesto y alcance](PROTOCOL.md#presupuesto-concurrente-local).

### Cierre 03 G02

**Inventario de cierre**

[Cambios entre el cierre anterior y f6a1cc5](https://github.com/ROCLIC/VIMP/compare/6375b74...f6a1cc5). Se revisaron 48 altas y 39 modificaciones, sin archivos eliminados. El conjunto comprende el SDK y los recursos, Lua y nativos, interfaz de prueba, cliente y servidor, protocolo, audio, CI, pruebas y documentación. `git diff --check 6375b74 f6a1cc5` limpio. 171 fuentes con marcas verificadas. Las nuevas dependencias de ejecución son miniaudio y Opus. El banco gráfico y las herramientas web son opcionales.

### Cierre 03 G03

**Procedencia y avisos**

Los textos instalados de miniaudio y Opus coinciden con [los avisos](../THIRD_PARTY_NOTICES.md). Se conservan los avisos al empaquetar en Linux. React y React DOM 18.3.1 indican MIT y TypeScript 5.9.3 Apache-2.0 en sus manifiestos de desarrollo. Los paquetes del [banco de interfaz](NUI_BENCH.md) se verifican por SHA-256 y se mantienen fuera del árbol, al igual que el esquema del túnel y las auditorías de referencia. No se incorporaron sus binarios ni fuentes. El proyecto sigue sin licencia general declarada.

### Cierre 03 G04

**Compilaciones de cierre**

Código `f6a1cc556c2b137ca41aba62535c82b892a33927`. `cmake --build --preset windows-mingw --parallel 4` completó los objetivos en Windows x64. Pasó también la etapa Build en [Windows MSVC](https://github.com/ROCLIC/VIMP/actions/runs/49870498899/job/153679110826) y [Linux Release](https://github.com/ROCLIC/VIMP/actions/runs/49870498899/job/153679111423) con `cmake --build --preset windows-msvc --parallel 4` y `cmake --build --preset linux --parallel 4`. El control de pruebas incluye la configuración instrumentada de Linux.

### Cierre 03 G05

**Pruebas de cierre**

`ctest --preset windows-mingw --output-on-failure` pasó 27/27 en 195,92 s, incluidas las variantes TypeScript y React instaladas localmente. Las tres baterías nativas sumaron 63, 4 y 313 pruebas. En [CI 49870498899](https://github.com/ROCLIC/VIMP/actions/runs/49870498899) pasaron Windows MSVC 26/26 en 188,85 s y Linux Release 25/25 en 168,23 s. Linux superó empaquetado y 3/3 baterías instrumentadas en 61,67 s. El descubrimiento de pruebas de navegador depende de las herramientas disponibles. Pasaron además los 11 casos de `python -m unittest discover -s tests -p block_gate_test.py` y la sonda opcional `tests/voice_tunnel.py` con el esquema externo.

### Cierre 03 G06

**Integración y regresiones**

En `f6a1cc5` se validaron instalación, cliente, dedicado, persistencia, interfaz, red, vehículos, carga, directorio, panel y launcher. Al repetir cuatro pruebas tras la batería completa, una ejecución de `vimp-migrated-resource-smoke` excedió los seis segundos de espera del cliente. El tiempo del servidor es fijo y el del cliente empieza después del saludo. No se determinó la causa. El caso pasó 10/10 aislado en 32,05 s. La misma secuencia `ctest --preset windows-mingw --repeat until-fail:2 -R 'migrated-resource|resource-failure|nui-bridge|vehicle-seating' --output-on-failure` pasó 8/8 en 34,75 s sin modificar límites ni código. Se conserva el riesgo de intermitencia.

### Cierre 03 G07

**Revisión defensiva**

Tres rondas de 49 casos en 13 suites con `vimp-tests --gtest_filter=*Rejects*:*Quota*:*Permissions*:*HeapExhaustion*:*RollsBack*:*VoiceRights* --gtest_repeat=3` pasaron. Se revisaron lectura de archivos, verificación Ed25519 antes de publicar paquetes, cuotas y reversión Lua, frontera del registro nativo, permisos y límites de voz, Host, origen, CSP y tamaño del intercambio NUI. ASan y UBSan aprobaron las baterías de G05. El SDK requiere directorios de confianza, la firma cubre instalación y actualización y la vista previa en loopback requiere custodiar la URL. No se certifica un servicio HTTP público ni aislamiento del sistema operativo.

### Cierre 03 G08

**Mediciones de cierre**

Se repitió `python tests/migration_bench.py --tool build/windows-mingw/bin/vimp-resource.exe --runs 5`. Medianas de 1,133 ms de reproducción manual automatizada y 13,307 ms de conversión. El beneficio de [S11-31](#s11-31) está en los pasos manuales. Se mantienen los [resultados de seis rondas NUI](NUI_BENCH.md) sobre el banco sin cambios desde S14. El banco de voz en f6a1cc5 reprodujo 28.819,4 bit/s y 9,68686 dB con 32,32 µs por trama a objetivo 24 kbit/s. [S15-18](#s15-18) detalla la medición concurrente.

### Cierre 03 G09

**Contratos revisados**

[SDK](SDK.md) cubre migración, registro y ejemplos. [Recursos](RESOURCES.md) detalla manifiestos, grafo, Lua, paquetes y entorno de interfaz. [Adaptador](ADAPTER.md) distingue la simulación. [Protocolo](PROTOCOL.md#extensión-de-voz-de-vimp) describe negociación, formato, dispositivos, presupuestos, permisos y decisiones de audio. [Banco de interfaz](NUI_BENCH.md) delimita los resultados de Windows.

### Revisiones por tarea del bloque 03

| Evidencia por requisito | Revisión de verificación |
|---|---|
| [S11-01](#s11-01) | [0fcf4a9](https://github.com/ROCLIC/VIMP/commit/0fcf4a97ac84832dc0b87e3f6de3dd2cd739108f) |
| [S11-02](#s11-02) | [8173882](https://github.com/ROCLIC/VIMP/commit/81738829e12a5a5f861a94195199d33107565fba) |
| [S11-03](#s11-03), [S11-04](#s11-04) | [10727da](https://github.com/ROCLIC/VIMP/commit/10727da091aadd61f56ad7350eec83e2701b0b12) |
| [S11-05](#s11-05), [S11-06](#s11-06), [S11-07](#s11-07) | [9ca9da0](https://github.com/ROCLIC/VIMP/commit/9ca9da0d8ae3194ed742cbaa86f79d7062f86383) |
| [S11-08](#s11-08) | [16a09bc](https://github.com/ROCLIC/VIMP/commit/16a09bc1a93931305377658ea220b2513140dca2) |
| [S11-09](#s11-09), [S11-10](#s11-10) | [f05c056](https://github.com/ROCLIC/VIMP/commit/f05c056a7f4cb8d3d8275add596bdf3a2979d685) |
| [S11-11](#s11-11) | [8f1a2a1](https://github.com/ROCLIC/VIMP/commit/8f1a2a1b7f558fa1037202fdacef2461aca9b204) |
| [S11-12](#s11-12) | [4a45d93](https://github.com/ROCLIC/VIMP/commit/4a45d936281f018d2ed5d0ce2008d584ba00e1dc) |
| [S11-13](#s11-13), [S11-14](#s11-14) | [8e7f668](https://github.com/ROCLIC/VIMP/commit/8e7f668dcafb44d99b96c10cd00b81e8bf976eb8) |
| [S11-15](#s11-15), [S11-16](#s11-16), [S11-17](#s11-17) | [084b9a9](https://github.com/ROCLIC/VIMP/commit/084b9a91b99c4f4829409b8879362e02f2136110) |
| [S11-18](#s11-18), [S11-19](#s11-19), [S11-20](#s11-20), [S11-21](#s11-21), [S11-22](#s11-22), [S11-23](#s11-23), [S11-24](#s11-24) | [41fb0a3](https://github.com/ROCLIC/VIMP/commit/41fb0a3244443fb62d58020b40704dec418fab35) |
| [S11-25](#s11-25), [S11-26](#s11-26), [S11-27](#s11-27), [S11-28](#s11-28), [S11-29](#s11-29), [S11-30](#s11-30) | [a6732be](https://github.com/ROCLIC/VIMP/commit/a6732be6a082f0315b34c2017afae013fc46d214) |
| [S11-31](#s11-31) | [95ce34a](https://github.com/ROCLIC/VIMP/commit/95ce34a883efe1c5f1af2248a3d910926f933663) |
| [S12-01](#s12-01), [S12-02](#s12-02), [S12-03](#s12-03) | [daa42c2](https://github.com/ROCLIC/VIMP/commit/daa42c22d5c3c77ac01f2a320d5ec786e0af68ef) |
| [S12-04](#s12-04), [S12-05](#s12-05), [S12-06](#s12-06) | [314963f](https://github.com/ROCLIC/VIMP/commit/314963f5d578899c784f10defa2ab31240ec75ad) |
| [S12-07](#s12-07), [S12-08](#s12-08), [S12-09](#s12-09) | [9eedea7](https://github.com/ROCLIC/VIMP/commit/9eedea7b5e91d275b44167e4add53a8a9642f705) |
| [S12-10](#s12-10), [S12-11](#s12-11), [S12-12](#s12-12), [S12-13](#s12-13) | [dfad7fc](https://github.com/ROCLIC/VIMP/commit/dfad7fc05cc02766cf1dd3e091b1929e71868d2a) |
| [S12-14](#s12-14), [S12-15](#s12-15), [S12-16](#s12-16), [S12-17](#s12-17), [S12-18](#s12-18), [S12-19](#s12-19), [S12-20](#s12-20), [S12-21](#s12-21) | [1beadee](https://github.com/ROCLIC/VIMP/commit/1beadee8327674eed8b4e177c550c8adea15954c) |
| [S12-22](#s12-22), [S12-23](#s12-23), [S12-24](#s12-24) | [64d9f36](https://github.com/ROCLIC/VIMP/commit/64d9f36310810a240a9a108775851ef014467297) |
| [S13-01](#s13-01), [S13-02](#s13-02), [S13-03](#s13-03), [S13-04](#s13-04), [S13-05](#s13-05), [S13-06](#s13-06) | [99879cb](https://github.com/ROCLIC/VIMP/commit/99879cb484e2c25e9e9bf26eb41265aff9d40c25) |
| [S13-07](#s13-07), [S13-08](#s13-08), [S13-09](#s13-09), [S13-10](#s13-10), [S13-11](#s13-11), [S13-12](#s13-12), [S13-13](#s13-13), [S13-14](#s13-14), [S13-15](#s13-15) | [7a8990c](https://github.com/ROCLIC/VIMP/commit/7a8990cff28fec277416ff68197d7d7aed424998) |
| [S14-01](#s14-01), [S14-02](#s14-02), [S14-03](#s14-03), [S14-04](#s14-04), [S14-05](#s14-05) | [7b144c8](https://github.com/ROCLIC/VIMP/commit/7b144c800063a4811753bd243dc19e80bc34d083) |
| [S14-06](#s14-06), [S14-07](#s14-07), [S14-08](#s14-08) | [8664818](https://github.com/ROCLIC/VIMP/commit/86648183e06850e0db0c468bfd6b97b0fe5efe25) |
| [S14-09](#s14-09), [S14-10](#s14-10), [S14-11](#s14-11), [S14-12](#s14-12), [S14-13](#s14-13) | [30b5e3f](https://github.com/ROCLIC/VIMP/commit/30b5e3ff75dde9bf238e89019a20dd01b06ca75f) |
| [S14-14](#s14-14), [S14-15](#s14-15), [S14-16](#s14-16), [S14-17](#s14-17), [S14-18](#s14-18) | [bcaedab](https://github.com/ROCLIC/VIMP/commit/bcaedab403fbf63ca36387901f27e1cdb1dc90b4) |
| [S14-19](#s14-19), [S14-20](#s14-20), [S14-21](#s14-21), [S14-22](#s14-22) | [d13af99](https://github.com/ROCLIC/VIMP/commit/d13af99e075bf2aaab69426096616c2ca42b075e) |
| [S14-23](#s14-23), [S14-24](#s14-24), [S14-25](#s14-25), [S14-26](#s14-26), [S14-27](#s14-27), [S14-28](#s14-28), [S14-29](#s14-29), [S14-30](#s14-30) | [2361005](https://github.com/ROCLIC/VIMP/commit/23610053392c909c3dd2521600634b8d7d71e5b2) |
| [S15-01](#s15-01), [S15-02](#s15-02), [S15-03](#s15-03), [S15-04](#s15-04), [S15-05](#s15-05), [S15-06](#s15-06) | [f640538](https://github.com/ROCLIC/VIMP/commit/f640538285501d59aeb66edae4e3e4bb39a320af) |
| [S15-07](#s15-07), [S15-08](#s15-08) | [0c345aa](https://github.com/ROCLIC/VIMP/commit/0c345aaaa360abc4b6062debf63627a2bdafbcc0) |
| [S15-09](#s15-09), [S15-10](#s15-10), [S15-11](#s15-11), [S15-12](#s15-12) | [34ff3fc](https://github.com/ROCLIC/VIMP/commit/34ff3fc7f1d5def5e3190a2b49fd144635e32b54) |
| [S15-13](#s15-13), [S15-14](#s15-14) | [7bce2f0](https://github.com/ROCLIC/VIMP/commit/7bce2f090bf75cb99cfc23cde2d335b5caaf440a) |
| [S15-15](#s15-15), [S15-16](#s15-16), [S15-17](#s15-17) | [729e8b0](https://github.com/ROCLIC/VIMP/commit/729e8b09c67566a0a6737011e3fdb946c3f36c01) |
| [S15-18](#s15-18) | [f6a1cc5](https://github.com/ROCLIC/VIMP/commit/f6a1cc556c2b137ca41aba62535c82b892a33927) |

### Cierre 03 G10

**Trazabilidad por requisito**

Se cotejaron con `git blame -l f6a1cc5 -- docs/BLOCK_03_CHECKLIST.md` los 118 identificadores y sus encabezados únicos. El [índice de revisiones](#revisiones-por-tarea-del-bloque-03) vincula las verificaciones con 33 commits después de la revisión de entrada. Los ensayos del cierre se aplican en conjunto al árbol de f6a1cc5.

### Correcciones de auditoría del bloque 03

La primera revisión de f6a1cc5 requirió cambios. La migración distinguía al servidor por el acceso al mundo. El caso nuevo de `tests/migrated_resource_smoke.py` falló con `invalid_side` al conceder únicamente red y almacenamiento. El adaptador Lua usa ahora la presencia del setter de estado del servidor. Ambos perfiles pasaron en 6,45 s con red, estado, comandos y SQLite.

`NetworkTest.VoiceResumeRetainsModerationMembershipAndSequence` y `VoiceCodec.ResetsHistoryAtEveryAudienceBoundary` pasaron cinco veces. La suspensión conserva permisos, canal, cuotas y secuencia. Se comprobó el bloqueo de emisión y escucha tras reconectar, el silencio local, la ganancia del 50 % y la quinta secuencia. El codificador se reinicia al cambiar de audiencia o de conexión. La primera trama de silencio coincidió con un codificador nuevo a 16 kbit/s.

Se reabrieron G04–G10 para repetir la validación en el código corregido. La revisión adicional afecta a nueve archivos de código y pruebas, sin nuevas dependencias.

**Revalidación de G04 en 53f5ee7.** Se confirmó la compilación con `cmake --build --preset windows-mingw --parallel 4` y la generación de los binarios de [Windows MSVC](https://github.com/ROCLIC/VIMP/actions/runs/49874590648/job/153693658198) y [Linux Release y sanitizadores](https://github.com/ROCLIC/VIMP/actions/runs/49874590648/job/153693658871) en `53f5ee719369c31bc6cf08a89b5318ea50b33961`. La repetición local encontró los objetivos actualizados.

**Revalidación de G05 en 53f5ee7.** La [ejecución 49874590648](https://github.com/ROCLIC/VIMP/actions/runs/49874590648) pasó 26/26 en Windows MSVC (192,45 s), 25/25 en Linux (174,94 s), empaquetado y 3/3 con ASan y UBSan (63,56 s). MinGW pasó 27/27 en 190,06 s. Al repetir el 20 de diciembre el navegador Edge local devolvió stdout vacío incluso con una página mínima y dejó bloqueados perfiles temporales. Fallaron las cuatro pruebas de interfaz. Se configuró la variable local `VIMP_PREVIEW_BROWSER` con Chrome for Testing headless shell 159.0.8154.112. El mismo código pasó 4/4 NUI en 11,41 s y después `ctest --preset windows-mingw --output-on-failure` pasó 27/27 en 186,11 s, con 382 casos nativos. También pasaron las 11 pruebas del control y el túnel aislado. La incidencia del ejecutable local de Edge queda documentada, sin atribuirla al motor de VIMP.

**Revalidación de G06 en 53f5ee7.** La secuencia de G06 se repitió dos veces con éxito (8/8), incluidos los perfiles normal y restringido del recurso migrado, recuperación de un recurso defectuoso, puente Lua y pasajeros. El tiempo de espera anterior no se reprodujo.

**Revalidación de G07 en 53f5ee7.** Tres rondas de 51 casos aprobados. Al filtro de G07 se añadieron `*VoiceResume*` y `*ResetsHistory*`. Se revisaron también la restitución de cuotas y la selección del lado Lua sin acceso al mundo.

**Revalidación de G08 en 53f5ee7.** Cinco repeticiones del escenario S15-18 dieron 39 actualizaciones en silencio y 40 con seis emisores por ronda de dos segundos. Máximo p95 entre actualizaciones de 52,131 ms y 52,050 ms respectivamente. Máximo p95 de `Server::poll` con voz de 0,208 ms. En cada ronda activa se encolaron 6.160 reenvíos y se omitieron 1.040. A objetivo 24 kbit/s el banco de voz dio 28.819,4 bit/s con cabecera, 9,68686 dB y 38,02 µs por trama. La repetición del banco de migración de 40 casos dio medianas de 1,507 ms para la reproducción manual automatizada y 20,588 ms para el conversor.

**Revalidación de G09 en 53f5ee7.** Se cotejaron las reglas de reanudación y del codificador en [Protocolo](PROTOCOL.md) con los cambios de servidor, cliente y códec. El SDK genera los enlaces de eventos según el lado incluso cuando se deniega el acceso al mundo. Para repetir la interfaz con el navegador de pruebas, configura CMake con `-DVIMP_PREVIEW_BROWSER:FILEPATH=<ruta absoluta al ejecutable>` antes de ejecutar CTest.

**Revalidación de G10 en 53f5ee7.** Los 118 enlaces del índice se cotejaron con encabezados únicos y sus revisiones son ancestros del código aprobado. [Correcciones de auditoría](https://github.com/ROCLIC/VIMP/commit/53f5ee719369c31bc6cf08a89b5318ea50b33961) complementa S11-14, S12-16, S15-02, S15-03, S15-13 y S15-14. Los apartados G04 a G10 anteriores conservan el histórico de la primera candidatura.

## Auditoría independiente del bloque 03

**Auditoría independiente bloque 03** `APPROVED` `53f5ee719369c31bc6cf08a89b5318ea50b33961`

La primera revisión de `f6a1cc5` requirió las [correcciones de Lua y voz](#correcciones-de-auditoría-del-bloque-03). El revisor independiente comprobó otra vez los contratos y las pruebas de esos cambios, los 118 criterios, los enlaces de evidencia, las marcas en 171 archivos y el resultado remoto. Aprobó el código de `53f5ee7` sin más bloqueos. La ejecución de CTest quedó a cargo del responsable del cierre y de CI.

## Acta de cierre del bloque 03

20 de diciembre de 2026 · **BLOCK COMPLETED — 100% VERIFIED**

| Apartado | Requisitos originales | Verificados | Pendientes | Bloqueados |
|---|---:|---:|---:|---:|
| S11 Migración Lua | 31 | 31 | 0 | 0 |
| S12 Gestión de recursos | 24 | 24 | 0 | 0 |
| S13 Registro de funciones nativas | 15 | 15 | 0 | 0 |
| S14 Interfaces | 30 | 30 | 0 | 0 |
| S15 Voz multijugador | 18 | 18 | 0 | 0 |
| Total | 118 | 118 | 0 | 0 |

Los 12 controles de la [lista del bloque 3](BLOCK_03_CHECKLIST.md) incluyen la [auditoría independiente](#auditoría-independiente-del-bloque-03) y el cotejo del acta mediante `python scripts/check_blocks.py --close 3`. Se mantiene el bloque 3 como activo y cerrado. El bloque 4 sigue sin iniciar.

Se incorporaron conversión y diagnóstico de recursos Lua, catálogo nativo tipado con enlaces Lua y JSON, puente de interfaz y siete demostraciones, captura y reproducción de voz con proximidad, radio y canales privados. Se ampliaron el gestor de dependencias, la recarga y recuperación, las cuotas, la firma de paquetes y la reanudación de sesiones. Se corrigieron la retención de memoria del acceso a archivos Lua, la selección de contexto al restringir permisos, la persistencia de la moderación y el aislamiento del codificador.

[Inventario completo de archivos](https://github.com/ROCLIC/VIMP/compare/6375b74...53f5ee7) con 48 altas, 39 modificaciones y cero eliminaciones. La [entrada](#entrada-del-bloque-03) y el [índice de commits](#revisiones-por-tarea-del-bloque-03) se complementan con los [controles iniciales](https://github.com/ROCLIC/VIMP/commit/68d947b7416e10c5ac2280bb1c75d6c3fe22c3b1) y la [revisión aprobada](https://github.com/ROCLIC/VIMP/commit/53f5ee719369c31bc6cf08a89b5318ea50b33961). Los cambios posteriores del cierre solo documentan resultados. Las nuevas bibliotecas de ejecución, miniaudio y Opus, conservan sus [avisos de terceros](../THIRD_PARTY_NOTICES.md).

La [revalidación tras la auditoría](#correcciones-de-auditoría-del-bloque-03) detalla compilaciones, pruebas, incidencias, regresiones y mediciones de la versión aprobada. Pasaron 27/27 pruebas locales, 26/26 en MSVC, 25/25 en Linux y 3/3 con sanitizadores. Con seis emisores se mantuvo el intervalo p95 de actualización del mundo por debajo de 53 ms en las cinco rondas locales.

El alcance comprende recursos independientes del juego, un adaptador simulado, interfaces de prueba y audio virtual. No demuestra integración con GTA VI, migración completa de frameworks, calidad acústica de dispositivos físicos ni rendimiento de voz por Internet.

[Acta de cierre del bloque 2](#acta-de-cierre-del-bloque-02) · [Auditoría de la revisión 46300da](#auditoría-independiente-del-bloque-02)

## Bloque 1 · revisión de cierre del 14 de diciembre de 2026

**Estado** `BLOCK COMPLETED — 100% VERIFIED`. **Apartados** 1–5 de los 35 del plan original.
Los 60 criterios están verificados, con cero pendientes y cero bloqueados. Los 12 controles
de cierre también están verificados. La revisión técnica auditada es `427b39a765d7e38fdf8383f74e0fcf1a1347e2fa`.
[Requisitos y controles de cierre](BLOCK_01_CHECKLIST.md) · [CI de la revisión auditada](https://github.com/ROCLIC/VIMP/actions/runs/49221566738).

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

El árbol inicial de la auditoría contiene 175 archivos versionados en
[`cdfa82a`](https://github.com/ROCLIC/VIMP/tree/cdfa82ad75011f78b0c9b149c04d4a63a23d2ed4).
El catálogo funcional fija las 186 rutas de
[`01e2c0b`](https://github.com/ROCLIC/VIMP/tree/01e2c0b06701d103e06862be70ee35f03da1192d).
Se cotejaron protocolos, detalles de transporte, pruebas, flujos de compilación y documentación.
El registro técnico interno conserva los hashes comprobados con `git ls-remote` el
14 de diciembre, los árboles de archivos y el desglose de evidencias por revisión.

La matriz interna cubre cada módulo y conserva las clases y la trazabilidad de historial,
configuraciones y experimentos por revisión.
La auditoría usa las pruebas independientes del videojuego y separa inspección de código,
ejecución funcional y mediciones publicadas. Cualquier comparación de rendimiento requiere
una carga y métricas equivalentes. [Contrato de VIMP](ADAPTER.md) · [Mediciones de VIMP](BENCHMARK_RESULTS.md).

El [catálogo de VIMP](BLOCK_01_CATALOG.md) fija cada capacidad del árbol auditado y
relaciona sus módulos, pruebas, valores de configuración y cambios desde la Alpha pública.

## Cruce de módulos y evidencia

La matriz interna fija los árboles por hash y registra por función su fuente, clase y
alcance. La revisión agrupa documentación, recursos vendorizados, herramientas y
funcionalidades de juego por separado. Para asignar una clase se distinguió entre un
caso ejecutado, un flujo de código inspeccionado, un experimento y una intención de la
hoja de ruta. La ejecución de un binario de simulación acredita ese escenario.

El cruce privado cuantifica los árboles completos de referencia y conserva la categoría,
el blob o ruta de fuente, los manifiestos y el resultado primario por familia. Una revisión
incluye 155 pruebas ejecutadas en un subconjunto aislado de cuatro paquetes y una corrida
UDP local en tres procesos. Otra acredita la suite Rust del job oficial en su SHA fijado.
La ejecución de launchers y componentes de juego de referencia se conserva con su límite
de evidencia. Este es un inventario funcional por módulo y revisión.

| Dimensión | Evidencia contrastada | Resultado para VIMP |
|---|---|---|
| Fuentes, módulos y fronteras | Árboles fijados, implementación, targets, entradas y contratos | [Inventario de fuentes y funciones](BLOCK_01_CATALOG.md) · [Fronteras y dependencias](ARCHITECTURE.md) |
| Dependencias, compilación y configuración | Manifiestos, resolución observada o lockfiles, presets, empaquetado y defaults | [Manifest](../vcpkg.json) · [Configuración](../configs/server.json) · [Reglas de compilación](../CMakeLists.txt) · [CI](../.github/workflows/build.yml) |
| Algoritmos y protocolos | Garantías de sesión, tiempo, relevancia, validación de recursos, autoridad y recuperación | [Protocolo](PROTOCOL.md) · [Selección de entidades](../engine/synchronization/interest.cpp) · [Fichas de decisión](#fichas-de-decisión-del-bloque-1) |
| Pruebas y experimentos | Pruebas virtuales, sockets locales, procesos separados, compilaciones de distribución y demostraciones declaradas | [Pruebas de red](../tests/network_tests.cpp) · [Banco local](BENCHMARK_RESULTS.md) · [Informe de regresiones](#compilación-integración-y-regresiones) |
| Historial, documentación y hoja de ruta | Revisiones de base y cambios por familia. Las entregas se contrastan con módulos, flags y recorridos disponibles | [Trazabilidad desde la Alpha](BLOCK_01_CATALOG.md#configuración-compilación-e-historial) · [Trabajo posterior](ROADMAP.md) |

## Brechas priorizadas de VIMP

| Área | Base comprobada en VIMP | Criterio para cerrar la brecha funcional |
|---|---|---|
| Admisión, sesiones y reloj | Protocolo negociado, RTT, plazos y reconexión manual con una sesión nueva | Registrar el desfase y el error con reloj y latencia controlados. Comparar recuperación de sesiones con escenarios equivalentes |
| Admisión diferida | El dedicado autentica y valida durante su protocolo de admisión. Los eventos Lua documentados se emiten después de asignar sesión | Probar un contrato de admisión diferida con límites de tiempo y decisión previa a la sesión. [Contrato actual](PROTOCOL.md#negociación-de-capacidades) |
| Replicación y transporte | Autoridad del dedicado, instantáneas, AOI, histéresis e interpolación local del cliente | Medir incorporación tardía, latencia de eventos, error espacial y recuperación tras reordenamiento o ráfagas con la misma trayectoria |
| Entidades y vehículos | Mundo simulado, posiciones de flota y asientos durante la sesión | Replicar orientación, velocidad y estado autorizado con dos observadores, transferencia de control y compatibilidad documentada |
| Instancias de mundo | La relevancia separa vistas dentro del mismo mundo autoritativo | Aislar dos instancias con entidades en las mismas coordenadas y verificar que sus eventos y estados no se mezclen. [Relevancia actual](PROTOCOL.md#relevancia-por-observador) |
| Grabación y reproducción | Los clientes conservan un búfer temporal de estados, y SQLite guarda posiciones de flota | Conservar una secuencia auditable y comprobar su reproducción determinista y el coste de almacenamiento. [Alcance actual](ARCHITECTURE.md#adaptador-simulado) |
| Recursos, SDK y NUI | Lua aislado, eventos, watchdog y análisis estático | Verificar recarga con dependientes, diagnóstico compatible con rutas declaradas y pruebas de mensajes e interfaz con el adaptador simulado |
| Voz y estado persistente | SQLite de recursos y de posiciones de flota. Voz de proximidad prevista | Validar un canal de voz sintético, el aislamiento por ámbito y la persistencia transaccional de perfiles de roleplay |
| Operación y seguridad | Directorio, invitaciones, panel, launcher nativo y controles de entrada documentados | Comprobar roles, moderación, identidad de servidores remotos y límites con escenarios defensivos reproducibles |
| Firma y distribución | Paquetes Alpha con sumas de integridad e instalación comprobable | Distinguir integridad, procedencia y firma verificable. Validar el recorrido de actualización y reversión. [Paquete público](https://github.com/ROCLIC/VIMP/releases/tag/v0.1.10-alpha) |
| Escala | Laboratorios locales de sesión y movimiento | Medir capacidad sostenida con procesos en equipos distintos y perfiles de red reproducibles. [Banco de VIMP](BENCHMARK_RESULTS.md) |

Las prioridades y sus dependencias completas permanecen en las listas de los bloques
correspondientes. La matriz define qué falta, su evidencia actual y cómo verificarlo.
Una diferencia de herramienta o revisión se registra como tal antes de comparar resultados.
[Estado por bloques](BLOCK_STATUS.md#control-de-finalización) · [Métricas del banco](BENCHMARK_RESULTS.md).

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
También se inspeccionó el tar publicado por la CI de Ubuntu de `c5ced69`. Los seis
archivos coinciden byte por byte con su revisión fuente. [Artefactos de CI](https://github.com/ROCLIC/VIMP/actions/runs/49219557947#artifacts).

## Lectura de estado en Windows

El trabajo MSVC anterior registró un error de acceso al leer `status.json` al emitir
una invitación. La regresión reproduce en Windows una apertura exclusiva del archivo,
libera el bloqueo después del intento fallido y comprueba que el código resultante
permita ingresar al dedicado por UDP. La lectura compartida con el agente de presencia
reintenta los errores de acceso durante una ventana breve. El emisor comprueba la identidad
y vigencia del estado, firma el código y el dedicado verifica esa firma al admitir al jugador.
[Fallo en CI](https://github.com/ROCLIC/VIMP/actions/runs/49218192868/job/151413433292) · [Lector](../services/status_file.py) · [Regresión](../tests/invite_smoke.py).

## Compilación, integración y regresiones

| Evidencia | Comando o recorrido | Resultado y revisión |
|---|---|---|
| Windows local | `cmake --build --preset windows-mingw` y `ctest --preset windows-mingw --output-on-failure` | 16 suites, con 126 casos C++ en la suite nativa. Revisión `cdfa82a` y repetición con el incremento de control del 14 de diciembre |
| Correcciones del catálogo en Windows local | `cmake --build --preset windows-mingw` y `ctest --preset windows-mingw --output-on-failure` | 17 suites, con 126 casos nativos. Instalación, invitaciones, presencia y launcher pasaron en el mismo árbol de código. [Revisión](https://github.com/ROCLIC/VIMP/commit/c5ced69) |
| Correcciones del catálogo en CI | Compilación, CTest, instalación y sanitizadores según plataforma | 17 suites en Windows MSVC, 16 en Ubuntu y la suite nativa con ASan y UBSan. Cada informe nativo registra 126 casos. [CI de `c5ced69`](https://github.com/ROCLIC/VIMP/actions/runs/49219557947) |
| Revisión de cierre `427b39a` en Windows local | Build MinGW y CTest. Verificación de marcas y once regresiones de la puerta | 17 suites, con 126 casos nativos. Once regresiones Python aprobadas. [Código de la revisión](https://github.com/ROCLIC/VIMP/commit/427b39a) |
| Revisión de cierre `427b39a` en CI | Compilación, CTest y puerta de cierre en Windows MSVC y Ubuntu. Paquete instalado y ASan/UBSan en Linux | Los dos trabajos terminaron con éxito. [CI de la revisión auditada](https://github.com/ROCLIC/VIMP/actions/runs/49221566738) |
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
Durante la auditoría, `python scripts/check_blocks.py --close 1` devolvió 1 mientras
había requisitos o controles pendientes. Con el informe consolidado devolvió 0 y
`BLOCK COMPLETED — 100% VERIFIED`. `--close 2` devolvió 1 porque el bloque activo
es el 1. Las once regresiones
del control pasaron con `python -m unittest discover -s tests -p block_gate_test.py`.
Cubren cierre válido, estados incompletos, evidencia faltante, IDs eliminados o duplicados,
resultado declarado incorrecto, avance con un bloque anterior abierto, aprobación
independiente ligada a la sección y a la revisión evaluada, historial de Git, cambios
de código sin auditar y prueba del cierre almacenado antes de una transición.
[Implementación](../scripts/check_blocks.py) · [Pruebas](../tests/block_gate_test.py) · [CI](../.github/workflows/build.yml).

## Procedencia

El registro identifica la receta MIT vigente con su commit base, archivos, cambio local
y aviso. VIMP usa C++23 en el núcleo. El filtrado por relevancia y el análisis de manifiestos
usan implementaciones propias sobre sus contratos. El incremento de cierre y este control
se desarrollaron en VIMP. [Registro de procedencia](../THIRD_PARTY.md) · [Relevancia](../engine/synchronization/interest.cpp) · [SDK](SDK.md).

Las fichas documentan las licencias y dependencias de los cuatro candidatos seleccionados.
La receta MIT sigue siendo el material incorporado directamente en ese conjunto. Las
ideas de red y manifiestos se aplican con código propio y referencias de procedencia.
[Criterios de procedencia](BLOCK_01_CHECKLIST.md#05-reutilización-y-adaptación).

## Fichas de decisión del bloque 1

Las cuatro fichas forman el conjunto de adaptaciones seleccionadas para este bloque.
La selección usa ideas generales de relevancia y análisis de manifiestos, una receta
ya incorporada que conserva su aviso y una corrección propia de lectura de estado.

| Candidato | Evaluación de calidad y seguridad | Decisión y evidencia |
|---|---|---|
| Relevancia por observador | El margen distinto para entrar y salir reduce cambios repetidos. El índice espacial evita recorrer todo el mundo por cliente. La selección opera sobre coordenadas acotadas del dedicado, conserva la entidad asignada y limita el estado a la capacidad negociada. El coste de codificar sigue dependiendo de cuántos observadores comparten una vista | Implementación propia C++23 con el `WorldInterest` de VIMP. La interfaz recibe el mundo, el centro, los IDs asignados y la vista anterior. Mantiene el contrato binario y prueba límites, compatibilidad, pérdida y recuperación. [Código](../engine/synchronization/interest.cpp) · [Pruebas](../tests/network_tests.cpp) |
| Lectura declarativa de manifiestos | Un evaluador general de Lua ejecutaría lógica fuera del alcance de un inventario estático. VIMP lee hasta 32 KiB, informa sobre expresiones dinámicas, verifica las rutas de scripts compatibles y devuelve diagnósticos para decisiones manuales | Analizador propio C++23 en el SDK, con el lenguaje Lua como formato de entrada. La prueba cubre un manifiesto literal, uno que requiere revisión y un archivo demasiado grande. [Analizador](../sdk/manifest_audit.cpp) · [Pruebas](../tests/sdk_smoke.py) |
| Receta de enlace de GNS | Una receta común reduce diferencias entre MSVC y GNU. El cambio local ajusta el modo estático de Protobuf según el triplet. La auditoría contrastó el baseline, el aviso de la receta y las dependencias instaladas de compilación | Se conserva la receta MIT identificada con ruta, commit y cambios. La instalación transporta el aviso y su contexto sin alterar su contenido. [Procedencia](../THIRD_PARTY.md) · [Prueba de instalación](../tests/install_provenance_smoke.py) |
| Estado del dedicado durante la emisión de invitaciones | El reemplazo conserva la escritura atómica. En Windows puede colisionar brevemente con lectores. El reintento acotado se aplica solo al acceso y el código usa la identidad y vigencia del estado finalmente leído | Se comparte un lector Python para la emisión y el anuncio de presencia. La regresión fuerza la colisión en el sistema y hace un ingreso con el código emitido. [Lector](../services/status_file.py) · [Regresión UDP](../tests/invite_smoke.py) |

La alternativa de envolver módulos de red o análisis escritos en Rust implicaría contratos
de memoria, portabilidad, toolchain y ciclos de vida adicionales. Las prácticas seleccionadas
encajan en los tipos, la autoridad del servidor y las pruebas C++23 existentes. El análisis
declarativo usa los contratos de archivos de VIMP. Las fichas internas conservan el commit,
el archivo, las dependencias y el alcance de licencia de las referencias inspeccionadas.
Las decisiones de copia directa se evalúan por componente. [Arquitectura](ARCHITECTURE.md).

La revisión defensiva comprobó los límites de coordenadas y tamaño de vista antes
de evaluar distancias, la lectura acotada y la comprobación de rutas del analizador,
la selección estática de dependencias de la receta y el manejo de errores del lector.
Las pruebas observan cada contrato en su entrada normal. La integración del lector
preserva las verificaciones de identidad y vigencia. La receta distribuye el aviso MIT
y sus referencias relativas. Las decisiones para código de los otros árboles se limitan
a conceptos y especificaciones públicas. [Código de sincronización](../engine/synchronization/interest.cpp)
· [Analizador](../sdk/manifest_audit.cpp) · [Procedencia](../THIRD_PARTY.md)
· [Validación de invitaciones](../tests/invite_smoke.py).

Las mediciones comparables dentro de VIMP documentan dos cambios sobre escenarios fijos.
Con 64 clientes, la relevancia redujo un 74,5 % los bytes de fragmentos frente al envío común.
Con 256 clientes, compartir vistas redujo los fragmentos codificados de 51.968 a 812
y la mediana del p99 del ciclo de 8,076 a 3,883 ms, con el mismo volumen mediano enviado.
Son resultados del laboratorio local. El SDK se evalúa por los límites y diagnósticos de su
contrato, y la instalación y las invitaciones por la presencia de los avisos y el recorrido
funcional, respectivamente. [Mediciones y condiciones](BENCHMARK_RESULTS.md#cuatro-zonas-con-jugadores-en-movimiento).

Para aislar el coste habitual de emitir invitaciones, se alternaron seis lotes de 500
lecturas y firmas por versión en el mismo Windows local con Python 3.13, un archivo JSON
válido y una clave de prueba. La repetición archivada produjo una mediana de 117,722 µs
por llamada en `01e2c0b` y 118,471 µs en `c5ced69`, dentro de la dispersión observada entre
lotes. El expediente interno conserva el comando, la herramienta y muestras por lote.
Bajo una apertura exclusiva real, el caso pasa de error de
lectura a un código aceptado. La instalación pasa de omitir los dos registros raíz y el
aviso de la receta a verificar seis archivos. Con los mismos tres manifiestos, el SDK de
la Alpha compilada en `e91b158` devolvió el error de uso para `audit`. El SDK de `c5ced69`
aceptó el literal con código 0, pidió revisión del caso dinámico con código 2 y rechazó con
código 1 el archivo de 32.769 bytes con un diagnóstico de tamaño.
[Prueba de invitación](../tests/invite_smoke.py)
· [Prueba de instalación](../tests/install_provenance_smoke.py) · [Prueba del SDK](../tests/sdk_smoke.py).

## Auditoría independiente del bloque 01

**Auditoría independiente bloque 01** `APPROVED` `427b39a765d7e38fdf8383f74e0fcf1a1347e2fa`

La revisión inicial verificó los hashes, el CI de VIMP y la procedencia de la receta.
Identificó brechas en catálogo, trazabilidad, fichas de candidatos, mediciones y controles
de cierre. Las revisiones siguientes comprobaron el inventario por módulo, las decisiones
de procedencia, las pruebas del paquete y de las invitaciones y los controles contra el
avance prematuro. La revisión final está vinculada al candidato
[`427b39a765d7e38fdf8383f74e0fcf1a1347e2fa`](https://github.com/ROCLIC/VIMP/commit/427b39a765d7e38fdf8383f74e0fcf1a1347e2fa).
La revisión independiente aprobó el código y la evidencia técnica de ese SHA. Comprobó
el vínculo de la aprobación con Git, repitió las once regresiones del control y verificó
el comparativo del SDK y la emisión de invitaciones. Los resultados de CI de ese SHA
quedan registrados por separado en las evidencias de compilación e integración.
[Revisión y pruebas del candidato](https://github.com/ROCLIC/VIMP/actions/runs/49221566738).

## Registro de cambios de la ronda de cierre

| Incremento | Archivos creados o modificados | Resultado |
|---|---|---|
| [Catálogo, instalación y estado en Windows](https://github.com/ROCLIC/VIMP/commit/c5ced69) | Nuevos `docs/BLOCK_01_CATALOG.md`, `services/status_file.py`, `tests/install_provenance_smoke.py`. Modificados `CMakeLists.txt`, `scripts/package_linux.sh`, `services/game_invite.py`, `services/presence_agent.py`, `tests/invite_smoke.py`, `docs/ARCHITECTURE.md`, `docs/BLOCK_01_CHECKLIST.md`, `docs/DEVELOPMENT.md`, `docs/DEVELOPMENT_PROGRESS.md`, `docs/INVITATIONS.md` y `docs/VERIFICATION_REPORT.md` | Catálogo por módulo, instalación de seis archivos de procedencia y recuperación de lecturas de estado durante bloqueos breves de Windows |
| [Catálogo consolidado y control ligado a Git](https://github.com/ROCLIC/VIMP/commit/96dea8e) | Modificados `.github/workflows/build.yml`, `scripts/check_blocks.py`, `tests/block_gate_test.py`, `docs/BLOCK_01_CHECKLIST.md`, `docs/BLOCK_STATUS.md`, `docs/NEXT_ACTIONS.md` y `docs/VERIFICATION_REPORT.md` | Matriz de evidencias, auditoría enlazada al historial y controles de código revisado. [CI del incremento](https://github.com/ROCLIC/VIMP/actions/runs/49220669764) |
| [Archivo verificable de cierre](https://github.com/ROCLIC/VIMP/commit/427b39a) | Modificados `scripts/check_blocks.py`, `tests/block_gate_test.py`, `docs/BLOCK_01_CHECKLIST.md`, `docs/BLOCK_STATUS.md` y `docs/VERIFICATION_REPORT.md` | Inicio de bloque sujeto a cierre archivado del anterior, revisión ligada a su sección exacta y once regresiones del control |

La receta incorporada con anterioridad a esta ronda conserva su licencia y su contenido.
El empaquetado corrige la instalación de ese material. El catálogo, el lector temporal,
el control de cierre y sus regresiones son trabajo de VIMP. [Registro de procedencia](../THIRD_PARTY.md).

## Bloque 2 revisión de entrada

**Estado** `BLOCK INCOMPLETE`. El punto de partida es el cierre documental
[`9ee85a3`](https://github.com/ROCLIC/VIMP/commit/9ee85a3ef946c976924a16af344f43e184b3c2ef),
que archiva el bloque 1 sobre el código probado de `427b39a`. La comprobación de Git
valida ese archivo antes de activar el bloque 2. [Estado](BLOCK_STATUS.md) · [Lista de entrada](BLOCK_02_CHECKLIST.md).

| Orden | Apartado | Criterios | Condición de entrada |
|---|---|---:|---|
| 1 | `S06` Arquitectura | 24 | Reusar la línea base comprobada y verificar aislamiento, ciclo de vida, almacenamiento y coste del bucle |
| 2 | `S07` Networking | 33 | Contratos de módulos y ciclo del dedicado comprobados. Medir transporte en clientes propios |
| 3 | `S08` Sincronización del mundo | 40 | Acordar límites de protocolo, autoridad y transporte. Probar snapshots y entidades con el adaptador simulado |
| 4 | `S09` Vehículos | 31 | Contratos del mundo, relevancia y propiedad definidos. Verificar estado completo, asientos y persistencia en simulación |
| 5 | `S10` Scripting Lua | 50 | Contratos del motor y de las entidades definidos. Probar cliente, servidor, aislamiento y equivalencias demostrables |

### Arquitectura en la revisión de entrada

El motor usa C++23, bibliotecas con responsabilidades distintas y una aplicación autoritativa
con el adaptador simulado. La línea base pasó compilación y CTest en Windows y Ubuntu,
con ASan y UBSan en la suite nativa de Ubuntu. Se continuará con mejoras incrementales
sobre esos contratos. [Arquitectura](ARCHITECTURE.md) · [Suite de la línea base](https://github.com/ROCLIC/VIMP/actions/runs/49221566738).

La revisión de `S06` detectó que las pruebas de protocolo y ensamblado forman parte de
`vimp-tests`, que inicializa el runtime de red incluso al filtrar un caso de códec.
El primer incremento separará una entrada ejecutable para esos casos y mantendrá su
recorrido integrado. El aislamiento se comprueba construyendo y ejecutando la suite
sin enlazar el transporte. [Targets actuales](../CMakeLists.txt) · [Inicialización](../tests/main.cpp).

Los casos de ciclo de vida de la línea base cubren apagados y fallos de carga. En la
entrada quedaron por comprobar la sustitución del adaptador, la reentrada del
almacenamiento, el presupuesto del bucle completo y la concurrencia de sus recursos.
[Estado por criterio](BLOCK_02_CHECKLIST.md#6-arquitectura-central-de-vimp).

### Arquitectura, pruebas aisladas y adaptador alternativo

`vimp-protocol-tests` ejecuta 32 casos de protocolo, posiciones, interpolación y
ensamblado. CMake compila los casos una sola vez y los reutiliza en `vimp-tests`, que
conserva el recorrido integrado. En Windows MinGW se comprobó con `llvm-nm --defined-only`
que el ejecutable aislado tiene cero símbolos de `GameNetworkingSockets_Init` o
`SteamNetworkingSockets_LibV12`, frente a dos coincidencias en el integrado. El target
aislado enlaza protocolo, sincronización y GoogleTest. La CI de Ubuntu ejecuta ambos
bajo ASan y UBSan y publica los dos XML. [Targets](../CMakeLists.txt) · [CI](../.github/workflows/build.yml).

El test de extensión inyecta un adaptador con almacenamiento propio de una entidad,
independiente de EnTT, en el dedicado existente. Un cliente controla esa entidad, un
segundo cliente recibe su posición al aplicar el movimiento y el dedicado la elimina al
cerrar la sesión. El cambio se queda en el punto de extensión y en las pruebas.
[Contrato](../adapters/interface/game_adapter.hpp) · [Prueba UDP](../tests/network_tests.cpp).

La compilación MinGW y las 18 entradas CTest pasaron localmente. El XML integrado
registra 127 casos nativos, uno más por la prueba de sustitución. El XML independiente
registra 32 de esos casos ejecutados sin el transporte.

### Entrega concurrente de resultados SQLite

El backend de recursos ejecuta SQLite en un trabajador. La prueba anterior a la
corrección mostró que un envío concurrente de una consulta esperaba los dos segundos
completos de la ventana de prueba mientras el consumidor estaba en `deliver`. El cambio
retira el lote terminado bajo el mutex y llama al consumidor fuera de él. Los resultados
rechazados o pendientes después de una excepción vuelven delante de los más recientes.
Cada solicitud conserva su cuota hasta que el consumidor acepta su resultado.
[Implementación](../engine/resources/resource_database.cpp) · [Pruebas independientes](../tests/resource_database_tests.cpp).

El caso concurrente permite encolar antes de que vuelva el consumidor. Las regresiones
comprueban además resultados aceptados y pendientes tras una excepción, el límite de ocho
solicitudes pendientes por recurso y tres ciclos de escritura, cierre al propagar una
excepción y reapertura de la base. `vimp-storage-tests` aporta cuatro casos de SQLite
sin enlazar el transporte. Las pruebas del dedicado de perfil y almacenamiento recorren
la misma API desde procesos reales en loopback. [Reglas de CTest](../CMakeLists.txt).

En la revisión [`ea32267`](https://github.com/ROCLIC/VIMP/commit/ea3226749e37154777aaf054c9a952166d570914)
pasaron las 19 entradas CTest en Windows MinGW. Se conservan los 127 casos del ejecutable
integrado, los 32 del subconjunto de protocolo y los cuatro de almacenamiento. Una revisión
independiente repitió los casos aislados de almacenamiento y el recorrido UDP del adaptador.
La [línea base de memoria](BENCHMARK_RESULTS.md#memoria-del-dedicado-en-proceso-separado)
aporta seis ejecuciones con 16 clientes para el requisito `S06-07`.

Una ejecución local posterior mostró que una duración fija de ejecución podía
cerrar el dedicado antes de que los recursos recibieran sus resultados
SQLite. El banco espera ahora los resultados específicos de cada prueba
y solicita el cierre mediante el archivo del supervisor. El caso de
contención conserva una ventana de perfil de al menos un segundo.
[Prueba de persistencia y contención](../tests/resource_storage_smoke.py).

GitHub Actions aprobó el código de `ea32267` en Windows MSVC y Ubuntu. El flujo de
Ubuntu también aprobó la instalación Linux y las suites de integración nativa,
protocolo y SQLite bajo ASan y UBSan. [CI de la revisión `ea32267`](https://github.com/ROCLIC/VIMP/actions/runs/49224174228).
La revisión independiente del incremento confirmó la separación de los targets,
el recorrido UDP del adaptador alternativo y la entrega de resultados SQLite.

### Presupuesto del tick completo del dedicado

El perfil mide desde la comprobación de salida hasta el fin de mantenimiento de
cada tick y compara su final con el plazo original. A 30 Hz, con Lua del puerto y
clientes de observación en procesos separados, los 2.120 ticks de 12 ejecuciones
cumplieron el plazo de 33,333 ms. El trabajo máximo fue 4,119 ms y el tramo
periódico de publicación de estado alcanzó 2,464 ms.
[Resultados y reproducción](BENCHMARK_RESULTS.md#resultados-de-12-ejecuciones-en-windows).

### Progreso del tick durante la contención de SQLite

La prueba del dedicado mantiene una transacción `BEGIN IMMEDIATE` desde otro
proceso. Lua lee el valor previo, encola cuatro escrituras y cuenta sus ticks
hasta recibir los cuatro resultados de error. La prueba verifica que avanzan al
menos tres ticks de Lua mientras se resuelven las solicitudes, que el dedicado
continúa emitiendo su perfil de 30 Hz y que se conserva el valor original. El
ensayo hace uso del timeout SQLite de 50 ms por escritura.
[Prueba con dedicado y SQLite](../tests/resource_storage_smoke.py).

La prueba nativa retiene una respuesta del almacén, reinicia el recurso y libera
primero la respuesta de la instancia anterior. Comprueba que el tick continúa,
que la respuesta anterior se consume sin llamar a Lua y que la respuesta de la
instancia vigente sí llega al script. Las escrituras ya enviadas mantienen el
contrato existente del almacén. [Prueba de reinicio](../tests/resource_tests.cpp).

### Consumidores de las rutas de compatibilidad

| Ruta | Consumidores comprobados | Pruebas que debe pasar un cambio |
|---|---|---|
| Negociación de capacidades base y opcionales | Clientes sin observación, clientes con capacidades parciales y clientes actuales | Casos nativos de bits opcionales desconocidos, capacidades requeridas, cliente sin instantáneas y cierre del transporte |
| Instantáneas compactas y catálogo | Observadores sin fragmentación, con y sin relevancia espacial | Casos nativos de visibilidad por zona y de observadores en un mundo que supera la capacidad de una instantánea compacta |
| CLI `--script` y `--resources` | Consola del dedicado y ejemplos Lua distribuidos con VIMP | `cli_smoke.py` con dos clientes y el script distribuido, más las pruebas del perfil del puerto y persistencia de recursos |

La revisión `3e6e704` pasó nueve casos nativos de protocolo y red y el recorrido
de `--script` con dos clientes. La prueba bidireccional conectó el cliente del
[paquete público Windows 0.1.10](https://github.com/ROCLIC/VIMP/releases/tag/v0.1.10-alpha)
al dedicado de la rama y después el cliente de la rama al dedicado del paquete.
Las dos sesiones negociaron capacidades, recibieron instantáneas y RTT, y
confirmaron el cierre ordenado. Se comprobó la suma SHA-256 del ZIP Windows
`d5f2df0d70fe5955ab9552f6c1ba422d39c531dab924c390b320cdb91a1d24b6`.
Los consumidores comprobados siguen usando estas rutas. Cualquier retirada
futura requiere repetir la prueba del consumidor afectado.
[Protocolo](../engine/protocol/protocol.hpp) · [Regresiones de red](../tests/network_tests.cpp).

### Duplicación en la publicación de instantáneas

La publicación fragmentada con y sin relevancia registra la revisión enviada
y programa el siguiente refresco en el mismo punto, una vez que el transporte
acepta todos los fragmentos. La ruta con relevancia también mantiene la vista
del observador y omite cambios ajenos a ella. Las pruebas cubren el refresco
del mundo estático, la reutilización de fragmentos entre observadores, la
recuperación de una vista vacía tras pérdida y los clientes con instantáneas
compactas. La publicación compacta comparte la conversión de entidades y
gestiona el catálogo global o por observador según su ámbito.
[Publicación del mundo](../server/server.cpp) · [Pruebas de red](../tests/network_tests.cpp).

### Reducción de memoria de las sesiones

El diagnóstico en Windows MinGW registró 500 objetos UDP del transporte
de 6.544 bytes y 500 nodos de sesión de 1.408 bytes. Tras dimensionar
el historial de ping del dedicado al plazo y al intervalo configurados,
cada nodo ocupa 416 bytes más 88 bytes de marcas de tiempo en el escenario
medido. La comparación de binarios Release confirmó una reducción de
432 KiB en la mediana del pico privado del dedicado con 500 observadores.
Los casos nativos incluyen respuestas reordenadas, duplicadas, expiradas,
justo en el límite y asociadas a un índice que el historial ya reutilizó.
[Datos de las ejecuciones](BENCHMARK_RESULTS.md#resultados-en-windows-mingw) ·
[Casos de ping](../tests/core_tests.cpp).

### Cierre por señal y rutas concurrentes

La solicitud de cierre usaba `volatile sig_atomic_t`. En Windows, Ctrl+C
puede ejecutarse en un hilo distinto del que consulta la bandera. Tanto el
dedicado como el cliente usan ahora `atomic_flag` con inicialización estática
y operaciones sin bloqueo, adecuadas para el manejador de señales. El
manejador activa la bandera y el bucle habitual drena la sesión.
[Comportamiento de Ctrl+C en Windows](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/signal?view=msvc-170) ·
[Operaciones atómicas en manejadores de C++](https://eel.is/c++draft/support.signal).

En la prueba local de Windows, los dos ejecutables se lanzaron en consolas
privadas. Se envió Ctrl+C al cliente después de la negociación y se
confirmaron su desconexión ordenada y código de salida 0. Después se envió
Ctrl+C al dedicado y se confirmó el código de salida 0, el cierre limpio
y el archivo de estado fuera de línea. El proceso de prueba comprobó los
participantes de cada consola antes de emitir la señal.

La revisión de trabajadores confirmó que SQLite de recursos protege las
colas con un mutex y entrega las respuestas fuera de él. El almacén de
vehículos serializa el cierre con un segundo mutex y consulta el fallo
final después de esperar al trabajador. La prueba de entrega incluye un
productor concurrente y la de flota induce contención y comprueba reintento.
[Recursos SQLite](../tests/resource_database_tests.cpp) ·
[Almacén de flota](../tests/vehicle_position_store_tests.cpp).

### Grafo de dependencias interno

La revisión generó el grafo con `cmake --graphviz=<salida> -S . -B build/windows-mingw`.
Se ordenaron topológicamente 22 targets propios de VIMP y 41 enlaces entre targets
distintos, con cero ciclos. El DOT emite ocho autorreferencias de ejecutables. La
revisión separó esas marcas del grafo entre módulos y comprobó cero enlaces explícitos
de un target a sí mismo en las declaraciones de CMake. El alcance de esta medición es
el grafo interno de compilación. [Declaraciones de targets](../CMakeLists.txt).

### Entrada a la verificación del motor de red

En Windows MinGW, la revisión `ddb449a` aprobó las tres entradas CTest
`vimp-protocol-tests`, `vimp-cli-smoke` y `vimp-load-dedicated`. El
dedicado y dos consolas reales negociaron sesiones distintas, recibieron
instantáneas y RTT y se desconectaron mediante el protocolo. El banco
de carga confirmó los cierres de los clientes en el registro del servidor.
[Prueba de consolas](../tests/cli_smoke.py) · [Banco de dedicado](../tests/load_dedicated.py).

Diez casos nativos dirigidos comprobaron aceptación, sesión, latido,
cierre explícito, parada del dedicado, movimiento autorizado y réplica
a dos clientes, rechazo de una posición publicada por un cliente y
negociación de capacidades. El ejecutable de protocolo aislado verificó
la codificación de la versión vigente y el rechazo de la versión incompatible.
La conexión con la Alpha pública 0.1.10 volvió a pasar en ambas direcciones
con RTT, instantáneas y cierre ordenado.
[Casos de red](../tests/network_tests.cpp) · [Casos de protocolo](../tests/protocol_tests.cpp).

El banco aislado registró tamaño, coste de codificación y coste de
decodificación para Hello, Welcome, Ping e instantáneas de dos entidades.
[Banco reproducible y resultados](BENCHMARK_RESULTS.md#perfil-por-fase-y-coste-de-codificación).

### Transporte fiable y no fiable bajo pérdida y retardo

En Windows MinGW, un cliente encoló un evento fiable durante una ventana
de 60 ms con pérdida de envío del 100 %. El servidor no lo recibió durante
la pérdida. Tras restablecer el transporte y enviar otro evento, recibió
los dos en su orden original y mantuvo la sesión.

Otra prueba aplicó 200 ms de retardo a los primeros envíos y retiró el
retardo antes de emitir los siguientes. Los dos datagramas de respuesta
se observaron en orden inverso y ambos eventos fiables llegaron en orden
original. Las dos pruebas pasaron doce repeticiones consecutivas. El
conjunto nativo también comprobó que un estado de mundo no recibido se
recupera a través de la siguiente actualización completa.
[Pruebas UDP](../tests/network_tests.cpp).

### Límites del reensamblado de mundo

Pasaron seis casos nativos de encuadre y reensamblado en Windows MinGW.
El ensamblador conserva un único estado parcial, reúne fragmentos fuera
de orden y rechaza duplicados conflictivos, IDs cruzados y posiciones de
fragmento fuera de los límites. Se comprobó que un total superior a 64,
un desplazamiento inválido y un fragmento de otra sesión dejan intacto el
estado que se estaba reuniendo. Otras tres pruebas por UDP verificaron un
mundo grande con un observador anterior, la compresión y la recuperación
tras perder una instantánea.
[Reensamblado](../tests/world_assembly_tests.cpp) · [Pruebas UDP](../tests/network_tests.cpp).

### Reconexión automática del cliente

Con dos reintentos configurados, una prueba UDP indujo pérdida completa,
esperó el vencimiento, recuperó el enlace y comprobó una sesión nueva y
un ping válido. Después indujo otro corte y canceló el reintento pendiente
con la desconexión del cliente. La prueba pasó cuatro repeticiones locales
junto con las pruebas de vencimiento sin reintentos y de reconexión manual.

En Windows MinGW se lanzó también la consola con
`--reconnect-attempts 2`. El ensayo interrumpió el primer dedicado de
prueba y arrancó otro en el mismo puerto. La consola negoció con el
segundo proceso y se desconectó de forma ordenada con código de salida 0.
Aquel recorrido comprobó una negociación nueva. La restauración en el
mismo dedicado se verifica por separado.
[Configuración del cliente](PROTOCOL.md#negociación-de-capacidades) · [Prueba UDP](../tests/network_tests.cpp).

### Restauración autorizada de la sesión

El dedicado conserva durante ocho segundos la sesión, la entidad y el
asiento ante un corte recuperable cuando se negoció el bit 12. Valida
la credencial de 32 bytes con OpenSSL y comprueba que la plaza reservada
corresponda a la sesión antes de reasignar el transporte. Los costes
de eventos ya consumidos se conservan y las entradas de movimiento
pendientes del transporte anterior se descartan.
[Generación aleatoria](https://docs.openssl.org/3.5/man3/RAND_bytes/) ·
[Comparación de credenciales](https://docs.openssl.org/3.5/man3/CRYPTO_memcmp/).

Las pruebas comprueban que la misma sesión recupere el vehículo, la
posición autorizada y la capacidad de conducir. También rechazan una
credencial incorrecta y la credencial anterior tras confirmar la nueva,
y verifican que la plaza reservada se libere al vencer. Una prueba UDP
con el dedicado privado y la consola en procesos independientes corta
el enlace y comprueba la restauración sin consumir una segunda invitación.
[Casos nativos](../tests/network_tests.cpp) · [Caso privado por UDP](../tests/invite_smoke.py).

### Latidos, vencimientos y liberación de recursos

Se repitieron tres veces once casos nativos en Windows MinGW. Una sesión
UDP sin movimiento permaneció activa durante dos ventanas consecutivas de
600 ms, con al menos cinco respuestas de heartbeat en cada extremo. Los
casos de red comprobaron también respuestas retrasadas más de un periodo,
reordenamiento, pérdida completa y cierre con un heartbeat pendiente.

Un conductor que dejó de contestar ocupaba la única plaza del servidor.
Tras vencer, se liberaron su transporte, plaza, avatar y asiento. Un
segundo cliente entró y recibió el mismo vehículo en su posición
autorizada. La suite completa comprueba además un transporte que reserva
una plaza pero deja vencer el plazo del saludo, mientras la prueba de
reanudación comprueba la liberación al terminar la reserva temporal.
[Casos UDP](../tests/network_tests.cpp) · [Historial de ping](../tests/core_tests.cpp).

### Desfase de reloj bajo retardo

La prueba unitaria introduce un desfase conocido de seis segundos. Una
primera muestra asimétrica estima 6,020 s con un margen de 30 ms. Al
recibir una muestra con menor demora, la estimación converge a 6,000 s
y el margen baja a 2 ms. También se comprueban el rechazo de marcas
inválidas y la sustitución de muestras antiguas tras ocho mediciones.

En UDP, cliente y dedicado compartieron el reloj del mismo equipo y se
añadieron 35 ms de retardo de envío en cada sentido. Tras al menos seis
respuestas, el margen contenía el desfase esperado de cero. En una
ejecución registrada en Windows MinGW, la estimación fue de 1,471 ms
y el margen de 37,508 ms. Pasaron cuatro repeticiones del conjunto
dirigido. Se verificaron el reinicio de la estimación al conectar y
el formato de 28 bytes del PONG para clientes sin la capacidad.
[Protocolo de reloj](PROTOCOL.md#desfase-de-reloj) · [Pruebas UDP](../tests/network_tests.cpp).

### Interpolación con latencia variable

En dos recorridos UDP en Windows MinGW, el margen objetivo se midió tras cinco
respuestas iniciales, tras otras dieciséis con 60 ms de retardo inducido en cada sentido
y tras veinticuatro respuestas de recuperación. Los dos recorridos conservaron la sesión.

| Ejecución | Inicial | Con retardo | Recuperación |
|---|---:|---:|---:|
| 1 | 152,940 ms | 256,833 ms | 173,033 ms |
| 2 | 154,240 ms | 257,285 ms | 173,341 ms |

La prueba de reloj sintético comprueba que el cursor conserva el sentido de avance,
el margen converge y el reinicio lo devuelve a 150 ms. Una secuencia irregular
incluye una pausa de 410 ms, una actualización atrasada, un duplicado y una sustitución
con idéntico instante de llegada. Se verificaron el punto intermedio, la continuidad
al reanudar y el alta de una entidad al alcanzar la nueva instantánea. Las pruebas UDP
recuperaron la vista completa y la vista vacía después de perder una actualización.
Las pruebas cruzadas con el paquete público 0.1.10 Alpha conservaron el saludo,
el RTT, la primera vista y la desconexión limpia en ambas direcciones.
[Contrato del cliente](PROTOCOL.md#reproducción-en-el-cliente) ·
[Casos de interpolación](../tests/position_tests.cpp) · [Casos UDP](../tests/network_tests.cpp).

### Predicción local y reconciliación

El cliente UDP muestra el avance propio de 0,25 m en cada uno de dos ejes con cero
entradas confirmadas y antes de que el dedicado aplique el movimiento. Tras recibir
ambas confirmaciones, la predicción coincide con la posición autoritativa y el
observador recibe las coordenadas correctas. El caso de reconciliación corrige el
primer movimiento a 100 mm, reaplica el segundo y rechaza confirmaciones atrasadas
o fuera de secuencia. También se verificaron el límite de entradas pendientes y
el recorrido del dedicado con el adaptador alternativo.
[Casos de movimiento UDP](../tests/network_tests.cpp) · [Casos de reconciliación](../tests/position_tests.cpp).

### Ahorro delta y recuperación de la referencia

En Windows MinGW, la prueba UDP publicó 24 entidades a 20 Hz y trasladó una.
La actualización ocupó 58 bytes frente a los 463 de los fragmentos completos
equivalentes con la compresión negociada. La reducción fue del 87,5 % en bytes
de protocolo VIMP para esa actualización.

Se cambiaron once posiciones para forzar una nueva vista completa y se perdieron
sus tres fragmentos mediante el simulador de transporte. El cliente recibió el
delta que dependía de esa referencia, mantuvo visible su última vista válida y
recuperó las coordenadas correctas en la misma sesión con el refresco siguiente.
El tiempo registrado fue de 514 ms desde la retirada de la pérdida. El conjunto
dirigido de nueve casos pasó cuatro repeticiones. Un caso adicional dentro de ese
conjunto comprobó que dos clientes con capacidades distintas reciben la misma
vista espacial, incluidos los límites de relevancia.
Las pruebas cruzadas con el paquete público 0.1.10 Alpha pasaron en ambos sentidos.
El primer ensayo en Linux mostró que retirar la pérdida justo al encolar los
fragmentos podía permitir su envío asíncrono. La regresión mantiene ahora el
corte 120 ms después de encolarlos y comprueba que el cliente conserva su
vista previa antes de reabrir el enlace. En la última de doce repeticiones en
Windows MinGW, recuperó la referencia en 389 ms desde el restablecimiento.
[Formato de los deltas](PROTOCOL.md#actualizaciones-delta-de-la-vista) ·
[Casos UDP](../tests/network_tests.cpp) · [Casos de reconstrucción](../tests/world_assembly_tests.cpp).

### Relevancia, suscripción y cruce de área

La selección tolera coordenadas negativas, usa distancia circular en el plano
horizontal y conserva hasta un 12,5 % de margen para entidades que ya estaban en
la vista. Las pruebas comprobaron los tipos jugador, vehículo, objeto y sin
categoría, además de la prioridad para la entidad propia y el vehículo ocupado
cuando la vista llega a su límite.

Una prueba UDP llenó una vista de 64 entidades, dejó fuera un vehículo y comprobó
que el vehículo entrara al ocupar su asiento sin mover ninguna entidad del mundo.
La sesión se conservó y la vista cambió antes del refresco periódico. Otro caso
movió una entidad a través del límite de entrada, de retención y de salida.
Los observadores fragmentados y los del formato compacto verificaron la salida
y el regreso. Tras perder una actualización de salida, el refresco recuperó la
vista vacía.

Al mover una entidad visible para el peatón, este recibió la posición nueva
y el conductor lejano conservó su secuencia previa. Los observadores con y sin
delta recibieron las mismas entidades cuando compartían una vista. El dedicado
reutilizó la codificación de vistas idénticas con identificadores de sesión
distintos. Los siete casos UDP de relevancia pasaron diez repeticiones en Windows MinGW.
[Reglas de relevancia](PROTOCOL.md#relevancia-por-observador) ·
[Casos locales](../tests/position_tests.cpp) · [Casos UDP](../tests/network_tests.cpp).

### Latidos con la cola de transporte llena

La prueba de transporte llenó el búfer de envío y comprobó que un latido se
aplazara cuando quedaba sin espacio. El historial descarta esa sonda sin
registrar una muestra RTT. La regresión de congestión conservó la entrega del
evento fiable, el retorno de latidos y la recuperación de la vista en la misma
sesión. La pérdida total siguió provocando el vencimiento configurado.
El conjunto dirigido de 17 casos pasó cinco repeticiones en Windows MinGW.
La revisión del ensayo bajo sanitizadores mostró que el rechazo de un
mensaje grande podía dejar espacio para un latido. La prueba ahora llena
la cola con las propias sondas bajo una tasa de envío acotada. Pasó
30 repeticiones en Windows MinGW.
[Semántica de latidos](PROTOCOL.md#heartbeat-y-rtt) · [Casos UDP](../tests/network_tests.cpp).

### Diagnóstico de rechazos, cortes y congestión

Los casos UDP comprobaron el rechazo por capacidades requeridas con código
VIMP 9 y su motivo de aplicación. Un dedicado con el cupo completo cerró el
transporte con código 1003 y devolvió el motivo al cliente. La pérdida total
de paquetes produjo un vencimiento local identificado con el código VIMP 5.

El dedicado cuenta los aplazamientos por cuota de réplica y los rechazos de
encolado del transporte. Las pruebas reprodujeron ambos escenarios, comprobaron
sus contadores y conservaron el tráfico crítico. El conjunto dirigido de
seis casos pasó ocho repeticiones en Windows MinGW.
[Códigos y motivos](PROTOCOL.md#errores) · [Pruebas UDP](../tests/network_tests.cpp).

### Estadísticas de red durante la sesión

La consola publica muestras periódicas con la sesión, las respuestas confirmadas
y la última vista. La prueba UDP añadió 35 ms de retardo por sentido y verificó
un RTT de aplicación de al menos 50 ms. Las respuestas y la secuencia publicadas
coincidieron con los contadores del cliente. El dedicado registró al menos
tantos mensajes recibidos como nuevas respuestas y el transporte informó
tasas positivas en ambos sentidos al completar su primera ventana.

El caso UDP pasó cuatro repeticiones en Windows MinGW. En la última prueba
de consola, dos sesiones simultáneas registraron cinco y seis muestras.
En ambas avanzaron las respuestas y las secuencias de mundo.
[Uso en consola](DEVELOPMENT.md#estadísticas-de-red-del-cliente) ·
[Prueba UDP](../tests/network_tests.cpp) · [Prueba de consola](../tests/cli_smoke.py).

### Alta, movimiento y retirada de jugadores

El dedicado UDP incorporó un avatar de jugador al área del observador
próximo. El observador vio el tipo jugador, la posición inicial y el
avance autoritativo de 0,25 m en cada eje horizontal. Tras el cierre de
la sesión, el avatar desapareció tanto del adaptador como de la vista.
El observador distante conservó su sesión y su vista quedó fuera del
área del avatar durante el recorrido. El caso dirigido pasó ocho veces
en Windows MinGW.
[Prueba de ciclo de vida UDP](../tests/network_tests.cpp) ·
[Reglas de relevancia](PROTOCOL.md#relevancia-por-observador).

### Estado de vehículos con conductor, pasajero y observador

Un conductor solicitó avanzar y un pasajero solicitó entrar durante un
corte de 120 ms. El tercer cliente conservó visible el vehículo en la
última posición recibida. Al recuperar el enlace, con 40 ms de retardo de
envío, el observador mostró el tipo vehículo y la nueva posición
autorizada de 1,5 m. El pasajero recibió la posición de su avatar
sentado y después salió a pie. Las tres sesiones se conservaron.

También se ejecutaron los casos de relevo de conductor y vehículos
independientes de la flota. El conjunto de cuatro pruebas pasó seis
repeticiones en Windows MinGW. El estado comprobado por el observador
abarca el tipo y la posición replicados.
[Integración UDP de vehículos](../tests/network_tests.cpp) ·
[Contrato de asientos](PROTOCOL.md#entrada-salida-y-pasajeros).

## Peatones entre zonas

En `PedestrianKeepsIdentityAndCurrentStateAcrossZones` tres clientes UDP
observaron una zona de 6 m. El peatón pasó de reposo a marcha en x = 2 m,
se desplazó a 3 m y desapareció de las tres vistas a 40 m. El servidor lo
detuvo fuera del área. Reapareció en x = −3 m con el mismo ID y en reposo.
Los clientes con fragmentos anteriores y catálogo compacto lo vieron como
objeto. La retirada llegó a los tres. Se rechazó modificar el ID retirado
y asignar marcha al objeto de reemplazo.

`GlobalPedestrianStateDeltaKeepsLegacyViewCompatible` comprobó los cambios
sin desplazamiento con dos observadores y envío de delta en la vista global.
`NegotiatesPedestrianStateForFragmentsAndDeltas` cubrió la negociación, las
etiquetas inválidas y las rutas con y sin compresión. Los tres casos y la
regresión de jugadores pasaron cinco veces en Windows MinGW. La conexión con
la Alpha 0.1.10 se probó en ambas direcciones en el escenario de compatibilidad.
[Pruebas UDP](../tests/network_tests.cpp) · [Formato](PROTOCOL.md#estado-de-peatones).

## Actividades de NPC

En `NpcStatesRemainIndependentInMixedViews` dos NPC compartieron la zona con
un peatón en marcha. Primero trabajaba el empleado y el visitante estaba
en reposo. Al empezar a hablar el visitante, el empleado siguió trabajando.
Después ambos conversaron. Un cuarto observador se incorporó durante la
conversación, la vio y recibió el regreso a las actividades iniciales.

Dos clientes solicitaron solo una categoría extendida cada uno. Ambos
recibieron las actividades correspondientes y vieron objetos para la otra.
`NpcStateRequiresItsOwnCapabilityAndValidActivity` comprueba etiquetas y
negociación en el protocolo. Cinco repeticiones de los cinco casos de NPC y
peatones pasaron en Windows MinGW.
[Escenario UDP](../tests/network_tests.cpp) · [Formato](PROTOCOL.md#actividades-de-npc).

## Tráfico simulado

En `TrafficTripsReplicateFromSpawnToRetirement` dos clientes conectados
antes del alta observaron dos rutas de 8 m, de dos y cuatro segundos.
Un segundo simulado después, el primer vehículo avanzó 4 m y el segundo
2 m en dirección contraria. A los dos segundos desapareció el primero
y el segundo alcanzó el punto medio. Al cerrar el escenario se retiró el
restante sin cerrar las sesiones. Las duraciones nulas, los pasos negativos
y los extremos fuera de rango se rechazaron. Se ejecutaron cinco repeticiones
de este caso y las cinco regresiones de NPC y peatones en Windows MinGW.
[Implementación del escenario](../adapters/mock/mock_scenario.cpp).
[Escenario UDP](../tests/network_tests.cpp) · [Formato](PROTOCOL.md#tráfico-simulado).

## Agentes por zona

En `OfficersFollowEachObserversAreaOfInterest` un observador en el origen
y otro en un vehículo a 80 m usaron radios de 6 m. Cada uno vio solo al
agente cercano y recibió su cambio de actividad. Al trasladar el primero
a x = 81 m en asistencia, desapareció de la vista inicial y apareció junto
al segundo agente. Volvió a patrullar y regresó a x = −2 m con su estado
vigente. Se comprobó que el observador lejano dejó de verlo y conservó el
otro agente. Pasaron cinco repeticiones con otras seis pruebas de regresión
en Windows MinGW.
[Escenario UDP](../tests/network_tests.cpp) · [Formato](PROTOCOL.md#agentes-por-zona).

## Animales simulados

En `AnimalsReplicateMovementAndIndependentActivities` dos clientes UDP
observaron al mismo animal pastando, caminando hasta (1,5, 0, 0), corriendo
hasta (4, 1, 0,25) y deteniéndose sin cambiar de posición. El segundo animal
se mantuvo en reposo y rechazó el estado de conducción. El cliente estándar
y el de fragmentos sin compresión coincidieron en los cuatro pasos. Pasaron
cinco repeticiones de los ocho casos de animales, agentes, tráfico, NPC y
peatones en Windows MinGW.
[Escenario UDP](../tests/network_tests.cpp) · [Formato](PROTOCOL.md#animales-simulados).

## Objetos activos

En `ObjectStateAndPositionStayInsideTheRelevantView` dos clientes actuales
y uno anterior observaron un objeto en x = 1 m. Al activarlo en x = 3 m
los dos actuales vieron el cambio y los tres coincidieron en posición.
Al moverlo a x = 61 m, desapareció de esas vistas y apareció activo ante
un cuarto observador situado a 60 m. El servidor lo desactivó y el objeto
regresó a x = −2 m. El cuarto observador dejó de verlo.
`ActiveObjectsRequireNegotiationWhileIdleObjectsKeepTheirOriginalTag`
comprueba las dos etiquetas. Los diez casos dirigidos pasaron cinco
repeticiones en Windows MinGW.
[Escenario UDP](../tests/network_tests.cpp) · [Formato](PROTOCOL.md#objetos-activos).

## Interacción con props

En `PropInteractionsTargetOnlyTheReachableInstance` el adaptador recibió
el ID del avatar de una sesión activa. El jugador y un observador vieron
abrirse y cerrarse solo el prop seleccionado entre tres. Repetir la apertura
mantuvo el estado. Se rechazaron un actor y un objetivo de tipo incorrecto,
un objetivo a 2,01 m en vertical y el ID retirado tras crear un reemplazo.
El caso y diez regresiones pasaron cinco veces en Windows MinGW.
[Interacción en el adaptador](../adapters/mock/mock_game_adapter.cpp).
[Escenario UDP](../tests/network_tests.cpp) · [Formato](PROTOCOL.md#interacción-con-props).

## Estados en movimiento

En `MovingEntitiesKeepStateAndTransformTogetherAcrossSkippedDeltas` se
generaron y decodificaron 60 deltas para un peatón y un animal. Ambos se
movieron en cada paso. El animal alternó marcha y carrera y cambió las tres
coordenadas. El receptor reconstruyó 40 estados completos desde la referencia
inicial, comparando posición, tipo, actividad e identidad. Los 20 deltas
entregados después de una secuencia más reciente se ignoraron. No faltó
ninguna referencia. Pasaron los siete casos de ensamblado en Windows MinGW.
[Prueba de deltas](../tests/world_assembly_tests.cpp) ·
[Movimiento por UDP](#animales-simulados).

## Entidades estáticas

En `StaticEntitiesMatchForExistingAndJoiningClientsAcrossFragments` un
cliente conectado al mundo vacío recibió 21 altas de objetos y props. Un
segundo cliente entró después. Se compararon ID, tipo, estado y coordenadas
de todas las instancias, incluido un prop abierto al inicio del segundo
fragmento. Tras el alta número 22, ambos clientes conservaron la misma vista
en el refresco completo posterior. Cinco repeticiones de los 13 casos
dirigidos pasaron en Windows MinGW.
[Prueba UDP](../tests/network_tests.cpp).

## Recuperación de entidades

En `PersistentStateSurvivesRestartAndRejectedSaves` una sesión observó un
prop abierto y un NPC trabajando. Se cerró el servidor, se guardaron dos
claves estables y se provocó un guardado inválido con un ID repetido.
La transacción preservó el estado anterior. En un mundo de dos plazas con
una ya ocupada se revirtió la restauración parcial, conservando la entidad
original. Al iniciar un nuevo servidor con otro adaptador, la clave 70 recibió
un ID de red distinto. Una sesión nueva vio el prop abierto y el NPC trabajando
en (−4,5, 2, 1). Se repitieron cinco veces los 14 casos dirigidos en Windows MinGW.

La prueba de consola lanzó dos procesos sucesivos con el mismo archivo
y verificó que el dedicado rechazara usar la configuración como base.
El guardado se solicita por API y la carga por consola es de solo lectura.
[Prueba UDP](../tests/network_tests.cpp) · [Consola](../tests/cli_smoke.py) ·
[Uso del adaptador](ADAPTER.md#entidades-persistentes).

## Entidades temporales

En `TemporaryEntitiesExpireAtDeadlineWithoutTouchingReplacement` un cliente
recibió un prop temporal abierto y un objeto temporal. Se retiró el objeto
antes de tiempo y un NPC ocupó su plaza. A los 199 ms simulados sobrevivían
ambos. A los 200 ms venció solo el prop y el cliente recibió la retirada.
Repetir el paso dejó el NPC intacto y la plaza libre. Se rechazaron plazos
nulos, desbordamientos y altas sin capacidad. La prueba de persistencia
también rechazó guardar una entidad temporal. Los 15 casos dirigidos pasaron
cinco repeticiones en Windows MinGW.
[Escenario UDP](../tests/network_tests.cpp) · [Adaptador](../adapters/mock/mock_game_adapter.cpp).

## Animaciones simuladas

En `AnimationConvergesAtCurrentPhaseForLateAndExistingObservers` el NPC
número 64 mantuvo su conversación. El primer cliente vio el saludo desde
la fase 0. Otro se incorporó en la 128. Ambos recibieron el final en 255,
el asentimiento en 32 y el fin del gesto. Un cliente sin el bit 22 mantuvo
la conversación sin animación. Se enviaron deltas.

`AnimationCacheSeparatesMixedCapabilitiesWithinOneZone` reprodujo un fallo
al combinar un NPC desconocido con un peatón visible. Al distinguir los bits
que faltan en cada cliente, el que admite gestos ve el asentimiento del
peatón y el otro recibe la vista básica. Esta regresión, la incorporación
tardía, las validaciones de formato y la mezcla de fragmentos pasaron cinco
repeticiones en Windows MinGW. Se verifican estados simulados.
[UDP](../tests/network_tests.cpp) · [Formato](PROTOCOL.md#animaciones-simuladas).

## Movimiento del avatar

En `ObserversFollowPlayerLocomotionThroughSeatChanges` una sesión de jugador
y dos observadores compartieron una zona de 8 m. Un paso autorizado de 0,25 m
activó la marcha y después se recuperó el reposo. El mismo ID pasó por el
asiento de conductor, salió, ocupó un asiento de pasajero, salió y volvió a
caminar. El observador sin el bit 23 conservó el tipo jugador en todas las
transiciones. El caso y otras 15 regresiones pasaron cinco veces en Windows
MinGW. [Escenario UDP](../tests/network_tests.cpp) ·
[Contrato](PROTOCOL.md#movimiento-del-avatar).

## Salud de actores

En `HealthChangesAreValidatedAndPreserveAnimations` un NPC mantuvo su
saludo al pasar de 100 a 62. Se rechazaron −1, 101 y 256. Un cliente
incorporado después recibió 62 y ambos clientes actuales convergieron en
0, 99 y 100. El cliente anterior siguió recibiendo el gesto y el valor
predeterminado. Se rechazaron objetivos retirados y objetos inanimados.
El caso, las validaciones del protocolo, el reinicio con salud 68 y
otras 16 regresiones pasaron cinco veces en Windows MinGW.

`WorldCheckpointAddsHealthOnlyWhenSavingAndRejectsInvalidRows` verificó
que la lectura de una copia anterior mantiene sus seis columnas. Al guardar
se añadió salud, se recuperaron 77 puntos junto con la posición y la
actividad, y se rechazó una fila con 256 sin alterar el mundo.
[UDP](../tests/network_tests.cpp) · [SQLite](../tests/vehicle_position_store_tests.cpp) ·
[Protocolo](PROTOCOL.md#salud-de-actores).

## Equipamiento simulado

En `EquipmentTracksRelevanceAndPreservesActorHealth` dos observadores
cercanos y uno a 40 m compartieron un NPC con 82 de salud y un gesto.
Mochila, ambas piezas y radio llegaron al cliente actual. El anterior
conservó salud y gesto. El NPC pasó a la segunda zona y solo el observador
de esa zona vio la radio. Se retiró el equipo y el NPC volvió sin él.
Se rechazaron un vehículo y una combinación inexistente.

Pasaron cinco repeticiones del escenario junto a 20 regresiones y otras
cinco de los cuatro casos de equipamiento y migración en Windows MinGW.
La prueba del formato rechazó bits desconocidos y cambios sin negociación.
SQLite conservó la salud al actualizar una copia de siete columnas y
rechazó 257 como equipamiento antes de reducirlo a un byte.
[UDP](../tests/network_tests.cpp) · [Persistencia](../tests/vehicle_position_store_tests.cpp) ·
[Formato](PROTOCOL.md#equipamiento-simulado).

## Acciones de avatar

En `ActorActionsArriveInOrderOnlyInsideThePublishedView` el actor y un
observador cercano registraron ocho acciones en el mismo orden, incluidas
dos consecutivas iguales. Un tercero situado a 50 m quedó fuera de la vista
de 6 m. El servidor aceptó ocho solicitudes, rechazó la novena y registró
16 envíos sin omisiones. `ActorActionsRequireAnAssignedPlayerOnTheServer`
verificó que una sesión sin avatar no pudiera generar una acción aunque
enviara el mensaje. Ambos casos y el de formato pasaron cinco veces en
Windows MinGW. La entrega visible se comprobó en los receptores de eventos
de los clientes simulados.
[UDP](../tests/network_tests.cpp) · [Contrato](PROTOCOL.md#acciones-de-avatar).

## Daños simulados

En `ValidatedDamageReplicatesOnlyTheResultAndNeverUnderflows` dos clientes
vieron la salud de un NPC pasar de 100 a 65, luego a 60 y finalmente a
0 al aplicar 99 puntos. Un tercero entró al final y recibió 0. Se mantuvieron
la radio, la posición y la salud de un segundo NPC. Se rechazaron cantidades
fuera de 1 a 100, un objeto, una entidad a cero y un ID retirado. La nueva
instancia empezó en 100 y sin equipo. Cinco repeticiones de este caso y
nueve regresiones pasaron en Windows MinGW.
[Prueba UDP](../tests/network_tests.cpp) · [Validación](../adapters/mock/mock_game_adapter.cpp).

## Condiciones ambientales

En `EnvironmentChangesReachBothZonesAndLateClientsWithoutPositionChanges`
dos observadores separados 80 m recibieron la revisión inicial y el cambio
a 8000 m de visibilidad con viento de 500 cm/s a 270°. Repetir la asignación
no incrementó la revisión. Un tercer cliente recibió ese estado al entrar y
los tres convergieron en 150 m, 50 cm/s y 359°. Una conexión sin la capacidad
siguió activa sin recibir el mensaje. Se rechazaron valores fuera de rango.
Los seis casos de ambiente, acciones y daños pasaron cinco veces en Windows
MinGW. [Prueba UDP](../tests/network_tests.cpp) · [Formato](PROTOCOL.md#condiciones-ambientales).

## Hora del mundo

En `WorldClockConvergesAcrossMidnightForStaggeredJoinsAndPause` el servidor
inició el reloj medio segundo antes de medianoche. Un cliente entró al inicio
y otro después del cambio de día. Ambos coincidieron con el dedicado dentro
de la tolerancia de 50 ms simulados en loopback. La pausa conservó 12345 ms
al consultar diez segundos en el futuro. Con ritmo doble un segundo real
produjo 2000 ms simulados. El cliente sin la capacidad no mostró hora.
Se rechazaron ritmos y horas inválidos. Las ocho pruebas de reloj, ambiente,
acciones y daños pasaron cinco veces en Windows MinGW.
[UDP](../tests/network_tests.cpp) · [Formato](PROTOCOL.md#hora-del-mundo).

## Clima simulado

En `WeatherConvergesAfterConcurrentChangesAndLateJoin` dos sesiones
pasaron de despejado a nubosidad 65. Se solicitaron lluvia 10, lluvia 80
y la repetición de 80 antes de la siguiente publicación. Ambas sesiones
y una tercera recién conectada recibieron lluvia 80 con revisión 4. Las
tres convergieron después en niebla 40 y despejado. La revisión ambiental
siguió en 1. La prueba de formato rechazó condiciones desconocidas e
intensidades inválidas. Los seis casos de clima, ambiente y reloj pasaron
cinco veces en Windows MinGW. [UDP](../tests/network_tests.cpp) ·
[Formato](PROTOCOL.md#clima-simulado).

## Interacciones con participantes

En `InteractionIdentifiesBothParticipantsOnlyInTheirSharedView` el actor
abrió y cerró el prop situado a 2 m. El actor y un testigo recibieron dos
eventos con la pareja correcta de IDs y el resultado. Un tercer cliente
situado a 8 m vio los cambios del prop, pero no al actor ni sus eventos.
El servidor rechazó el prop a 4 m sin modificarlo. Se aceptaron dos
interacciones sin omisiones. Los ocho casos de interacción, acciones y
clima pasaron cinco repeticiones en Windows MinGW.
[UDP](../tests/network_tests.cpp) · [Formato](PROTOCOL.md#interacciones-con-participantes).

## Eventos del mundo

`WorldEventsReachSubscribedObserversOfTheirSource` conecta cuatro clientes. Dos reciben el evento cercano, uno recibe el remoto y los tres suscritos reciben el global. El cuarto conserva su sesión sin la extensión. Se rechazan el origen retirado y el tema inválido. `WorldEventsUseBoundedValuesAndReliableExtensionNegotiation` cubre los límites del mensaje. Cinco repeticiones del filtro de siete pruebas y 21/21 controles CTest en Windows (142,12 s).

## Propiedad de movimiento

`MovementOwnershipRejectsAnotherSessionsInputAndPreservesDriver` envía desde otra conexión una orden con la sesión y secuencia del conductor. El servidor descarta al remitente, mantiene el vehículo en (2, 0, 0) y acepta el primer avance legítimo hasta (2, 0,5, 0). A pie, el destino procede exclusivamente del avatar asignado en el servidor. Se repitieron cinco veces seis pruebas de propiedad, flota, pasajeros, reanudación y recursos, con 30 éxitos.

## Relevo con pasajero

`AuthorityHandoffKeepsPassengerAndSeparatesFormerDriversInput` mantiene tres sesiones, conserva al pasajero en el asiento 1 y rechaza la segunda toma del volante. Al caminar el primer conductor hacia el este y conducir el segundo hacia el norte, el avatar llega a x = 2,75 y el vehículo y pasajero a x = 1,5 e y = 0,5. Los cuatro casos de relevo, caducidad y órdenes pendientes pasaron cinco veces.

## Altas y bajas espaciales

`InterestSeparatesPlayersAndSupportsLegacyObservers` mantiene una entidad visible al pasar de 4 a 6,5 m, la retira a 7 m y la recupera a 4 m en dos formatos sin alterar la vista lejana. `InterestReevaluatesThePinnedEntityWhenAPlayerBoardsInPlace` cubre el cambio de entidad controlada sin desplazamiento. `InterestRecoversAnEmptyViewAfterTheExitUpdateIsLost` recupera la vista vacía tras 260 ms de pérdida total simulada. Las tres pruebas pasaron cinco veces en Windows.

## Reentrada con estado vigente

`CullingRestoresOnlyCurrentActorStateAfterHiddenChanges` retira el NPC a 9,01 m, confirma con otro objeto actualizado que continúa oculto a 8,5 m y comprueba que la primera representación al volver a 8 m muestra salud 73 y posición nueva. El valor intermedio 31 queda fuera de la vista. Cinco repeticiones de tres pruebas con distancia circular, reentrada y pérdida de la retirada pasaron en Windows.

## Presupuesto de prioridades

`PriorityBudgetTracksChangingNearestAcrossDenseFrames` conserva al jugador y su vehículo y asigna la tercera plaza al objeto más cercano, alternando entre los extremos de una fila de 1022 objetos. Con presupuesto cero devuelve una vista vacía. Cinco ejecuciones verificaron las 640 selecciones y los seis casos de prioridad, densidad y límites de envío por conexión.

## Reutilización limpia

`ReusedActorSlotClearsEveryOptionalComponentAndRejectsStaleWrites` alterna retirada individual y vaciado en 1024 ciclos de capacidad uno. Cada NPC nace en reposo, sin animación ni equipo y con salud completa. Los identificadores previos pierden la capacidad de modificar los cuatro componentes. Cinco pasadas de siete pruebas, incluidos vencimiento y sustitución de entidades temporales, completaron 5120 ciclos.

## Transiciones del ciclo de vida

`LifecycleRejectsInvalidTransitionsBeforeActivationAndAfterRetirement` rechaza la creación antes de iniciar, la doble inicialización y la conducción de un NPC que trabaja. Permite hablar y volver al reposo. El actor sigue vivo a 999 ms, se retira una vez al segundo y rechaza modificaciones posteriores. Cinco pruebas de ciclo de vida, tráfico, temporales e interpolación pasaron cinco veces.

## Identidad de red al reconectar

`FreshReconnectRetiresOldNetworkIdInEveryObserverView` llena dos plazas, desconecta a un jugador y comprueba la retirada ante dos observadores. El regreso da otra sesión e ID, conserva el ID del compañero y rechaza escrituras con el anterior. El primer montaje exigía asientos sin flota y se corrigió para negociar movimiento a pie. Los cinco casos de asignación, reconexión, generación y reanudación pasaron cinco veces.

## Estado inicial y cambios confirmados

`AnimationConvergesAtCurrentPhaseForLateAndExistingObservers` llena la vista y admite a un observador cuando el NPC ya está hablando y saludando en fase 128. Ambos siguen el paso a 255, el segundo gesto y el reposo, mientras un tercero mantiene el formato anterior. También pasaron los escenarios de clima, ambiente y entrada en un mundo vacío. Cuatro casos por cinco ejecuciones.

## Conflictos sobre una puerta

`ConflictingPropWritesFollowTheSameServerOrderForBothActors` envía abrir y cerrar desde dos sesiones antes de sondear el servidor e invierte las órdenes en la segunda ronda. Prevalece la última escritura válida procesada en el hilo del servidor. Los clientes reciben la misma secuencia fiable y convergen al resultado. El orden de llegada entre conexiones puede variar. Tres pruebas de interacción pasaron cinco veces.

## Recuperación del mundo persistente

`PersistentStateSurvivesRestartAndRejectedSaves` conserva las claves 70 y 90 tras rechazar una entidad temporal y una asociación duplicada. Revierte una restauración sin capacidad y recupera en otro mundo la puerta abierta y el NPC trabajando con salud 68 en (−4,5 / 2 / 1). El cliente nuevo confirma los datos. Tres pruebas de reinicio y SQLite pasaron cinco veces.

## Retirada con ocupantes

`RetiredVehicleReleasesLegacyDriverAndPassengerWithoutRebindingReplacement` cierra las dos sesiones afectadas, incluida la del conductor sin avatar, y conserva al observador con el nuevo vehículo. `RetiredVehicleCancelsSuspendedDriverReservationImmediately` comprueba que una reserva bajo pérdida total se libera en el siguiente sondeo. Ambos pasaron cinco veces. La retirada forzada cierra las sesiones afectadas porque han perdido su entidad controlada. Para mantener la sesión se usa la salida normal antes de retirar el vehículo.

## Visibilidad por sesión

`InteractionIdentifiesBothParticipantsOnlyInTheirSharedView` oculta el actor fuera de zona. `EquipmentTracksRelevanceAndPreservesActorHealth` sigue el equipo al cambiar de área y respeta el formato negociado. `ActorActionsRequireAnAssignedPlayerOnTheServer` excluye observadores sin avatar. Junto con las pruebas de áreas, suscripciones y acciones se completaron 35 ejecuciones de siete casos.

## Consistencia concurrente

`ConcurrentSeatClaimsAndDisconnectPreserveWorldInvariants` enfrenta dos aspirantes al volante con una solicitud de pasajero antes del mismo sondeo. Solo uno conduce. Al desconectarse el ganador, el otro asume el vehículo. Ambos clientes descartan el avatar anterior y quedan exactamente tres entidades con posición coherente. Diez repeticiones con relevo y escrituras incompatibles, 30 casos superados.

## Matriz de simulación

La [matriz de sincronización](ADAPTER.md#matriz-de-sincronización-del-mundo) asocia los 38 criterios a 33 casos distintos de NetworkTest. Se contrastó cada nombre con el cuerpo de la prueba y la presencia de MockGameAdapter. Compilación Windows MinGW, compatibilidad bidireccional con la Alpha 0.1.10 y CTest completo con 21/21 en 144,46 s. El alcance termina en el estado observable de los clientes de VIMP.

## Estabilidad en el límite de zona

Se reproduce matemáticamente el filtro de distancia de la referencia A `60ea182` y se compara con el selector real de VIMP. Fuente estable, observador en el origen, 48 peatones sin saturación ni prioridades. Durante 100 muestras alternan entre 149 y 151 m sobre un eje y en la muestra final pasan a 169 m. La altura común evita diferencias entre radio horizontal y distancia tridimensional.

| Indicador sin contar el alta inicial | Radio fijo de 150 m | VIMP con entrada a 150 m y salida por encima de 168,75 m |
|---|---:|---:|
| Altas y bajas acumuladas | 4752 | 48 |
| Observaciones individuales retenidas fuera de 150 m | 0 | 2400 |
| Entidades visibles al final | 0 | 0 |

VIMP reduce un 98,99 % los cambios de pertenencia en esta trayectoria. Mantener 48 entidades durante 50 muestras fuera del radio de entrada puede aumentar el trabajo de replicación. La comparación mide estabilidad de la vista. No mide bytes, rendimiento general ni una ejecución del otro servidor.

Para reproducir `BoundaryChurnAgainstFixedRadiusAtEqualCapacity` y casos relacionados, ejecutar `build/windows-mingw/bin/vimp-tests.exe --gtest_filter=WorldInterest.*:*CullingRestores*:*InterestSeparates* --gtest_repeat=10`. Pasaron las 60 ejecuciones.

## Retirada de flota

`FleetRetirementKeepsUnrelatedVehiclesAndRejectsRecycledIds` retira el vehículo intermedio de tres, comprueba el rechazo de una segunda baja y de un ID externo, reconcilia una baja ajena y deja la flota vacía sin tocar el vehículo externo. Cinco pruebas de creación parcial, retirada, reservas y ocupación pasaron cinco veces. La retirada afecta a la instancia de simulación. La configuración de arranque determina cuántas plazas persistentes se crean.

## Identidad de flota persistente

`PersistentSlotsRebindAfterRetirementAndRestart` retira la segunda plaza y desplaza la tercera. El guardado conserva la última posición de la segunda sin desplazar la tercera. El reinicio con cinco objetos previos cambia los IDs de red y permite resolver las tres claves en ambas direcciones. La clave es el número de plaza de 1 a 32 dentro de la base. La retirada de la instancia no borra la plaza configurada. Ocho pruebas de almacenamiento y flota pasaron cinco veces y las dos pruebas del dedicado de flota y asientos pasaron en 16,20 s.

## Posición y orientación de vehículos

`VehiclePoseReplicatesAllAxesAndPositionAcrossMixedViews` verifica el movimiento hasta (4, −1, 2), el paso de rumbo de 359,99 a 0,01 grados, entrada tardía, vuelta a cero y una sesión sin el campo. `VehicleRotationRequiresNegotiationAndValidAxes` rechaza valores y tipos incompatibles. `VehiclePoseAtMinimumBudgetEventuallyDeliversAllUncompressedEntities` recibe 64 entidades con crédito acumulado a 2048 bytes/s. Los tres casos pasaron dos veces y se verificó la compatibilidad con la Alpha 0.1.10 en ambos sentidos. CTest Windows superó 21/21 en 147,91 s.

## Velocidad autoritativa

`VehicleSpeedConvergesForMovingStoppedAndLateObservers` verifica 850, 15000 y 0 cm/s en la simulación, la llegada tardía y la conservación del rumbo en un cliente anterior. `VehicleSpeedRejectsUnsupportedFieldsAndOutOfRangeValues` rechaza 15001 cm/s, extensiones ausentes y una máscara incompleta. La vista sin comprimir de 64 entidades llega con el presupuesto mínimo. Los tres casos pasaron tres veces.

## Aceleración simulada

`VehicleAccelerationIntegratesDistanceAndClampsAtCruiseLimit` mide 2 m al primer segundo con 4 m/s² y 8 m acumulados tras otro segundo en veinte pasos. Desde 149 m/s con 2 m/s² se recorren 149,75 m en un segundo. Cien pasos de 10 ms a 1 cm/s² recorren 5 mm. Se rechazan tiempos, aceleraciones y posiciones fuera de límites. Cuatro casos pasaron cinco veces. Este modelo plano del adaptador simulado se activa mediante la API de simulación.

## Rumbo y trayectoria

`SteeringFollowsAuthorizedCardinalStepsAndKeepsOtherAxes` comprueba que un observador sigue los cuatro tramos de 0,5 m, con rumbos 90, 180, 270 y 0 grados y regreso al origen. Se rechaza el intento de movimiento del pasajero y un rumbo fuera del rango. La interfaz conserva la actualización de posición para adaptadores sin orientación. Cinco pruebas de autoridad, aceleración, relevo y dirección pasaron cinco veces.

## Frenado simulado

`BrakingStopsAtZeroWithoutReverseOrResidualTravel` parte de 10 m/s al este. Al frenar a 5 m/s² durante un segundo llega a 7,5 m con 5 m/s. La segunda frenada a 10 m/s² agota la velocidad en medio segundo y termina a 8,75 m. Repetir la operación conserva la posición. La prueba rechaza cuatro entradas inválidas. Cuatro casos de cinemática y réplica pasaron cinco veces.

## Encendido y apagado

`EngineTransitionsReplicateAndAllowBrakingWhileOff` confirma la inercia a 4 m/s, la negativa a acelerar, el frenado y el reencendido con dos observadores. `StoppedEngineReconcilesDriverWithoutMovingOrDroppingSession` mantiene la primera posición, corrige la predicción y permite el siguiente paso tras encender sin cambiar de sesión. Cinco repeticiones con dirección suman 15 casos superados.

## Consumo y reposición

`FuelConsumptionAndRefillConvergeWithoutOverflow` usa veinte pasos de medio metro para vaciar el último mililitro. Dos clientes observan el apagado, el rechazo del encendido en vacío y el reinicio con 60000 ml. La API requiere motor apagado y velocidad cero para repostar. Rechaza valores negativos y excesos. Siete casos de dinámica, protocolo y red pasaron cinco veces. El consumo y la capacidad son parámetros de simulación de VIMP.

## Daño de vehículos

`VehicleDamageClampsAndDisablesOnlyTheAffectedEngine` rechaza −1 y 101, suma 49 y 70 con tope de 100, impide reencender o acelerar y conserva el segundo vehículo intacto. El observador inicial y el tardío concuerdan en el estado final. Cinco casos de daño, consumo, encendido y velocidad pasaron cinco veces.

## Puertas independientes

`VehiclePartsDoorsReplicateIndependently` abre la delantera izquierda y después la trasera derecha. Dos observadores comprueban el cierre por separado y mantienen el vehículo vecino intacto. La API rechaza el índice 4 y los objetos sin puertas. Tres pruebas pasaron cinco veces.

## Ventanas independientes

`VehiclePartsWindowsReplicateIndependently` comprueba la secuencia 1, 9, 8 y 0 de la máscara, la entrada tardía y el rechazo de índices fuera del vehículo. Junto con puertas, combustible y daño se completaron 20 ejecuciones.

## Luces y autoridad

`DriverLightsRequireCurrentSeatAndRejectPreviousOwner` confirma que el conductor enciende la luz de cruce ante otro cliente. El observador y el antiguo titular tras bajar reciben una negativa. `VehiclePartsLightsReplicateIndependently` cubre cambios independientes y entrada tardía. Seis pruebas pasaron cinco veces. La operación está disponible en el servidor, sin comando de usuario añadido.

## Estado de las ruedas

`VehiclePartsWheelsReplicateIndependently` verifica las cuatro ruedas con dos observadores y otro vehículo intacto. Rechaza una quinta rueda, una máscara de 16 y un objeto ajeno. Pasaron 35 ejecuciones del filtro inicial y otras 12 con la cobertura ampliada a todos los índices en puertas, ventanas, luces y ruedas.

## Componentes instalados

`VehiclePartsComponentsReplicateIndependently` añade y retira cada opción ante dos clientes, comprueba el segundo vehículo sin cambios y rechaza índices o máscaras inválidos. Los ocho casos de componentes, luces, ruedas, ventanas, puertas, combustible y daño pasaron cinco veces. La prueba verifica el estado replicado, sin modelos visuales.

## Pintura y acabado

`VehicleCustomizationKeepsComponentsAndProjectsOlderSpeedView` confirma el color 1267ab y acabado perlado en dos clientes. Un tercer cliente limitado a rapidez mantiene 200 cm/s. Se rechazan el color de 25 bits y el acabado 256 y se verifica el restablecimiento de ambos valores. Doce pruebas de réplica y protocolo pasaron tres veces.

## Conducción exclusiva

`VehicleControlIsExclusiveAndKeepsServerPositionAcrossDrivers`, `MovementOwnershipRejectsAnotherSessionsInputAndPreservesDriver`, `SteeringFollowsAuthorizedCardinalStepsAndKeepsOtherAxes` y `DriverLightsRequireCurrentSeatAndRejectPreviousOwner` pasaron cinco veces con la dinámica actual. Las órdenes de otra sesión, un pasajero o un anterior titular no permiten tomar el control del vehículo.

## Pasajeros en marcha

`vimp-vehicle-seating-smoke` pasó en 4,72 s. `DynamicPassengersFollowTheCarAndAConnectionDropFreesTheirSeat` confirma el avance de los avatares junto al coche. `NarrowSnapshotKeepsPassengerAndVehicleBeyondTheLowestIds` y `VehicleSeatsAndMovementRecoverAfterABriefTransportOutage` comprueban que la posición se conserva con una vista limitada y tras pérdida de transporte. Tres repeticiones completas.

## Capacidad y liberación de asientos

`DynamicPassengersFollowTheCarAndAConnectionDropFreesTheirSeat` asigna 1, 2 y 3, rechaza al cuarto pasajero y le concede la plaza 2 después de una baja. `SilentDriverTimeoutReleasesAvatarSeatAndCapacity` y `ConcurrentSeatClaimsAndDisconnectPreserveWorldInvariants` cubren caducidad y peticiones concurrentes. Cinco repeticiones de tres pruebas.

## Entrada y salida en una sesión

`DynamicDriverCanDriveExitWalkAndHandOffTheVehicle` conserva avatar y sesión. Se validaron además el avatar reservado del conductor inicial, la confirmación de pasos pendientes y la negativa por distancia tridimensional sin pérdida de sesión. Cuatro casos de red pasaron cinco veces.

## Traspaso de conducción

`AuthorityHandoffKeepsPassengerAndSeparatesFormerDriversInput` mantiene al pasajero y separa el paseo del antiguo conductor de la nueva trayectoria. `DriverLightsRequireCurrentSeatAndRejectPreviousOwner` impide que el anterior titular apague la luz. Con relevo voluntario y desconexión simultánea se verificaron cuatro casos cinco veces.

## Guardado integral de flota

`RestoresAllFleetFieldsAndRejectsInvalidReplacement` verifica los 14 campos y los cambios sin movimiento. `UpgradesPositionOnlyDatabaseWithoutChangingCoordinates` conserva los datos de la primera versión. Ocho pruebas SQLite pasaron tres veces. `vimp-vehicle-fleet-smoke` comprobó rumbos de 90 grados, reinicio de dos vehículos y conservación de pintura y componentes diferenciados al conducir nuevamente. Junto a la prueba de asientos pasó en 16,19 s. La [migración](ADAPTER.md) es de versión 1 a 2.

## Recuperación tras interrupción

`interrupt_fleet_write` termina el proceso auxiliar con dos modificaciones sin confirmar y comprueba que quedó un diario de reversión en la base temporal. El dedicado vuelve a abrirla, conserva los datos confirmados y supera `PRAGMA integrity_check`. Dos ciclos completos pasaron en 22,88 s. `RejectsCorruptFleetFieldsEvenOutsideActiveSlots` rechaza daño fuera de rango y motor encendido sin combustible. Las nueve pruebas de almacenamiento pasaron tres veces.

## Abandono configurable

`AbandonmentWaitsForLastPassengerAndPreservesUnusedVehicles` mantiene el vehículo 250 ms con pasajero tras desconectar al titular, supera el umbral de 160 ms y solo inicia la cuenta cuando baja el último ocupante. La otra plaza sin uso sigue activa. Cinco casos de abandono, caducidad, reservas y permanencia pasaron tres veces. La política retira la instancia activa y conserva la configuración persistente.

## Creación idempotente por plaza

`RepeatedFleetCreationAndRestoreKeepOneLiveVehiclePerSlot` retira el vehículo intermedio, agota la capacidad y reintenta tras liberar espacio. Cien solicitudes devuelven el mismo identificador activo, la posición y la pintura originales. La lista sigue ordenada con tres unidades. Cuatro pruebas de creación, retirada y restauración pasaron cinco veces. El registro de la flota del servidor sigue realizándose antes del arranque.

## Interpolación de vehículos

`VehicleBlendsShortestArcAndHoldsDiscretePartsUntilArrival` compara cien muestras intermedias entre 359 y 1 grados, el sentido contrario en cabeceo, balanceo, velocidad y avance de diez metros. Las puertas cambian al llegar al estado final. Once casos de interpolación, red y protocolo pasaron tres veces.

## Predicción tras pérdida de red

`DrivingPredictionCorrectsAfterLostInputAndDelayedEngineStop` acumula dos órdenes durante 120 ms sin transporte. El cliente predice 500 mm por eje y el servidor apaga el motor antes de recibirlas. Con 40 ms de retardo, la segunda confirmación corrige ambos ejes a cero y la tercera acepta el desplazamiento al oeste tras reencender. La sesión permanece activa. Cuatro casos pasaron cinco veces.

## Control simultáneo del volante

`ConcurrentSeatClaimsAndDisconnectPreserveWorldInvariants` pasó 25 veces consecutivas. En cada ejecución se enviaron dos solicitudes de conductor y una de pasajero antes del sondeo. Hubo un conductor aceptado, un rechazo por ocupación y un pasajero. La desconexión del ganador permitió al otro tomar el volante sin desplazar al pasajero.

## Colisión contra vehículo estacionado

`SweptCollisionStopsAtContactAndReplicatesDamageOnce` usa dos volúmenes esféricos de radio 1 m a 10 m entre centros. A 20 m/s no hay contacto a 399 ms. Al ensayar un segundo el vehículo se detiene a 8 m y un cliente observa 40 puntos de daño en ambos. El segundo intento no duplica el impacto y un tercer vehículo elevado queda intacto. Tres casos de frenado, daño y contacto pasaron cinco veces.

## Estados físicos simulados

`VehicleMotionTransitionsPreserveInertiaUntilBraked` verifica los estados del adaptador, incluida una velocidad residual inferior a 1 cm/s. Al inutilizar el motor a 5 m/s, el coche avanza otros cinco metros en un segundo sin impulso. Frenar hasta cero activa el estado de avería y retirar el vehículo borra el acceso al estado. Cuatro pruebas pasaron cinco veces.

## Alcance del simulador de vehículos

La [matriz de vehículos](ADAPTER.md#alcance-de-la-simulación-de-vehículos) identifica las pruebas de S09-01 a S09-30 y las dependencias de cada grupo. El modelo físico se ejecuta a través de la API simulada. La conducción por red conserva sus pasos y reconciliación. Compilación Windows MinGW, compatibilidad en ambas direcciones con la Alpha 0.1.10 y 21/21 pruebas CTest en 151,75 s.

## Lua en el dedicado

`vimp-resource-profile-smoke` ejecuta el escenario del puerto y verifica cuatro entidades y movimiento en un cliente observador. `vimp-resource-storage-smoke` comprueba el recorrido de persistencia desde Lua. Ambas pruebas pasaron en 6,21 s en Windows. [Contrato del servidor](SCRIPTING.md).

## Lua en el cliente

`ClientScriptRunsCommandsWithNoWorldOrPrivateStorage` registra un comando en el cliente, recibe su argumento y confirma que no tiene tablas world, storage, io ni os. Comprueba que el objeto inicial de la simulación conserva su ID y posición. Junto con `LoadsOnlyTheLocalSideAndLimitsNetworkTopics` pasó cinco veces.

## Carga de Lua compartido

`SharedModulePrecedesEachSideAndStartWithIndependentState` obtiene shared1, server2, start3 en el dedicado y shared1, client2, start3 en el cliente. El contador privado se inicia en cada VM. Tres casos de orden de dependencias, carga y ámbitos pasaron cinco veces.

## Orden del planificador Lua

`SchedulerOrdersOverdueWorkByDeadlineThenRegistration` registra primero el plazo largo. Un tick que cruza tres vencimientos ejecuta on_tick, los dos de 100 ms por orden de alta y el de 300 ms. Las pruebas de orden, cancelación y saturación pasaron cinco veces.

## Corrutinas de Lua

`CoroutineRetainsLocalsAndDefersNestedWorkAcrossWaits` conserva el contador de 41 a 42, respeta la espera de 200 ms y la cesión de un tick, aplaza una tarea anidada y ejecuta el temporizador capturado cuando la corrutina ya terminó. Cuatro pruebas pasaron cinco veces.

## Turnos cooperativos

`CooperativeThreadsRotateFairlyWithoutBlockingTickOrTimers` verifica el rechazo de la tarea 17, las 16 iniciadas tras cuatro ticks, las 16 terminadas tras ocho, un temporizador en el segundo y una nueva tarea en el noveno. `CooperativeWatchdogInterruptsRunawayTaskAfterYield` interrumpe el bucle al reanudar y libera el objeto creado. Cuatro casos pasaron diez veces.

## Activación y cancelación de temporizadores

`ReadsTypedSettingsAndRunsCancellableOneShotTimers` comprueba que la primera cancelación tiene éxito y repetirla falla. Un temporizador anidado espera su plazo y el cancelado no se ejecuta. `SpreadsExpiredTimersAcrossTicksAndCapsPendingWork` comprueba el límite y reparto por tick. Cinco pruebas de temporizadores y corrutinas pasaron cinco veces.

## Cancelación y entrega asíncrona

`SuspendedTaskCancellationIsLocalAndCannotCancelRunningSelf` cancela una tarea suspendida sin afectar la del otro recurso con el mismo ID. `IgnoresPendingStorageResultAfterResourceRestart` descarta el resultado de otro ciclo de vida. Ambos pasaron cinco veces. La batería SQLite y `vimp-resource-storage-smoke` pasaron en 2,35 s con resultados tipados y persistencia por recurso.

## Eventos locales tipados

`RoutesTypedEventsOnlyToDirectDependencies` comprueba origen y destino de un booleano falso, número y texto. Rechaza eventos a una dependencia indirecta, al propio recurso y argumentos inválidos. `DefersIncomingEventsAndBoundsQueueAndDispatch` comprueba la cola y el reparto por tick. Diez ejecuciones correctas.

## Ida y vuelta de Lua por red

`LuaNetworkRoundTripIdentifiesSenderAndOnlyRepliesToRequester` envía 21 a través de net.send hacia la sesión 0. La VM del servidor recibe la identidad asignada por el transporte y la devuelve al solicitante. La VM local recibe el origen 0 y el otro cliente no recibe respuesta. Los tres casos de negociación, pérdida y entrega dirigida pasaron cinco veces.

## Resultados por solicitante

`RoutesConcurrentCallbacksAndErrorsToOriginalCaller` pasó cinco veces. Dos consumidores obtienen tres respuestas cada uno, incluido no_result, sin cruces ni invocaciones del manejador genérico. Un método ausente se rechaza al solicitarlo.

## Contrato de exports

`CommandsInvokeDependencyExportsInLaterTicks` y `RoutesConcurrentCallbacksAndErrorsToOriginalCaller` pasaron cinco veces. Se rechazaron proveedor ajeno y método inexistente, se entregaron 12 y nil por la ruta original y se comprobó la ruta con callback.

## Comandos por contexto

`ClientScriptRunsCommandsWithNoWorldOrPrivateStorage` y `CommandsInvokeDependencyExportsInLaterTicks` pasaron cinco veces. El cliente ejecuta show ready sin acceso al mundo o almacenamiento. En servidor se rechazan comando sin registro y argumento de 129 bytes, y echo se difiere al turno siguiente.

## Estado replicado con autorización

`ReplicatesBagOnlyToAuthorizedSession` y `LuaNetworkRoundTripIdentifiesSenderAndOnlyRepliesToRequester` pasaron cinco veces en red local. Dos sesiones, lectura inicial 21 y cambio a 42 solo para la suscrita, sin entrega de 43 tras la baja. Se rechazan escrituras desde el cliente y eventos entrantes con el prefijo reservado en servidor.

## Serialización de valores Lua

`RoundTripsBoundedValuesInReliableResourceEvents` conserva booleanos, número, texto vacío, binario y 128 bytes. Rechaza truncamientos, infinito, 129 bytes, sesión nula y nombre inválido. Cinco repeticiones correctas en Windows.

## Aislamiento de errores en ejecución

`StopsDependentsOnTickFailureAndKeepsIndependentResources` registra el nombre del origen y su dependiente en orden. El recurso independiente sigue activo con su objeto. Cinco repeticiones correctas en Windows.

## Watchdog de Lua

`StopsAnInfiniteTickAndRemovesItsObjects` y `CooperativeWatchdogInterruptsRunawayTaskAfterYield` interrumpen bucles en el tick y tras reanudar una tarea. Se libera el objeto propio. Cinco repeticiones correctas en Windows.

## Presupuesto por turno

`ResetsBudgetBetweenTicksAndRejectsOversizedFiniteWork` completó veinte turnos de 2000 iteraciones y detuvo el de 100000 con budget exceeded en cinco repeticiones. El hook comprueba cada 1000 instrucciones, con límite de 25 comprobaciones o 5 ms.

## Recuperación tras agotar memoria

`HeapExhaustionReleasesMemoryAndAllowsRestart` y `RejectsBytecodeMalformedScriptsAndMemoryExhaustion` pasaron cinco veces. El pico queda dentro de 2 MiB, el consumo activo vuelve a cero y un nuevo script ejecuta su primer turno.

## Aislamiento de máquinas Lua

`SuspendedTaskCancellationIsLocalAndCannotCancelRunningSelf`, `ExposesOnlyTheSettingsOfTheRunningResource` y `StopsDependentsOnTickFailureAndKeepsIndependentResources` aíslan las tareas, ajustes y fallos de recursos independientes. Cinco repeticiones correctas en Windows.

## Permisos efectivos de scripts

`EnforcesOwnershipAndProvidesNoFileOrProcessAPIs`, `RoutesTypedEventsOnlyToDirectDependencies` y `ClientScriptRunsCommandsWithNoWorldOrPrivateStorage` restringen mundo, módulos, rutas de eventos y almacenamiento. Cinco repeticiones correctas en Windows.

## Perfilado por recurso

`ctest --preset windows-mingw -R resource-profile` pasó en 4,27 s. `tests/resource_profile_smoke.py` exige muestras crecientes en ambos recursos, máximo de tiempo positivo dentro del total y memoria actual positiva dentro del pico, con un cliente conectado.

## Diagnóstico de fallos Lua

`DiagnosticsIdentifyResourceSourceAndLineWithoutStoppingNeighbor` pasó cinco veces. El registro identifica broken, resource línea 2 y missing_function dentro de 240 bytes. El vecino sigue ejecutando su tick.

## Recarga en ejecución

`LiveReloadSwapsSubscriptionsAndRollsBackFailedStart` e `IgnoresPendingStorageResultAfterResourceRestart` pasaron cinco veces. La sesión 7 conserva el evento encolado al fallar el arranque y solo acepta el nuevo tema tras confirmar. Se comprueban objetos, envío y generación.

## Registro de eventos de red

`LoadsOnlyTheLocalSideAndLimitsNetworkTopics` y `LiveReloadSwapsSubscriptionsAndRollsBackFailedStart` comprueban net.listen, su límite y el rechazo de temas que dejaron de estar declarados. Cinco repeticiones correctas en Windows.

## Alta de manejadores

`RegisteredHandlersRunOncePerMatchingEvent` pasó cinco veces con dos eventos, dos funciones iniciales, una de otro tema y otra registrada durante la entrega. Esta última solo recibe el segundo evento.

## Retirada de manejadores

`RemovesOnlySelectedHandlerEvenDuringDelivery` y `RegisteredHandlersRunOncePerMatchingEvent` pasaron cinco veces. La primera función se retira a sí misma y a la segunda. La baja repetida falla y la tercera sigue recibiendo ambos eventos.

## Entrega de argumentos locales

`RoutesTypedEventsOnlyToDirectDependencies` y `RegisteredHandlersRunOncePerMatchingEvent` validan origen, tema y argumento booleano, numérico o de texto. Cinco repeticiones correctas en Windows.

## Petición Lua al servidor

`LuaNetworkRoundTripIdentifiesSenderAndOnlyRepliesToRequester` recibe en servidor el valor 21 y la sesión asignada al remitente mediante net.send con destino 0. Cinco repeticiones correctas en Windows.

## Respuesta dirigida al cliente

`LuaNetworkRoundTripIdentifiesSenderAndOnlyRepliesToRequester` y `ReplicatesBagOnlyToAuthorizedSession` confirman entrega al destino y ausencia de tráfico de recurso en el segundo cliente. Cinco repeticiones correctas en Windows.

## Argumentos de comandos Lua

`CommandsInvokeDependencyExportsInLaterTicks` y `ClientScriptRunsCommandsWithNoWorldOrPrivateStorage` reciben calculate con try y show con ready en sus contextos respectivos. Cinco repeticiones correctas en Windows.

## Inicio de trabajo cooperativo

`CooperativeThreadsRotateFairlyWithoutBlockingTickOrTimers` comprueba threads.create y el reparto entre 16 tareas sin impedir el tick ni los temporizadores. Cinco repeticiones correctas en Windows.

## Espera cooperativa

`CoroutineRetainsLocalsAndDefersNestedWorkAcrossWaits` conserva variables locales, difiere una tarea anidada y respeta threads.wait en tiempo simulado. Cinco repeticiones correctas en Windows.

## Ejecución al vencer el plazo

`SchedulerOrdersOverdueWorkByDeadlineThenRegistration` y `ReadsTypedSettingsAndRunsCancellableOneShotTimers` validan timers.after, vencimiento, orden y cancelación. Cinco repeticiones correctas en Windows.

## Resolución de exports publicados

`CommandsInvokeDependencyExportsInLaterTicks` y `RoutesConcurrentCallbacksAndErrorsToOriginalCaller` resuelven método por dependencia y nombre con respuesta diferida por consumidor. Cinco repeticiones correctas en Windows.

## Identificador decimal de sesión

`ExposesOnlyDecimalSessionIdentifierWithoutRounding` devuelve exactamente 18446744073709551615 como texto, nombre y ningún tercer dato en cinco repeticiones.

## Enumeración de jugadores

`EnumeratesCurrentSessionsWithoutStaleEntries` pasó cinco veces. La enumeración con players.count y players.get pasó de dos sesiones a una y luego a ninguna, sin entradas residuales.

## Nombre por sesión

`ResolvesNameBySessionInsteadOfOrdinal` y `ReplicatesBagOnlyToAuthorizedSession` pasaron cinco veces. La sesión 42 devuelve Two y después nil al salir. Se rechazan ordinal, ceros iniciales y sufijo.

## Latencia por sesión

`PingPongMeasuresBothDirections` y `ReportsOnlyAvailableSessionLatency` pasaron cinco veces. La muestra de red coincide con la sesión del cliente. Lua distingue 2,5 ms, sesión sin muestra y sesión ausente.

## Lectura de coordenadas

`ReadsCoordinatesOnlyForOwnedHandles` pasó cinco veces. El handle inexistente devuelve nil y el propio devuelve 1,5, −2 y 3 en ese orden.

## Actualización de coordenadas

`UpdatesItsOwnWorldObjectAndCleansUpOnStop` y `EnforcesOwnershipAndProvidesNoFileOrProcessAPIs` comprueban el desplazamiento a x=1,25 y el rechazo del handle ajeno sin modificar la entidad inicial. Cinco repeticiones correctas en Windows.

## Existencia de entidades

`DistinguishesRemovedHandlesFromReusedSlots` pasó cinco veces. Tras reutilizar una plaza, solo el handle nuevo es válido. El anterior no permite consultar ni retirar la entidad.

## Vehículos de recursos Lua

`SpawnsVehiclesThroughAdapterWithinSharedQuota` y `UpdatesItsOwnWorldObjectAndCleansUpOnStop` pasaron cinco veces. Un vehículo y tres objetos consumen las cuatro plazas. Coordenadas infinitas son rechazadas al crear y mover, sin detener la VM.

## Retirada de entidades propias

`DistinguishesRemovedHandlesFromReusedSlots`, `SpawnsVehiclesThroughAdapterWithinSharedQuota` y `EnforcesOwnershipAndProvidesNoFileOrProcessAPIs` validan baja única, rechazo del handle vencido y limpieza al parar la VM sin alterar la entidad del anfitrión. Cinco repeticiones correctas en Windows.

## Propietario de red vigente

`LuaOwnerTracksLiveDriverHandoff` pasó cinco veces. Un vehículo creado por Lua y registrado en la flota del anfitrión pasa de servidor a conductor, vuelve al servidor y pasa al segundo conductor. Handle desconocido devuelve nil.

## Semántica de State Bags

`ReplicatesBagOnlyToAuthorizedSession` comprueba state.set, state.get, lectura inicial, actualización, baja y rechazo de suplantación. El cliente conserva el último valor al darse de baja. Cinco repeticiones correctas en Windows.

## Alcance técnico de Lua

La [matriz de Lua](SCRIPTING.md#matriz-técnica-de-lua-del-bloque-2) recorre los 22 IDs consecutivos del 25 al 46, comprobados contra la lista. Separa transporte, ejecución, sesiones y mundo simulado, con las restricciones de cada llamada.

## Contratos del mundo simulado

Se cotejaron [contratos de mundo](ADAPTER.md#contratos-de-mundo-para-recursos-lua) con `adapters/interface/game_adapter.hpp`, `engine/core/player_roster.hpp` y los enlaces de ScriptRuntime. La autoridad de movimiento procede del servidor y la vigencia del adaptador.

## Pruebas de contratos de mundo

`Adapter.EntityUpdatesAndEventsAreReal`, `AdapterRestartInvalidatesEarlierReferences`, `ReplicatesAuthoritativeMovementThroughAnAlternateWorldAdapter`, `SpawnsVehiclesThroughAdapterWithinSharedQuota`, `DistinguishesRemovedHandlesFromReusedSlots`, `ReadsCoordinatesOnlyForOwnedHandles` y `LuaOwnerTracksLiveDriverHandoff` cubren adaptador alternativo, reinicio, creación, consulta, baja y autoridad. Cinco repeticiones correctas en Windows.

## Reproducción de la matriz Lua

El [filtro reproducible](SCRIPTING.md#reproducción-de-la-matriz) pasó 47 casos de cuatro grupos en cada una de cinco iteraciones con Windows MinGW. Las filas 25 a 46 remiten al caso concreto de cada operación. La validación del mundo se limita al adaptador simulado.

## Inventario del bloque 02

Desde `9ee85a3` se revisaron 64 archivos fuera de docs, siete nuevos y 57 modificados, sin bajas. `git diff --name-status 9ee85a3` permite reconstruir el inventario. CMake incorpora el checkpoint con SQLite, pruebas específicas y dos bancos. CI amplía los sanitizadores y artefactos. La revisión restauró la firma pública EventSink de cuatro argumentos, separando la ruta con ID. `PreservesFourArgumentEventSinkWithoutLosingCallbackIds` y la matriz ampliada a 48 pruebas pasaron en cinco iteraciones.

## Procedencia del bloque 02

`git diff --exit-code 9ee85a3 -- vcpkg.json cmake THIRD_PARTY.md THIRD_PARTY_NOTICES.md` confirmó que se conservan manifiesto, receta MIT y avisos. Las cabeceras adicionales usan biblioteca estándar y paquetes existentes. Sin código externo nuevo incorporado al árbol. Se mantienen [procedencia](../THIRD_PARTY.md) y [avisos](../THIRD_PARTY_NOTICES.md). El repositorio no declara licencia general.

## Correcciones de la revisión de Lua

La revisión de `1672bf6` detectó dos defectos. El acceso a argumentos usa
la pila de la tarea que creó el valor. La copia de estado validada se
actualiza independientemente del cupo de eventos. Se ejecutaron 20 veces
`ResumedThreadReadsAndWritesOnItsOwnLuaStack` y
`AppliesServerStateEvenWhenEventQueueIsFull`. Se conservaron texto, número
y false al reanudar. Con 16 eventos en espera se mantuvo el rechazo del
evento 17 y del emisor ajeno, y se aceptó el estado del servidor.

## Compilación del bloque 02

Revisión `46300dae8e47b77d7d5d3223d244894201a5ee1b`, [ejecución 49491371574](https://github.com/ROCLIC/VIMP/actions/runs/49491371574).
Compilación C++23 completada en [Windows Server 2022 con MSVC](https://github.com/ROCLIC/VIMP/actions/runs/49491371574/job/152358602533)
y [Ubuntu 24.04](https://github.com/ROCLIC/VIMP/actions/runs/49491371574/job/152358602048).
En Linux también se configuró y compiló la variante con sanitizadores.
En Windows local se ejecutó `cmake --build --preset windows-mingw --parallel 4`.

## Pruebas del bloque 02

Misma [revisión de CI](https://github.com/ROCLIC/VIMP/actions/runs/49491371574).
Windows MSVC 21/21 en 150,02 s y Ubuntu Release 20/20 en 136,82 s.
En Ubuntu, ASan y UBSan pasaron 3/3 en 54,15 s (núcleo, protocolo y almacenamiento).
La prueba de launcher se ejecuta en Windows. Windows MinGW local pasó
21/21 en 152,35 s con `ctest --preset windows-mingw --output-on-failure`.
Los XML locales registran 273 casos en vimp-tests, 63 en protocolo
(también incluidos en el principal) y cuatro de SQLite aislados.
Cero fallos, errores o casos deshabilitados.

## Regresiones del bloque 02

La prueba cruzada con el paquete Alpha 0.1.10 en Windows cubrió cliente
anterior contra dedicado actual y cliente actual contra dedicado anterior.
Ambos completaron negociación, RTT, snapshot y desconexión limpia.
El [filtro Lua](SCRIPTING.md#reproducción-de-la-matriz) pasó cinco veces
con 50 pruebas por iteración, incluidos los dos casos añadidos tras la auditoría.
El [fallo anterior en Windows](https://github.com/ROCLIC/VIMP/actions/runs/49488403194/job/152348741336)
ocurrió al esperar confirmación de desconexión. En la revisión de cierre,
vimp-managed-smoke pasó en ambos sistemas de CI y en la suite local.
`ctest --preset windows-mingw -R '^vimp-managed-smoke$' --repeat until-fail:5`
pasó cinco veces más en 36,37 s. No se relajaron las aserciones y no se
reprodujo el fallo. La causa de aquella espera aislada sigue sin confirmarse.

## Revisión defensiva del bloque 02

Se revisaron los límites de fragmentos y deltas en world_assembly, sesión y
asiento al reanudar o mover en server, invalidación de handles y cuotas en
script_runtime, y las colas y transacciones de SQLite. La base de recursos
limita a ocho trabajos por recurso y ocho recursos con trabajo pendiente.
El recurso Lua dispone de 16 eventos ordinarios y reserva respuestas para
hasta ocho callbacks. Los cambios de estado comprueban origen y tipo antes
de aplicarse. Ver [correcciones](#correcciones-de-la-revisión-de-lua).
En Windows MinGW pasaron tres iteraciones de 44 pruebas de 11 grupos con
`--gtest_filter=*Rejects*:Protocol.RandomInputsStayBounded:*Exhaustion*:*Ownership*:*Watchdog*:*LiveReload*:*AppliesServerState*:*ResumedThread*:*Replayed*`.
Se cotejaron los sanitizadores de Linux en la misma revisión.
El alcance es local y simulado. La credencial de reanudación requiere
proteger el transporte y no sustituye la autenticación del servidor.

## Mediciones del bloque 02

[Carga final de 500 observadores](BENCHMARK_RESULTS.md#cierre-del-bloque-2-con-500-observadores).
La revisión candidata completó 1120 ticks sin incumplir plazos. Se cotejaron las
diez filas de [memoria S06-19](validation/s06-19-memory-ab.csv) con sus
dos revisiones originales. La mediana del pico privado pasó de 10.113.024 a
9.670.656 bytes y la mediana del p99 del tick de 2,666 a 2,745 ms.
Ver también [transporte](BENCHMARK_RESULTS.md#perfil-udp-con-cuatro-jugadores-inmóviles),
[estabilidad de la réplica](#estabilidad-en-el-límite-de-zona) y
[perfil Lua](#perfilado-por-recurso). Los tiempos de compilación y prueba
quedan asociados a los trabajos Windows y Ubuntu de G04.

## Documentación del bloque 02

Se cotejaron [arquitectura](ARCHITECTURE.md), [protocolo](PROTOCOL.md),
[mundo simulado](ADAPTER.md), [Lua](SCRIPTING.md) y [mediciones](BENCHMARK_RESULTS.md)
con la revisión auditada. Se actualizaron la ventana de PING, el reintento
negociado, el almacenamiento de flota y las reglas del prefijo de estado.
El adaptador documenta el esquema 2 y la necesidad de una copia previa si
se quiere volver al ejecutable de la Alpha con esquema 1.

## Trazabilidad del bloque 02

El [índice de revisiones](validation/block02-revisions.csv) contiene 178 IDs
únicos y 91 commits distintos. Se reconstruyó con
`git blame -l 46300da -- docs/BLOCK_02_CHECKLIST.md` sobre las filas
verificadas. Cada SHA está en `git rev-list 9ee85a3..46300da`.
La columna identifica la revisión de la fila de evidencia, que puede ser
posterior a la implementación. La [lista de requisitos](BLOCK_02_CHECKLIST.md)
vincula los escenarios, pruebas y mediciones. La [CI de cierre](https://github.com/ROCLIC/VIMP/actions/runs/49491371574)
corresponde a la última revisión técnica.

## Acta de cierre del bloque 02

15 de diciembre de 2026 · **BLOCK COMPLETED — 100% VERIFIED**

| Apartado | Requisitos originales | Verificados | Pendientes | Bloqueados |
|---|---:|---:|---:|---:|
| S06 Arquitectura | 24 | 24 | 0 | 0 |
| S07 Red | 33 | 33 | 0 | 0 |
| S08 Sincronización | 40 | 40 | 0 | 0 |
| S09 Vehículos | 31 | 31 | 0 | 0 |
| S10 Lua | 50 | 50 | 0 | 0 |
| **Total del bloque 2** | **178** | **178** | **0** | **0** |

[Lista del bloque](BLOCK_02_CHECKLIST.md) · 12/12 controles · 0 implementaciones
parciales en el alcance definido. El bloque 3 conserva su inventario sin iniciar.

El dedicado mide el tick completo y limita el trabajo de red y de recursos.
Se verificaron la reanudación negociada, la reconciliación de movimiento,
la relevancia espacial y la réplica de entidades. La flota simulada admite
conductor, tres pasajeros, cambios de asiento, relevo de conductor y persistencia.
Lua incorpora tareas cooperativas, callbacks dirigidos, estado por suscripción,
recarga local y consultas de sesión y mundo. La [matriz de 22 operaciones](SCRIPTING.md#matriz-técnica-de-lua-del-bloque-2)
delimita lo comprobado. El entorno es el simulador de VIMP con sus clientes
y dedicado. La integración con GTA VI queda fuera de esta verificación.

La [revisión técnica](https://github.com/ROCLIC/VIMP/commit/46300dae8e47b77d7d5d3223d244894201a5ee1b)
acumula 102 commits de ROCLIC desde el cierre anterior.
[Comparación de código](https://github.com/ROCLIC/VIMP/compare/9ee85a3...46300da)
· [revisiones por requisito](validation/block02-revisions.csv)
· [procedencia sin incorporaciones externas nuevas](#procedencia-del-bloque-02).
El acta añade únicamente documentación y evidencia.

[Compilaciones](#compilación-del-bloque-02) y [pruebas](#pruebas-del-bloque-02)
aprobadas en Windows MSVC y MinGW, Ubuntu Release y sanitizadores de Linux.
La [prueba de integración](#regresiones-del-bloque-02) incluye la Alpha 0.1.10.
En el [banco de carga](#mediciones-del-bloque-02) se confirmaron los 2500
cierres de las cinco ejecuciones locales de 500 observadores.
La [auditoría independiente](#auditoría-independiente-del-bloque-02) aprobó
la corrección de la pila Lua y de la recepción de estado con cola llena.
Se restauró además el contrato EventSink de cuatro argumentos.
El control reproducible es `python scripts/check_blocks.py --close 2`.

### Archivos del incremento frente a 9ee85a3

Se incluyen las evidencias del acta. 15 altas, 68 modificaciones y cero bajas.

| Cambio | Directorio | Archivos |
|---|---|---|
| Alta | `docs/validation` | `block02-46300da-500.csv`, `block02-revisions.csv`, `s06-19-memory-ab.csv`, `s06-22-memory-cycles.csv`, `s06-24-codec-ab.csv`, `s06-24-tick-phases.csv`, `s07-11-loss-recovery.csv`, `s07-31-udp-loopback.csv` |
| Alta | `engine/networking` | `clock_offset.hpp` |
| Alta | `server` | `world_checkpoint.cpp`, `world_checkpoint.hpp` |
| Alta | `tests` | `interest_bench.cpp`, `profile_udp.py`, `protocol_bench.cpp`, `resource_database_tests.cpp` |
| Modificación | `.` | `CMakeLists.txt` |
| Modificación | `.github/workflows` | `build.yml` |
| Modificación | `adapters/interface` | `game_adapter.hpp` |
| Modificación | `adapters/mock` | `mock_game_adapter.cpp`, `mock_game_adapter.hpp`, `mock_scenario.cpp`, `mock_scenario.hpp` |
| Modificación | `client` | `client.cpp`, `client.hpp`, `main.cpp` |
| Modificación | `docs` | `ADAPTER.md`, `ARCHITECTURE.md`, `BENCHMARK_RESULTS.md`, `BLOCK_02_CHECKLIST.md`, `BLOCK_STATUS.md`, `DEVELOPMENT.md`, `DEVELOPMENT_PROGRESS.md`, `NEXT_ACTIONS.md`, `PROTOCOL.md`, `SCRIPTING.md`, `VERIFICATION_REPORT.md` |
| Modificación | `engine/core` | `config.cpp`, `config.hpp`, `core.cpp`, `core.hpp`, `player_roster.hpp` |
| Modificación | `engine/entities` | `entity_store.cpp`, `entity_store.hpp`, `kind.hpp`, `types.hpp` |
| Modificación | `engine/networking` | `ping_tracker.hpp`, `runtime.cpp`, `runtime.hpp` |
| Modificación | `engine/protocol` | `protocol.cpp`, `protocol.hpp` |
| Modificación | `engine/resources` | `resource_database.cpp`, `resource_database.hpp`, `resource_manager.cpp`, `resource_manager.hpp` |
| Modificación | `engine/scripting` | `script_runtime.cpp`, `script_runtime.hpp` |
| Modificación | `engine/synchronization` | `interpolation.cpp`, `interpolation.hpp`, `positions.cpp`, `world_assembly.cpp`, `world_assembly.hpp` |
| Modificación | `server` | `main.cpp`, `server.cpp`, `server.hpp`, `status_file.cpp`, `status_file.hpp`, `vehicle_position_store.cpp`, `vehicle_position_store.hpp` |
| Modificación | `tests` | `cli_smoke.py`, `core_tests.cpp`, `directory_smoke.py`, `entity_tests.cpp`, `invite_smoke.py`, `load_dedicated.py`, `network_tests.cpp`, `position_tests.cpp`, `protocol_tests.cpp`, `resource_storage_smoke.py`, `resource_tests.cpp`, `script_tests.cpp`, `vehicle_fleet_smoke.py`, `vehicle_position_store_tests.cpp`, `world_assembly_tests.cpp` |

## Auditoría independiente del bloque 02

**Auditoría independiente bloque 02** `APPROVED` `46300dae8e47b77d7d5d3223d244894201a5ee1b`

La segunda revisión técnica independiente abarcó S06–S10. Se revisaron
las referencias a pruebas y comparaciones, rutas de sesión, persistencia,
replicación, autoridad y Lua. La primera pasada sobre `1672bf6` detectó
dos defectos de Lua. El revisor cotejó las [correcciones](#correcciones-de-la-revisión-de-lua)
y las pruebas de regresión en `46300da` y aprobó esa revisión sin otros
impedimentos en el alcance simulado. La auditoría fue estática y documental.
La compilación, ejecución y comprobación de resultados se registran por
separado en G04–G08. La aprobación se limita al código de ese SHA.

## Provider validation

Release Windows LLVM MinGW, 26 December 2026. The three cases in `vimp-tests --gtest_filter=Adapter.*` passed. CTest passed all six selected suites in 98.43 s with `-R "^vimp-(vehicle-.*|cli-smoke|scenario-smoke|storage-tests|tests)$"`. The build exercises the provider through both empty and demo startup. Scope includes interrupted initialization, exception cleanup, vehicle state, storage and seating. [Provider API](ADAPTER.md#dedicated-provider-lifecycle).

## Rate validation

The Release build for 11b5fb6 passed `vimp-scale-smoke`, `vimp-load-bots`, `vimp-load-zones` and `vimp-load-dedicated` in 25.14 s. The synchronized harness now checks reported rates, rejects mismatched groups and preserves old 30 Hz worker compatibility. [Capacity measurements](BENCHMARK_RESULTS.md#paired-simulation-rates).

## Account and region acceptance

`ctest --test-dir build/windows-mingw -R "^vimp-(launcher-.*|directory-.*)$" --output-on-failure` passed 6/6 in 37.76 s. The first new test attempted WM_GETTEXT on a protected control and Windows rejected the read. The test now verifies the exact length before clearing and zero afterwards without extracting secret text. The 21-control traversal includes the new masked field, action and region filter. CLI testing confirmed the code file is private, silent and not overwritten. [Directory tests](../tests/directory_contract.py) exercise expiry, rotation, wrong account, concurrent redemption, revocation and profile preservation. [Launcher tests](../tests/launcher_account.py) exercise registration, recovery, login and logout. [Region combinations](../tests/launcher_catalog.py) include occupancy and missing metadata.

## Private admission

Windows Release passed 10/11 selected suites on the first run. The browser detected a changed audit label. Restoring the original label preserved the assertion. The rerun of panel-browser, panel-lifecycle and managed-smoke passed 3/3 in 74.17 s. All eleven selected suites have passing results. [Managed smoke](../tests/managed_smoke.py) checks private roles, scope, empty restriction, case normalization, duplicate writes, pre-issued tickets, active removal, suspension precedence and restart. [Browser](../tests/panel_browser.py) checks all four list actions and the previous suspension workflow. [Refresh semantics](SECURITY.md#managed-admission-policy).

## Client adapter validation

Windows Release passed 10/10 native cases using `Adapter.*:NetworkTest.ClientAdapter*:NetworkTest.ActorActions*:NetworkTest.WorldClock*:NetworkTest.Weather*:NetworkTest.Environment*`. A connected test display receives a player, paused clock, rain and environment, rejects an invalid direction and verifies the first valid sequence at the authoritative world. Invalid event batches preserve the previous transform. See [core tests](../tests/core_tests.cpp) and [network tests](../tests/network_tests.cpp).

## Attachment validation

Windows Release passed 15/15 cases in 4.664 s with `*Attachment*:WorldAssembly.*:NetworkTest.VehiclePose*`. This includes mixed negotiated clients, hidden parent, removal, re-entry, late join, expiry of IDs, detached deltas, malformed graphs, and a 64-entity view at 2048 bytes/s with all fields and no compression. [Implementation scope](ADAPTER.md#server-owned-attachments).

## Runtime contract validation

The Windows Release binary passed 62/62 cases in 421 ms with `--gtest_filter=ResourceTest.*:ScriptRuntime.*`. The new ownership case starts, ticks, stops and restarts a Lua instance through IResourceRuntime and verifies that destroying the interface releases its owned entities. The [extension plan](RESOURCE_SYSTEM.md#adding-another-language) explicitly leaves additional language engines unimplemented.

## Directory recovery

The [integration test](../tests/directory_smoke.py) passed locally with two HTTP services and separate SQLite databases. It first exercises the live dedicated process, then uses explicit status fixtures to verify dual publication, failure of one process, restart using its existing database, offline removal and rejection of the first credential while the second service still updates. Configuration errors fail before publication. This covers discovery availability on loopback. It does not prove cross-host database or identity failover.

### Directory origin comparison

The independent review reproduced two equivalent loopback IPv6 spellings passing the origin comparison. The presence agent now compares parsed IP addresses and default ports. The extended directory test passed with both IPv6 representations rejected as duplicate destinations before publication. DNS aliases can still refer to the same infrastructure. Operators must verify that the two directories are independent.

## Functional review corrections

Independent review of 86d107a identified four gaps. [Directory comparison](#directory-origin-comparison) addresses the IPv6 case. The [substitute provider](../tests/network_tests.cpp) now implements IServerAdapter with simulated storage and its own drive boundary, testing refusal, pose, partial startup and teardown together. A new local movement regression failed before the correction with x = 1.00 instead of 1.25 for the carried prop. The client now translates attached objects with the predicted actor. [Playback tests](../tests/position_tests.cpp) present the same buffered frame with pending, denied and confirmed extension masks. All 16 targeted adapter, presentation, attachment and interpolation tests passed in 2.586 s. The live mixed-client tests exercise negotiation. The delayed-reply check is a deterministic presentation test.

## SDK package correction

The full regression run found a broken local link in the installed SDK manual. The installation now ships RESOURCE_SYSTEM.md. References to source and tests in that guide use repository URLs. The provenance test also checks the additional guide byte for byte and resolves its local links. A fresh Windows installation passed the expanded test. No existing check was removed.

## Windows regression for 3ee394d

The isolated Windows LLVM MinGW Release run passed 52/52 registered suites in 442.47 seconds. The [XML summary](validation/master-windows.json) retains individual timings, report hashes and all four [compatibility pairings](BLOCK_08_EVIDENCE.md#installed-sdk-and-compatibility). CTest rounded the suite XML time to whole seconds. Native executables reported 334 application cases, 68 protocol cases and 15 storage cases. The 68 protocol cases also ran in the application executable. Deduplication by suite and case yields 349 distinct native cases. The [pre-change run](validation/master-baseline.json) had 322, 66 and 15 respectively.

The installed manual link defect reproduced locally and on Linux in the previous revision. The corrected package now passes vimp-install-provenance-smoke. No test was disabled and no timeout was increased.

## Cross-platform verification of 3ee394d

[Windows local results](validation/master-windows.json) · [Remote reports, job IDs and checksums](validation/master-ci.json) · [Build and test](https://github.com/ROCLIC/VIMP/actions/runs/51952810181) · [Storage](https://github.com/ROCLIC/VIMP/actions/runs/51952810222) · [Native diagnostics](https://github.com/ROCLIC/VIMP/actions/runs/51952810217).

| Build | Passed / registered | Panel browser seconds | Distinct native cases |
|---|---:|---:|---:|
| Windows LLVM MinGW | 52 / 52 | 60.419 | 349 |
| Windows 2022 MSVC | 51 / 51 | 54.637 | 349 |
| Ubuntu 24.04 | 47 / 47 | 55.810 | 349 |
| Linux ASan and UBSan | 4 / 4 | outside the instrumented subset | 349 |

All three remote report archives matched their GitHub digests. The native case identities matched across all four configurations. No registered cases were skipped in the reported runs. The optional vimp-nui-types-smoke was registered locally. Linux additionally omits the four Windows launcher cases. The three provider jobs and the separate native diagnostics job passed. The Linux package job completed. The unsigned local Windows development archive and the downloaded Linux package are distinct from a new public release.

The [evidence index](BLOCK_08_EVIDENCE.md) covers architecture, transport, simulation, runtime, services and SDK. The [capacity follow-up](BENCHMARK_RESULTS.md#follow-up-on-3ee394d) and [500-client stress run](BENCHMARK_RESULTS.md#five-minutes-with-500-simulated-clients) ran separately on Windows. Linux ran its registered load and adverse transport suites. The long Windows series must not be attributed to Linux. The only external game criterion, S36-05, remains blocked.
