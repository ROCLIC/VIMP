# Reanudación de VIMP

**Bloque 1 cerrado** con 60 requisitos y 12 controles verificados.
[Acta de cierre](VERIFICATION_REPORT.md) · [Control de finalización](BLOCK_STATUS.md#control-de-finalización).

**Bloque activo** 8. [Registro de la nueva directiva](BLOCK_08_CHECKLIST.md) · [Diagnóstico](MASTER_AUDIT.md).

**Evolución de ingeniería.** Consultar el [registro de aceptación](QUALITY_SCORECARD.md), la [matriz de carga](BENCHMARK_RESULTS.md#evolución-1--carga-local-de-56b8372) y el [orden de trabajo](ROADMAP.md#evolución-de-los-quince-sistemas). Solicitar revisión independiente para G11 de la [segunda revisión](DEVELOPMENT_PROGRESS.md#segunda-revisión-de-los-quince-sistemas). Se probó la negociación de extensiones entre compilaciones 0.1.11. Faltan tramas comprimidas verificadas entre versiones, ensayos prolongados y WAN autorizada. Mantener las pruebas aisladas y las claves de ensayo. Antes de distribuir el launcher, resolver la revisión del instalador, la firma de producción y la prueba en un Windows limpio. Se conservan las tareas de expansión y la integración del juego sigue aplazada.

**Reanudar la expansión** con las pruebas de Lua, identidades, ventas y canal NUI documentadas en [progreso de ingeniería](DEVELOPMENT_PROGRESS.md). Antes de preparar otra Alpha verifica la revisión exacta, la auditoría y los informes de integración continua. El launcher ya solicita invitaciones para un dedicado privado en el mismo equipo. El directorio permite [custodiar y restaurar los vínculos](../examples/roleplay/README.md#custodia-de-los-vínculos-por-servidor). Cada cuenta conserva sus dos últimas compras y ventas entre jugadores. El SDK ofrece una [ventana nativa independiente en Windows](SDK.md#ventana-nativa-del-sdk-en-windows) y conserva el modo de navegador externo. El [ensayo de capacidad del archivo](RECEIPT_CAPACITY.md) verificó cuotas por comunidad y recuperación en una base temporal. El [launcher preparado](SDK.md#roleplay-local-en-el-launcher) ofrece la ventana de roleplay para cuentas vinculadas. La siguiente prioridad es ensayar la migración de los recibos existentes y definir el contrato atómico de los proveedores antes de habilitar el archivo de operaciones.

**Operación** Repetir la [guía de operación](PRODUCTION_OPERATIONS.md) con recursos representativos y un periodo de observación más largo. Se mantienen las redes aisladas y las claves de laboratorio hasta disponer de un servidor de pruebas autorizado y de un equipo de firma elegido por el operador. S36-05 y G12 quedan pendientes de la integración autorizada. [Resultados actuales](VERIFICATION_REPORT.md#pruebas-previas-al-despliegue).

## Historial del bloque 7

**Bloque anterior** 7. [Lista](BLOCK_07_CHECKLIST.md) · [Entrada](VERIFICATION_REPORT.md#entrada-del-bloque-07).

**Bloque 7 cerrado.** [Acta](VERIFICATION_REPORT.md#acta-de-cierre-del-bloque-07) · [Resultados de aceptación](BLOCK_07_EVIDENCE.md) · [Auditoría](VERIFICATION_REPORT.md#auditoría-independiente-del-bloque-07).

Para reproducir el cierre con el historial completo, ejecuta `python -B scripts/check_blocks.py --close 7`. Las siete listas quedan verificadas. El cierre de los siete bloques se conserva en 6512a17. Los [límites de las pruebas](TECHNICAL_DEBT.md) siguen orientando la validación futura.

## Historial del bloque 6

[Acta](VERIFICATION_REPORT.md#acta-de-cierre-del-bloque-06) · [Pruebas de la revisión aprobada](validation/S30-final.json) · [Auditoría de 2588d26](VERIFICATION_REPORT.md#auditoría-independiente-del-bloque-06). Para comprobar el cierre, ejecutar `python scripts/check_blocks.py --close 6` con el historial completo.

## Protocolo de reanudación del bloque 6

1. Confirmar rama y cambios con `git status -sb` y `git log -1 --format="%H %an"`. Conservar el árbol local. Comparar la revisión remota antes de publicar.
2. Ejecutar `python scripts/check_blocks.py` y leer la primera fila abierta de [la lista](BLOCK_06_CHECKLIST.md) junto a [la evidencia](VERIFICATION_REPORT.md). Si todas están verificadas, comprobar el acta y detenerse.
3. Para G04 y G05 contrastar la última revisión del panel con la [revisión de instalación a3e0ba9](https://github.com/ROCLIC/VIMP/actions/runs/51883077419), sus informes por plataforma y [la instalación corregida](VERIFICATION_REPORT.md#corrección-de-la-instalación-en-s29). Revisar fallos de las suites antes de actualizar estados. Si cambia el código, repetir la matriz sobre la revisión nueva.
4. Para G11 y G12 usar el [contrato del comprobador](BLOCK_STATUS.md#control-de-finalización) y registrar el SHA realmente auditado. Verificar con `python scripts/check_blocks.py --close 6`. Mantener el bloque siguiente intacto.

### Seguimiento de incidencias

La instalación de 8189dda falló en Windows local y en [Linux](https://github.com/ROCLIC/VIMP/actions/runs/51882271075/job/160404163104). Afectó a la comprobación de procedencia. a3e0ba9 incluye los avisos y verifica su contenido. En MSVC también hubo un [error de evaluación en el navegador](VERIFICATION_REPORT.md#sincronización-del-panel-en-el-bloque-06). La [matriz de 2588d26](VERIFICATION_REPORT.md#matriz-final-del-bloque-06) confirma la resolución de ambas incidencias. No quedan bloqueos del bloque 6.

## Historial del bloque 5

**Bloque 5 revalidado** con 105/105 requisitos y 12/12 controles. [Resultados de la corrección](VERIFICATION_REPORT.md#revalidación-del-panel). [Acta y resultados](VERIFICATION_REPORT.md#acta-de-cierre-del-bloque-05).

## Historial del bloque 4

**Bloque 4 cerrado** con 126/126 requisitos y 12/12 controles. [Acta y resultados](VERIFICATION_REPORT.md#acta-de-cierre-del-bloque-04).

## Historial del bloque 3

Bloque 3 cerrado con 118/118 requisitos y 12/12 controles en [el acta](VERIFICATION_REPORT.md#acta-de-cierre-del-bloque-03).

## Historial del bloque 2

El bloque 2 cerró sobre `46300da`. La [revisión de entrada](VERIFICATION_REPORT.md#bloque-2-revisión-de-entrada)
registra los 178 requisitos y los 12 controles de esta etapa. El cierre archivado del
bloque 1 está fijado en `9ee85a3ef946c976924a16af344f43e184b3c2ef`.

`S06-03` tiene entradas independientes para protocolo, ensamblado y SQLite.
`S06-04` y `S06-13` prueban el dedicado con otro adaptador, y `S06-09` tiene
regresiones para orden y concurrencia del almacén. `S06-07` y `S06-10` verifican
la [medición del tick completo a 30 Hz](BENCHMARK_RESULTS.md#resultados-de-12-ejecuciones-en-windows).
`S06-08` comprueba [el progreso bajo contención SQLite](VERIFICATION_REPORT.md#progreso-del-tick-durante-la-contención-de-sqlite).
`S06-16` documenta los [consumidores comprobados en protocolo y CLI](VERIFICATION_REPORT.md#consumidores-de-las-rutas-de-compatibilidad).
`S06-18` comparte el [registro de envíos fragmentados](VERIFICATION_REPORT.md#duplicación-en-la-publicación-de-instantáneas)
entre la vista global y la vista espacial. `S06-19` atribuye el consumo y
verifica la [reducción de memoria con 500 observadores](BENCHMARK_RESULTS.md#s06-19--asignaciones-de-500-conexiones-y-comparación-antes-y-después).
`S06-20` verifica la [publicación de estado bajo contención de lectura](BENCHMARK_RESULTS.md#publicación-de-estado-con-un-lector-concurrente)
y la reducción de esperas en SQLite. `S06-21` verifica el
[cierre por señal y las rutas concurrentes revisadas](VERIFICATION_REPORT.md#cierre-por-señal-y-rutas-concurrentes).
`S06-22` verifica [ciclos de conexión y limpieza en el mismo proceso](BENCHMARK_RESULTS.md#ciclos-de-conexión-y-limpieza-en-el-mismo-dedicado).
`S06-24` verifica el [perfil por fase del tick y la comparación del codificador](BENCHMARK_RESULTS.md#perfil-por-fase-y-coste-de-codificación).
Los 24 criterios de arquitectura están verificados. `S07-01` a `S07-05`
cuentan con [evidencia de transporte, autoridad, compatibilidad y serialización](VERIFICATION_REPORT.md#entrada-a-la-verificación-del-motor-de-red).
`S07-06` verifica [compresión negociada y expansión acotada](BENCHMARK_RESULTS.md#compresión-negociada-por-udp).
`S07-07` verifica [entrega fiable y no fiable con pérdida y reordenamiento](VERIFICATION_REPORT.md#transporte-fiable-y-no-fiable-bajo-pérdida-y-retardo).
`S07-08` verifica [prioridad del tráfico crítico bajo saturación](BENCHMARK_RESULTS.md#prioridad-bajo-saturación-de-fragmentos).
`S07-09` verifica [fragmentación y reensamblado con límites](VERIFICATION_REPORT.md#límites-del-reensamblado-de-mundo).
`S07-10` verifica la [recuperación de vista en la misma sesión tras congestión](BENCHMARK_RESULTS.md#recuperación-al-restablecer-el-ancho-de-banda).
`S07-11` registra [pérdida y recuperación por clase de mensaje](BENCHMARK_RESULTS.md#recuperación-por-clase-con-pérdida-controlada).
`S07-12` verifica [reintento automático opcional después de un corte](VERIFICATION_REPORT.md#reconexión-automática-del-cliente).
`S07-13` verifica la [restauración de la sesión y del estado autorizado](VERIFICATION_REPORT.md#restauración-autorizada-de-la-sesión).
`S07-14` y `S07-15` verifican [latidos, vencimientos y liberación de recursos](VERIFICATION_REPORT.md#latidos-vencimientos-y-liberación-de-recursos).
`S07-16` verifica la [estimación del desfase bajo retardo](VERIFICATION_REPORT.md#desfase-de-reloj-bajo-retardo).
`S07-17` y `S07-18` verifican el [ajuste del margen y la continuidad bajo llegadas irregulares](VERIFICATION_REPORT.md#interpolación-con-latencia-variable).
`S07-19` y `S07-20` verifican la [predicción visible y la reconciliación autoritativa](VERIFICATION_REPORT.md#predicción-local-y-reconciliación).
`S07-21` verifica el [ahorro delta y la recuperación de la referencia perdida](VERIFICATION_REPORT.md#ahorro-delta-y-recuperación-de-la-referencia).
`S07-22` verifica la [cadencia adaptable del dedicado con hasta 500 bots](BENCHMARK_RESULTS.md#cadencia-adaptable-del-dedicado).
`S07-23` a `S07-25` verifican [relevancia, cambios de suscripción y cruce de área](VERIFICATION_REPORT.md#relevancia-suscripción-y-cruce-de-área).
`S07-26` verifica el [coste del índice espacial frente a una búsqueda completa](BENCHMARK_RESULTS.md#coste-de-consultar-la-partición-espacial).
`S07-27` verifica la [entrega selectiva a observadores con vistas distintas](VERIFICATION_REPORT.md#relevancia-suscripción-y-cruce-de-área).
`S07-28` verifica el [presupuesto de réplica por conexión con tráfico crítico activo](BENCHMARK_RESULTS.md#presupuesto-de-réplica-con-tráfico-crítico).
`S07-29` verifica los [diagnósticos de rechazos, cortes y congestión](VERIFICATION_REPORT.md#diagnóstico-de-rechazos-cortes-y-congestión).
`S07-30` verifica las [estadísticas de red en sesión y su correspondencia con los contadores](VERIFICATION_REPORT.md#estadísticas-de-red-durante-la-sesión).
`S07-31` a `S07-33` verifican el [perfil UDP comparable y la reproducción de las mediciones del motor de red](BENCHMARK_RESULTS.md#perfil-udp-con-cuatro-jugadores-inmóviles).
`S08-01` y `S08-02` verifican el [ciclo de vida de jugadores](VERIFICATION_REPORT.md#alta-movimiento-y-retirada-de-jugadores)
y el [estado de vehículos visto por un observador independiente](VERIFICATION_REPORT.md#estado-de-vehículos-con-conductor-pasajero-y-observador).
`S08-03` · [Continuidad del peatón al cambiar de zona](VERIFICATION_REPORT.md#peatones-entre-zonas).
`S08-04` · [Estados independientes para NPC](VERIFICATION_REPORT.md#actividades-de-npc).
`S08-05` · [Ciclo de vida del tráfico simulado](VERIFICATION_REPORT.md#tráfico-simulado).
`S08-06` · [Agentes según la zona de cada observador](VERIFICATION_REPORT.md#agentes-por-zona).
`S08-07` · [Movimiento y actividad de animales](VERIFICATION_REPORT.md#animales-simulados).
`S08-08` · [Objetos activos por zona](VERIFICATION_REPORT.md#objetos-activos).
`S08-09` · [Interacción dirigida por ID de prop](VERIFICATION_REPORT.md#interacción-con-props).
`S08-10` · [Estados en movimiento con deltas retrasados](VERIFICATION_REPORT.md#estados-en-movimiento).
`S08-11` · [Alta y coherencia de entidades estáticas](VERIFICATION_REPORT.md#entidades-estáticas).
`S08-12` · [Restauración transaccional de entidades](VERIFICATION_REPORT.md#recuperación-de-entidades).
`S08-13` · [Alta y vencimiento de entidades temporales](VERIFICATION_REPORT.md#entidades-temporales).
`S08-14` · [Animación y fase por observador](VERIFICATION_REPORT.md#animaciones-simuladas).
`S08-15` · [Transiciones de marcha y asientos](VERIFICATION_REPORT.md#movimiento-del-avatar).
`S08-16` · [Salud validada y recuperada](VERIFICATION_REPORT.md#salud-de-actores).
`S08-17` · [Equipamiento por zona y persistencia](VERIFICATION_REPORT.md#equipamiento-simulado).
`S08-18` · [Orden de acciones autorizadas](VERIFICATION_REPORT.md#acciones-de-avatar).
`S08-19` · [Daños simulados y coherencia entre clientes](VERIFICATION_REPORT.md#daños-simulados).
`S08-20` · [Condiciones ambientales entre zonas](VERIFICATION_REPORT.md#condiciones-ambientales).
`S08-21` · [Hora compartida y entradas escalonadas](VERIFICATION_REPORT.md#hora-del-mundo).
`S08-22` · [Clima e intensidad por revisión](VERIFICATION_REPORT.md#clima-simulado).
`S08-23` · [Interacciones entre actor y prop](VERIFICATION_REPORT.md#interacciones-con-participantes).
`S08-24` · [Eventos globales y por entidad](VERIFICATION_REPORT.md#eventos-del-mundo).
`S08-25` · [Propiedad de movimiento](VERIFICATION_REPORT.md#propiedad-de-movimiento).
`S08-26` · [Relevo con pasajero](VERIFICATION_REPORT.md#relevo-con-pasajero).
`S08-27` · [Altas y bajas espaciales](VERIFICATION_REPORT.md#altas-y-bajas-espaciales).
`S08-28` · [Reentrada con estado vigente](VERIFICATION_REPORT.md#reentrada-con-estado-vigente).
`S08-29` · [Presupuesto de prioridades](VERIFICATION_REPORT.md#presupuesto-de-prioridades).
`S08-30` · [Reutilización limpia](VERIFICATION_REPORT.md#reutilización-limpia).
`S08-31` · [Transiciones del ciclo de vida](VERIFICATION_REPORT.md#transiciones-del-ciclo-de-vida).
`S08-32` · [Identidad de red al reconectar](VERIFICATION_REPORT.md#identidad-de-red-al-reconectar).
`S08-33` · [Estado inicial y cambios confirmados](VERIFICATION_REPORT.md#estado-inicial-y-cambios-confirmados).
`S08-34` · [Órdenes incompatibles sobre una puerta](VERIFICATION_REPORT.md#conflictos-sobre-una-puerta).
`S08-35` · [Recuperación del mundo persistente](VERIFICATION_REPORT.md#recuperación-del-mundo-persistente).
`S08-36` · [Retirada con ocupantes](VERIFICATION_REPORT.md#retirada-con-ocupantes).
`S08-37` · [Visibilidad por sesión](VERIFICATION_REPORT.md#visibilidad-por-sesión).
`S08-38` · [Consistencia concurrente](VERIFICATION_REPORT.md#consistencia-concurrente).
`S08-39` · [Matriz de simulación](VERIFICATION_REPORT.md#matriz-de-simulación).
`S08-40` · [Estabilidad en el límite de zona](VERIFICATION_REPORT.md#estabilidad-en-el-límite-de-zona).
`S09-01` · [Retirada de flota](VERIFICATION_REPORT.md#retirada-de-flota).
`S09-02` · [Identidad de flota persistente](VERIFICATION_REPORT.md#identidad-de-flota-persistente).
`S09-03` · [Posición y orientación de vehículos](VERIFICATION_REPORT.md#posición-y-orientación-de-vehículos).
`S09-04` · [Velocidad autoritativa](VERIFICATION_REPORT.md#velocidad-autoritativa).
`S09-05` · [Aceleración simulada](VERIFICATION_REPORT.md#aceleración-simulada).
`S09-06` · [Rumbo y trayectoria](VERIFICATION_REPORT.md#rumbo-y-trayectoria).
`S09-07` · [Frenado simulado](VERIFICATION_REPORT.md#frenado-simulado).
`S09-08` · [Encendido y apagado](VERIFICATION_REPORT.md#encendido-y-apagado).
`S09-09` · [Consumo y reposición](VERIFICATION_REPORT.md#consumo-y-reposición).
`S09-10` · [Daño de vehículos](VERIFICATION_REPORT.md#daño-de-vehículos).
`S09-11` · [Puertas independientes](VERIFICATION_REPORT.md#puertas-independientes).
`S09-12` · [Ventanas independientes](VERIFICATION_REPORT.md#ventanas-independientes).
`S09-13` · [Luces y autoridad](VERIFICATION_REPORT.md#luces-y-autoridad).
`S09-14` · [Estado de las ruedas](VERIFICATION_REPORT.md#estado-de-las-ruedas).
`S09-15` · [Componentes instalados](VERIFICATION_REPORT.md#componentes-instalados).
`S09-16` · [Pintura y acabado](VERIFICATION_REPORT.md#pintura-y-acabado).
`S09-17` · [Conducción exclusiva](VERIFICATION_REPORT.md#conducción-exclusiva).
`S09-18` · [Pasajeros en marcha](VERIFICATION_REPORT.md#pasajeros-en-marcha).
`S09-19` · [Capacidad y liberación de asientos](VERIFICATION_REPORT.md#capacidad-y-liberación-de-asientos).
`S09-20` · [Entrada y salida en una sesión](VERIFICATION_REPORT.md#entrada-y-salida-en-una-sesión).
`S09-21` · [Traspaso de conducción](VERIFICATION_REPORT.md#traspaso-de-conducción).
`S09-22` · [Guardado integral de flota](VERIFICATION_REPORT.md#guardado-integral-de-flota).
`S09-23` · [Recuperación tras interrupción](VERIFICATION_REPORT.md#recuperación-tras-interrupción).
`S09-24` · [Abandono configurable](VERIFICATION_REPORT.md#abandono-configurable).
`S09-25` · [Creación idempotente por plaza](VERIFICATION_REPORT.md#creación-idempotente-por-plaza).
`S09-26` · [Interpolación de vehículos](VERIFICATION_REPORT.md#interpolación-de-vehículos).
`S09-27` · [Predicción tras pérdida de red](VERIFICATION_REPORT.md#predicción-tras-pérdida-de-red).
`S09-28` · [Control simultáneo del volante](VERIFICATION_REPORT.md#control-simultáneo-del-volante).
`S09-29` · [Colisión contra vehículo estacionado](VERIFICATION_REPORT.md#colisión-contra-vehículo-estacionado).
`S09-30` · [Estados físicos simulados](VERIFICATION_REPORT.md#estados-físicos-simulados).
`S09-31` · [Alcance del simulador de vehículos](VERIFICATION_REPORT.md#alcance-del-simulador-de-vehículos).
`S10-01` · [Lua en el dedicado](VERIFICATION_REPORT.md#lua-en-el-dedicado).
`S10-02` · [Lua en el cliente](VERIFICATION_REPORT.md#lua-en-el-cliente).
`S10-03` · [Carga de Lua compartido](VERIFICATION_REPORT.md#carga-de-lua-compartido).
`S10-04` · [Orden del planificador Lua](VERIFICATION_REPORT.md#orden-del-planificador-lua).
`S10-05` · [Corrutinas de Lua](VERIFICATION_REPORT.md#corrutinas-de-lua).
`S10-06` · [Turnos cooperativos](VERIFICATION_REPORT.md#turnos-cooperativos).
`S10-07` · [Activación y cancelación de temporizadores](VERIFICATION_REPORT.md#activación-y-cancelación-de-temporizadores).
`S10-08` · [Cancelación y entrega asíncrona](VERIFICATION_REPORT.md#cancelación-y-entrega-asíncrona).
`S10-09` · [Eventos locales tipados](VERIFICATION_REPORT.md#eventos-locales-tipados).
`S10-10` · [Ida y vuelta de Lua por red](VERIFICATION_REPORT.md#ida-y-vuelta-de-lua-por-red).
`S10-11` · [Resultados por solicitante](VERIFICATION_REPORT.md#resultados-por-solicitante).
`S10-12` · [Contrato de exports](VERIFICATION_REPORT.md#contrato-de-exports).
`S10-13` · [Comandos por contexto](VERIFICATION_REPORT.md#comandos-por-contexto).
`S10-14` · [Estado replicado con autorización](VERIFICATION_REPORT.md#estado-replicado-con-autorización).
`S10-15` · [Serialización de valores Lua](VERIFICATION_REPORT.md#serialización-de-valores-lua).
`S10-16` · [Aislamiento de errores en ejecución](VERIFICATION_REPORT.md#aislamiento-de-errores-en-ejecución).
`S10-17` · [Watchdog de Lua](VERIFICATION_REPORT.md#watchdog-de-lua).
`S10-18` · [Presupuesto por turno](VERIFICATION_REPORT.md#presupuesto-por-turno).
`S10-19` · [Recuperación tras agotar memoria](VERIFICATION_REPORT.md#recuperación-tras-agotar-memoria).
`S10-20` · [Aislamiento de máquinas Lua](VERIFICATION_REPORT.md#aislamiento-de-máquinas-lua).
`S10-21` · [Permisos efectivos de scripts](VERIFICATION_REPORT.md#permisos-efectivos-de-scripts).
`S10-22` · [Perfilado por recurso](VERIFICATION_REPORT.md#perfilado-por-recurso).
`S10-23` · [Diagnóstico de fallos Lua](VERIFICATION_REPORT.md#diagnóstico-de-fallos-lua).
`S10-24` · [Recarga en ejecución](VERIFICATION_REPORT.md#recarga-en-ejecución).
`S10-25` · [Registro de eventos de red](VERIFICATION_REPORT.md#registro-de-eventos-de-red).
`S10-26` · [Alta de manejadores](VERIFICATION_REPORT.md#alta-de-manejadores).
`S10-27` · [Retirada de manejadores](VERIFICATION_REPORT.md#retirada-de-manejadores).
`S10-28` · [Entrega de argumentos locales](VERIFICATION_REPORT.md#entrega-de-argumentos-locales).
`S10-29` · [Petición Lua al servidor](VERIFICATION_REPORT.md#petición-lua-al-servidor).
`S10-30` · [Respuesta dirigida al cliente](VERIFICATION_REPORT.md#respuesta-dirigida-al-cliente).
`S10-31` · [Argumentos de comandos Lua](VERIFICATION_REPORT.md#argumentos-de-comandos-lua).
`S10-32` · [Inicio de trabajo cooperativo](VERIFICATION_REPORT.md#inicio-de-trabajo-cooperativo).
`S10-33` · [Espera cooperativa](VERIFICATION_REPORT.md#espera-cooperativa).
`S10-34` · [Ejecución al vencer el plazo](VERIFICATION_REPORT.md#ejecución-al-vencer-el-plazo).
`S10-35` · [Resolución de exports publicados](VERIFICATION_REPORT.md#resolución-de-exports-publicados).
`S10-36` · [Identificador decimal de sesión](VERIFICATION_REPORT.md#identificador-decimal-de-sesión).
`S10-37` · [Enumeración de jugadores](VERIFICATION_REPORT.md#enumeración-de-jugadores).
`S10-38` · [Nombre por sesión](VERIFICATION_REPORT.md#nombre-por-sesión).
`S10-39` · [Latencia por sesión](VERIFICATION_REPORT.md#latencia-por-sesión).
`S10-40` · [Lectura de coordenadas](VERIFICATION_REPORT.md#lectura-de-coordenadas).
`S10-41` · [Actualización de coordenadas](VERIFICATION_REPORT.md#actualización-de-coordenadas).
`S10-42` · [Existencia de entidades](VERIFICATION_REPORT.md#existencia-de-entidades).
`S10-43` · [Vehículos de recursos Lua](VERIFICATION_REPORT.md#vehículos-de-recursos-lua).
`S10-44` · [Retirada de entidades propias](VERIFICATION_REPORT.md#retirada-de-entidades-propias).
`S10-45` · [Propietario de red vigente](VERIFICATION_REPORT.md#propietario-de-red-vigente).
`S10-46` · [Semántica de State Bags](VERIFICATION_REPORT.md#semántica-de-state-bags).
`S10-47` · [Alcance técnico de Lua](VERIFICATION_REPORT.md#alcance-técnico-de-lua).
`S10-48` · [Contratos del mundo simulado](VERIFICATION_REPORT.md#contratos-del-mundo-simulado).
`S10-49` · [Pruebas de contratos de mundo](VERIFICATION_REPORT.md#pruebas-de-contratos-de-mundo).
`S10-50` · [Reproducción de la matriz Lua](VERIFICATION_REPORT.md#reproducción-de-la-matriz-lua).
Los 12 controles de cierre están verificados. [Acta del bloque 2](VERIFICATION_REPORT.md#acta-de-cierre-del-bloque-02).
[Lista activa](BLOCK_02_CHECKLIST.md).

## Historial de la secuencia de auditoría del bloque 1

1. Inventario `S04-19`, registrado en el [cruce de módulos](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia). Desglosa cada módulo de las
   revisiones fijadas con fuente, arquitectura, dependencias, protocolo, red, algoritmos,
   pruebas, mediciones, compilación, historial, documentación, hoja de ruta, configuración
   y experimentos. Registrar la procedencia y el alcance de cada evidencia en el informe
   interno y mantener el resumen de VIMP en el repositorio.
2. Las siete clases funcionales de `S04-20` y los mismos criterios a VIMP en
   `S04-21` se registran en el [catálogo](BLOCK_01_CATALOG.md). La matriz `S04-23`
   vincula las [brechas de VIMP](VERIFICATION_REPORT.md#brechas-priorizadas-de-vimp)
   con criterios de prueba, mejoras propias y mediciones.
3. Las fichas de candidatos `S05-01` a `S05-11` documentan el análisis de calidad y
   seguridad, revisión por archivo y dependencia, alternativa propia, test y medición.
   Las decisiones de `S05-04` registran por separado la receta ya incorporada con su
   aviso y las implementaciones propias de conceptos generales.
4. Mantener la [ficha de benchmarks](VERIFICATION_REPORT.md#auditoría-de-benchmarks)
   de `S04-11` al ampliar el catálogo. La ejecución sostenida y los resultados
   comparativos se verifican en los requisitos posteriores `S25`, `S32` y `S34`.
5. Repetir compilaciones y pruebas aplicables sobre la revisión de cierre, actualizar
   el informe y pasar la segunda auditoría. Ejecutar `python scripts/check_blocks.py --close 1`
   antes de cambiar el bloque activo.

Los avances de asientos y recuperación de red se conservan en el historial. La revisión de entrada del bloque 2 y sus incrementos posteriores
quedan registrados en el informe. [Historial de VIMP](DEVELOPMENT_PROGRESS.md).
