# VIMP · Lista de comprobación del bloque 02

Secciones 6 a 10 de la directiva por bloques. La [revisión de entrada](VERIFICATION_REPORT.md#bloque-2-revisión-de-entrada)
establece la línea base y las dependencias. Los criterios de los apartados siguientes se
revisan en el orden del plan, después del apartado de arquitectura.

## 6. Arquitectura central de VIMP

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S06-01 | Conservar la arquitectura existente y registrar las mejoras incrementales verificadas frente a la línea base. | VERIFIED | [Línea base y orden](VERIFICATION_REPORT.md#bloque-2-revisión-de-entrada) · [Historial de incrementos](DEVELOPMENT_PROGRESS.md) |
| S06-02 | Compilar los componentes del motor con C++23 en las plataformas soportadas. | VERIFIED | [Estándar C++23](../CMakeLists.txt) · [Compilación de la línea base](https://github.com/ROCLIC/VIMP/actions/runs/49221566738) |
| S06-03 | Mantener módulos con responsabilidades explícitas que se puedan construir y probar aisladamente. | VERIFIED | [Protocolo y sincronización aislados](VERIFICATION_REPORT.md#arquitectura-pruebas-aisladas-y-adaptador-alternativo) · [Suite SQLite independiente](VERIFICATION_REPORT.md#entrega-concurrente-de-resultados-sqlite) |
| S06-04 | Probar que una implementación concreta puede sustituirse mediante una interfaz desacoplada. | VERIFIED | [Adaptador alternativo frente al dedicado y a dos clientes](VERIFICATION_REPORT.md#arquitectura-pruebas-aisladas-y-adaptador-alternativo) |
| S06-05 | Verificar que RAII libera los recursos al salir normalmente y durante excepciones. | VERIFIED | [Cierre y reapertura de SQLite tras excepción](VERIFICATION_REPORT.md#entrega-concurrente-de-resultados-sqlite) · [Ciclo del núcleo](../tests/core_tests.cpp) · [Reversión de recursos](../tests/resource_tests.cpp) |
| S06-06 | Ejecutar las pruebas del núcleo con comprobaciones de seguridad de memoria. | VERIFIED | [Suite nativa con ASan y UBSan del punto de partida](https://github.com/ROCLIC/VIMP/actions/runs/49221566738) |
| S06-07 | Perfilar el uso de recursos del motor y comprobar que se respetan los presupuestos definidos. | VERIFIED | [Línea base de memoria del dedicado](BENCHMARK_RESULTS.md#memoria-del-dedicado-en-proceso-separado) · [2.120 ticks dentro del presupuesto de 30 Hz](BENCHMARK_RESULTS.md#resultados-de-12-ejecuciones-en-windows) |
| S06-08 | Verificar que el trabajo asíncrono completa o cancela operaciones sin detener el bucle central. | VERIFIED | [Entrega concurrente, descarte tras reiniciar Lua y progreso del tick bajo contención SQLite](VERIFICATION_REPORT.md#progreso-del-tick-durante-la-contención-de-sqlite) |
| S06-09 | Comprobar que las operaciones concurrentes conservan el orden y la consistencia de los datos compartidos. | VERIFIED | [Orden, cuota y entregas pendientes de SQLite](VERIFICATION_REPORT.md#entrega-concurrente-de-resultados-sqlite) · [Transacción y reintento de flota](../tests/vehicle_position_store_tests.cpp) |
| S06-10 | Medir la latencia del bucle y de las operaciones críticas frente al presupuesto publicado. | VERIFIED | [Duraciones del tick completo y de la publicación periódica a 30 Hz con 16 y 500 clientes](BENCHMARK_RESULTS.md#resultados-de-12-ejecuciones-en-windows) |
| S06-11 | Comprobar que la misma arquitectura compila y ejecuta las pruebas en las plataformas soportadas. | VERIFIED | [Windows MSVC y Ubuntu del punto de partida](https://github.com/ROCLIC/VIMP/actions/runs/49221566738) |
| S06-12 | Verificar que las responsabilidades e interfaces permiten localizar y corregir cambios sin modificar módulos ajenos. | VERIFIED | [Cambios representativos en los límites de prueba y simulación](VERIFICATION_REPORT.md#arquitectura-pruebas-aisladas-y-adaptador-alternativo) |
| S06-13 | Añadir una implementación de prueba por un punto de extensión y comprobar que el núcleo conserva su comportamiento. | VERIFIED | [Prueba de asignación, movimiento autoritativo y retirada con otro adaptador](../tests/network_tests.cpp) |
| S06-14 | Exigir una justificación técnica verificable para sustituir toda la arquitectura. | VERIFIED | [Decisión de evolución incremental](VERIFICATION_REPORT.md#arquitectura-en-la-revisión-de-entrada) · [Contratos actuales](ARCHITECTURE.md) |
| S06-15 | Preservar las funciones existentes mediante pruebas de regresión en sus puntos de entrada habituales. | VERIFIED | [CTest y recorridos de integración de la línea base](https://github.com/ROCLIC/VIMP/actions/runs/49221566738) |
| S06-16 | Comprobar las dependencias y ejecutar sus pruebas antes de retirar código obsoleto. | VERIFIED | [Inventario de consumidores, regresiones y prueba bidireccional con la Alpha 0.1.10](VERIFICATION_REPORT.md#consumidores-de-las-rutas-de-compatibilidad) |
| S06-17 | Medir y reducir el acoplamiento innecesario entre módulos. | VERIFIED | [Prueba independiente y comparación de símbolos de transporte](VERIFICATION_REPORT.md#arquitectura-pruebas-aisladas-y-adaptador-alternativo) |
| S06-18 | Identificar duplicaciones de lógica y verificar que su consolidación preserve los contratos de los consumidores. | VERIFIED | [Registro compartido del envío fragmentado y regresiones de refresco, relevancia y observadores compatibles](VERIFICATION_REPORT.md#duplicación-en-la-publicación-de-instantáneas) |
| S06-19 | Medir y reducir el consumo excesivo de memoria en cargas representativas. | VERIFIED | [Atribución de asignaciones y comparación antes y después con 500 observadores](BENCHMARK_RESULTS.md#s06-19--asignaciones-de-500-conexiones-y-comparación-antes-y-después) |
| S06-20 | Detectar y reducir esperas que bloquean hilos en rutas de ejecución críticas. | VERIFIED | [Bloqueo de SQLite detectado y reducido](VERIFICATION_REPORT.md#entrega-concurrente-de-resultados-sqlite) · [Publicación periódica fuera del tick tras el retraso observado en Windows](BENCHMARK_RESULTS.md#publicación-de-estado-con-un-lector-concurrente) |
| S06-21 | Detectar y corregir condiciones de carrera en rutas concurrentes. | VERIFIED | [Comunicación atómica del cierre y revisión de los trabajadores SQLite](VERIFICATION_REPORT.md#cierre-por-señal-y-rutas-concurrentes) |
| S06-22 | Verificar que las secuencias repetidas de creación y limpieza mantienen la memoria acotada y no pierden asignaciones. | VERIFIED | [Seis lotes y liberación de 3.000 conexiones, nodos y historiales en un dedicado](BENCHMARK_RESULTS.md#ciclos-de-conexión-y-limpieza-en-el-mismo-dedicado) · [Cierre y reapertura del almacén](VERIFICATION_REPORT.md#entrega-concurrente-de-resultados-sqlite) |
| S06-23 | Detectar dependencias circulares en el grafo de módulos y eliminarlas. | VERIFIED | [Comprobación topológica de los targets internos](VERIFICATION_REPORT.md#grafo-de-dependencias-interno) |
| S06-24 | Localizar cuellos de botella con perfiles reproducibles y medir el efecto de cada corrección. | VERIFIED | [Perfil por fase, comparación del codificador y medida del efecto en el tick](BENCHMARK_RESULTS.md#perfil-por-fase-y-coste-de-codificación) · [Perfil de asignaciones](BENCHMARK_RESULTS.md#s06-19--asignaciones-de-500-conexiones-y-comparación-antes-y-después) |

## 7. Motor de networking superior

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S07-01 | Establecer sesiones cliente-servidor por UDP en escenarios de prueba propios. | VERIFIED | [Dedicado y clientes como procesos separados](VERIFICATION_REPORT.md#entrada-a-la-verificación-del-motor-de-red) |
| S07-02 | Verificar la integración de GameNetworkingSockets para aceptar, mantener y cerrar conexiones. | VERIFIED | [Handshake, heartbeat y cierres del transporte](VERIFICATION_REPORT.md#entrada-a-la-verificación-del-motor-de-red) |
| S07-03 | Comprobar que el servidor autoritativo valida las acciones y replica el estado aceptado. | VERIFIED | [Movimiento autoritativo y rechazo de publicación por el cliente](VERIFICATION_REPORT.md#entrada-a-la-verificación-del-motor-de-red) |
| S07-04 | Comprobar que el protocolo binario negocia las versiones vigentes y rechaza versiones incompatibles. | VERIFIED | [Versión, capacidades y compatibilidad bidireccional](VERIFICATION_REPORT.md#entrada-a-la-verificación-del-motor-de-red) |
| S07-05 | Medir el tamaño, el tiempo de codificación y el coste de decodificación de mensajes representativos. | VERIFIED | [Cuatro mensajes y cinco ejecuciones por variante](BENCHMARK_RESULTS.md#perfil-por-fase-y-coste-de-codificación) · [Banco aislado](../tests/protocol_bench.cpp) |
| S07-06 | Verificar que la compresión adaptativa selecciona el modo adecuado para la carga y respeta los límites de expansión. | VERIFIED | [Comparación UDP y pruebas de compresibilidad, negociación y expansión acotada](BENCHMARK_RESULTS.md#compresión-negociada-por-udp) |
| S07-07 | Probar la entrega por canales fiables y no fiables con pérdida y reordenamiento controlados. | VERIFIED | [Eventos fiables, datagramas fuera de orden y recuperación de instantáneas](VERIFICATION_REPORT.md#transporte-fiable-y-no-fiable-bajo-pérdida-y-retardo) |
| S07-08 | Demostrar que la prioridad de paquetes protege el tráfico crítico bajo saturación. | VERIFIED | [Evento fiable y ping mientras se aplazan fragmentos bajo un límite de 6.000 bytes/s](BENCHMARK_RESULTS.md#prioridad-bajo-saturación-de-fragmentos) |
| S07-09 | Verificar la fragmentación y el reensamblado con límites de recursos y rechazo seguro de fragmentos inválidos. | VERIFIED | [Reensamblado, límites y conservación de una vista válida en curso](VERIFICATION_REPORT.md#límites-del-reensamblado-de-mundo) |
| S07-10 | Comprobar que el control de congestión limita las colas y se recupera al restablecerse la capacidad. | VERIFIED | [Capacidad acotada, fragmentos aplazados y recuperación de una vista actualizada](BENCHMARK_RESULTS.md#recuperación-al-restablecer-el-ancho-de-banda) |
| S07-11 | Medir la pérdida de paquetes y verificar la recuperación según la clase de mensaje. | VERIFIED | [Ocho mediciones por clase con pérdida controlada en UDP](BENCHMARK_RESULTS.md#recuperación-por-clase-con-pérdida-controlada) |
| S07-12 | Comprobar que el cliente intenta reconectar automáticamente tras un corte recuperable. | VERIFIED | [Reintento, nueva negociación, cancelación y recorrido de consola con dos procesos dedicados](VERIFICATION_REPORT.md#reconexión-automática-del-cliente) |
| S07-13 | Restaurar la sesión válida y el estado autorizado después de reconectar. | VERIFIED | [Misma sesión, estado autoritativo, renovación y rechazo de credenciales, expiración y prueba privada UDP](VERIFICATION_REPORT.md#restauración-autorizada-de-la-sesión) |
| S07-14 | Comprobar que los heartbeats mantienen vivas las sesiones válidas y permiten detectar la pérdida de contacto. | VERIFIED | [Latidos en ambos sentidos, sesión inactiva, respuestas retrasadas y pérdida total](VERIFICATION_REPORT.md#latidos-vencimientos-y-liberación-de-recursos) |
| S07-15 | Verificar los timeouts de conexión y de sesión y la liberación de sus recursos. | VERIFIED | [Saludo vencido, sesión silenciosa, plaza, avatar y asiento recuperados](VERIFICATION_REPORT.md#latidos-vencimientos-y-liberación-de-recursos) |
| S07-16 | Estimar el desfase temporal en clientes y servidor y comprobar su convergencia bajo retardo. | VERIFIED | [Pruebas con desfase conocido, muestras caducadas y latencia UDP controlada](VERIFICATION_REPORT.md#desfase-de-reloj-bajo-retardo) |
| S07-17 | Medir cómo el cliente ajusta su margen de interpolación ante variaciones sostenidas de latencia. | VERIFIED | [Margen inicial, aumento y recuperación con latencia UDP controlada](VERIFICATION_REPORT.md#interpolación-con-latencia-variable) |
| S07-18 | Comprobar que el cliente interpola instantáneas válidas y mantiene continuidad ante irregularidades de llegada. | VERIFIED | [Pausa, duplicados y continuidad al retomar la reproducción](VERIFICATION_REPORT.md#interpolación-con-latencia-variable) |
| S07-19 | Comprobar que el cliente predice el movimiento antes de su confirmación. | VERIFIED | [Posición local visible antes de la confirmación UDP](VERIFICATION_REPORT.md#predicción-local-y-reconciliación) |
| S07-20 | Comprobar que el cliente reconcilia la predicción con el estado autoritativo y reaplica entradas pendientes válidas. | VERIFIED | [Corrección autoritativa, reaplicación selectiva y convergencia](VERIFICATION_REPORT.md#predicción-local-y-reconciliación) |
| S07-21 | Demostrar el ahorro de la compresión delta y la recuperación cuando falta su referencia. | VERIFIED | [Bytes VIMP comparados, referencia perdida y recuperación de la vista en la misma sesión](VERIFICATION_REPORT.md#ahorro-delta-y-recuperación-de-la-referencia) |
| S07-22 | Verificar que el tick adaptable responde al escenario y se mantiene dentro de sus límites operativos. | VERIFIED | [Reposo, actividad y vuelta a reposo con 16 y 500 bots y Lua](BENCHMARK_RESULTS.md#cadencia-adaptable-del-dedicado) |
| S07-23 | Probar las reglas de relevancia de red para distintas posiciones, estados y tipos de entidad. | VERIFIED | [Distancia, retención y prioridad por relación con el observador](VERIFICATION_REPORT.md#relevancia-suscripción-y-cruce-de-área) |
| S07-24 | Verificar que la gestión de interés actualiza la suscripción al cambiar la relación entre cliente y entidad. | VERIFIED | [Cambio de entidad prioritaria al ocupar un asiento con el mundo inmóvil](VERIFICATION_REPORT.md#relevancia-suscripción-y-cruce-de-área) |
| S07-25 | Comprobar entrada y salida de entidades en el área de interés del cliente. | VERIFIED | [Cruce, histéresis y recuperación de una salida perdida](VERIFICATION_REPORT.md#relevancia-suscripción-y-cruce-de-área) |
| S07-26 | Medir el coste de consultar la partición espacial frente a una búsqueda completa en condiciones equivalentes. | VERIFIED | [Consultas equivalentes con 64 y 1.024 entidades y coste de reconstrucción](BENCHMARK_RESULTS.md#coste-de-consultar-la-partición-espacial) |
| S07-27 | Comprobar que cada cliente recibe únicamente las actualizaciones seleccionadas por la política de replicación. | VERIFIED | [Cambio visible para un observador, supresión del envío al distante y compatibilidad de vistas](VERIFICATION_REPORT.md#relevancia-suscripción-y-cruce-de-área) |
| S07-28 | Verificar que la política de ancho de banda respeta su presupuesto y mantiene el tráfico crítico. | VERIFIED | [Cuota de 2.048 bytes VIMP, control fiable y latidos durante el aplazamiento y cuotas independientes](BENCHMARK_RESULTS.md#presupuesto-de-réplica-con-tráfico-crítico) |
| S07-29 | Diagnosticar rechazos, cortes y congestión mediante mensajes y códigos de estado identificables. | VERIFIED | [Códigos de rechazo y vencimiento, motivo de transporte y contadores de aplazamiento](VERIFICATION_REPORT.md#diagnóstico-de-rechazos-cortes-y-congestión) |
| S07-30 | Mostrar estadísticas de red actualizadas durante una sesión y contrastarlas con los contadores del escenario. | VERIFIED | [Muestras de consola, RTT bajo retardo y comparación con contadores UDP](VERIFICATION_REPORT.md#estadísticas-de-red-durante-la-sesión) |
| S07-31 | Comparar los protocolos y algoritmos de dos plataformas de referencia con VIMP bajo condiciones equivalentes. | VERIFIED | [Auditoría interna de revisiones fijadas y perfil UDP equivalente](BENCHMARK_RESULTS.md#perfil-udp-con-cuatro-jugadores-inmóviles) |
| S07-32 | Justificar las comparaciones con resultados medidos y propiedades del diseño, con independencia del lenguaje de implementación. | VERIFIED | [Carga, unidad observada y alcance de los resultados](BENCHMARK_RESULTS.md#perfil-udp-con-cuatro-jugadores-inmóviles) |
| S07-33 | Registrar configuración, carga y métricas reproducibles que respalden cada mejora del motor de red. | VERIFIED | [Inventario de reproducción de los criterios del motor de red](BENCHMARK_RESULTS.md#reproducción-de-la-verificación-de-red) |

## 8. Motor de sincronización del mundo

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S08-01 | Replicar el alta, posición y retirada de jugadores entre observadores relevantes. | VERIFIED | [Alta, movimiento, retirada y filtrado del avatar por observador](VERIFICATION_REPORT.md#alta-movimiento-y-retirada-de-jugadores) |
| S08-02 | Replicar el estado de vehículos en sesiones con conductor y observadores. | VERIFIED | [Posición y tipo del vehículo en tres sesiones durante un corte recuperable](VERIFICATION_REPORT.md#estado-de-vehículos-con-conductor-pasajero-y-observador) |
| S08-03 | Replicar peatones simulados y verificar la continuidad de sus estados al cambiar de zona. | VERIFIED | [Continuidad del peatón al cambiar de zona](VERIFICATION_REPORT.md#peatones-entre-zonas) |
| S08-04 | Distinguir y replicar NPC con estados propios en un escenario de prueba. | VERIFIED | [Estados independientes para NPC](VERIFICATION_REPORT.md#actividades-de-npc) |
| S08-05 | Replicar generación, movimiento y retirada de entidades de tráfico. | VERIFIED | [Ciclo de vida del tráfico simulado](VERIFICATION_REPORT.md#tráfico-simulado) |
| S08-06 | Replicar el estado de agentes policiales simulados según la relevancia de cada observador. | VERIFIED | [Agentes según la zona de cada observador](VERIFICATION_REPORT.md#agentes-por-zona) |
| S08-07 | Replicar estados y movimiento de animales simulados. | VERIFIED | [Movimiento y actividad de animales](VERIFICATION_REPORT.md#animales-simulados) |
| S08-08 | Sincronizar posición y estado de objetos genéricos entre observadores relevantes. | VERIFIED | [Objetos activos por zona](VERIFICATION_REPORT.md#objetos-activos) |
| S08-09 | Replicar props identificables e interacciones con ellos en el escenario simulado. | VERIFIED | [Interacción dirigida por ID de prop](VERIFICATION_REPORT.md#interacción-con-props) |
| S08-10 | Verificar que las entidades dinámicas actualizan su estado durante el movimiento. | VERIFIED | [Estados en movimiento con deltas retrasados](VERIFICATION_REPORT.md#estados-en-movimiento) |
| S08-11 | Verificar el alta y la consistencia de entidades estáticas para clientes nuevos y existentes. | VERIFIED | [Alta y coherencia de entidades estáticas](VERIFICATION_REPORT.md#entidades-estáticas) |
| S08-12 | Recuperar entidades persistentes y su estado después de una sesión o reinicio. | VERIFIED | [Restauración transaccional de entidades](VERIFICATION_REPORT.md#recuperación-de-entidades) |
| S08-13 | Verificar creación y caducidad de entidades temporales. | VERIFIED | [Alta y vencimiento de entidades temporales](VERIFICATION_REPORT.md#entidades-temporales) |
| S08-14 | Sincronizar animaciones y comprobar que los observadores alcanzan el estado autorizado. | VERIFIED | [Animación y fase por observador](VERIFICATION_REPORT.md#animaciones-simuladas) |
| S08-15 | Replicar los estados de movimiento y sus transiciones. | VERIFIED | [Transiciones de marcha y asientos](VERIFICATION_REPORT.md#movimiento-del-avatar) |
| S08-16 | Replicar estados de salud tras cambios validados por el servidor. | VERIFIED | [Salud validada y recuperada](VERIFICATION_REPORT.md#salud-de-actores) |
| S08-17 | Sincronizar cambios de equipamiento entre observadores relevantes. | VERIFIED | [Equipamiento por zona y persistencia](VERIFICATION_REPORT.md#equipamiento-simulado) |
| S08-18 | Replicar acciones autorizadas y verificar su orden visible. | VERIFIED | [Orden de acciones autorizadas](VERIFICATION_REPORT.md#acciones-de-avatar) |
| S08-19 | Replicar daños validados y comprobar la coherencia del estado resultante. | VERIFIED | [Daños simulados y coherencia entre clientes](VERIFICATION_REPORT.md#daños-simulados) |
| S08-20 | Replicar condiciones ambientales y sus cambios entre clientes. | VERIFIED | [Condiciones ambientales entre zonas](VERIFICATION_REPORT.md#condiciones-ambientales) |
| S08-21 | Sincronizar la hora del mundo para clientes que entran en momentos diferentes. | VERIFIED | [Hora compartida y entradas escalonadas](VERIFICATION_REPORT.md#hora-del-mundo) |
| S08-22 | Replicar cambios de clima y convergencia al estado del servidor. | VERIFIED | [Clima e intensidad por revisión](VERIFICATION_REPORT.md#clima-simulado) |
| S08-23 | Sincronizar interacciones entre actores y entidades participantes. | VERIFIED | [Interacciones entre actor y prop](VERIFICATION_REPORT.md#interacciones-con-participantes) |
| S08-24 | Publicar y replicar eventos del mundo al conjunto de clientes pertinente. | VERIFIED | [Eventos globales y por entidad](VERIFICATION_REPORT.md#eventos-del-mundo) |
| S08-25 | Validar la propiedad de entidades y rechazar escrituras de propietarios no autorizados. | VERIFIED | [Propiedad de movimiento](VERIFICATION_REPORT.md#propiedad-de-movimiento) |
| S08-26 | Migrar autoridad con un traspaso coherente del estado y un único responsable activo. | VERIFIED | [Relevo con pasajero](VERIFICATION_REPORT.md#relevo-con-pasajero) |
| S08-27 | Verificar que el streaming incorpora y retira entidades al cambiar su disponibilidad para un cliente. | VERIFIED | [Altas y bajas espaciales](VERIFICATION_REPORT.md#altas-y-bajas-espaciales) |
| S08-28 | Demostrar que el culling descarta entidades irrelevantes y las recupera al volver a necesitarlas. | VERIFIED | [Reentrada con estado vigente](VERIFICATION_REPORT.md#reentrada-con-estado-vigente) |
| S08-29 | Dar prioridad a entidades relevantes bajo un presupuesto limitado de actualizaciones. | VERIFIED | [Presupuesto de prioridades](VERIFICATION_REPORT.md#presupuesto-de-prioridades) |
| S08-30 | Reutilizar entidades del pool con estado limpio y sin conservar referencias anteriores. | VERIFIED | [Reutilización limpia](VERIFICATION_REPORT.md#reutilización-limpia) |
| S08-31 | Verificar las transiciones permitidas del ciclo de vida desde creación hasta retirada. | VERIFIED | [Transiciones del ciclo de vida](VERIFICATION_REPORT.md#transiciones-del-ciclo-de-vida) |
| S08-32 | Garantizar identificadores de red únicos y referencias coherentes durante su vigencia. | VERIFIED | [Identidad de red al reconectar](VERIFICATION_REPORT.md#identidad-de-red-al-reconectar) |
| S08-33 | Replicar cambios de estado confirmados y proporcionar el estado inicial a nuevos observadores. | VERIFIED | [Estado inicial y cambios confirmados](VERIFICATION_REPORT.md#estado-inicial-y-cambios-confirmados) |
| S08-34 | Resolver actualizaciones incompatibles según una regla autoritativa reproducible. | VERIFIED | [Órdenes incompatibles sobre una puerta](VERIFICATION_REPORT.md#conflictos-sobre-una-puerta) |
| S08-35 | Recuperar una entidad o su estado válido tras pérdida de contexto o restauración del servidor. | VERIFIED | [Recuperación del mundo persistente](VERIFICATION_REPORT.md#recuperación-del-mundo-persistente) |
| S08-36 | Eliminar entidades y referencias asociadas sin dejar observadores o propietarios inconsistentes. | VERIFIED | [Retirada con ocupantes](VERIFICATION_REPORT.md#retirada-con-ocupantes) |
| S08-37 | Limitar la información de cada jugador a lo relevante para su ubicación y su estado. | VERIFIED | [Visibilidad por sesión](VERIFICATION_REPORT.md#visibilidad-por-sesión) |
| S08-38 | Comprobar que el servidor mantiene un mundo consistente tras cambios concurrentes y desconexiones. | VERIFIED | [Consistencia concurrente](VERIFICATION_REPORT.md#consistencia-concurrente) |
| S08-39 | Ejercitar todos los sistemas de sincronización del apartado con el adaptador simulado de VIMP. | VERIFIED | [Matriz de simulación](VERIFICATION_REPORT.md#matriz-de-simulación) |
| S08-40 | Comparar las capacidades del mundo con una referencia documentada y demostrar avances medibles en escenarios equivalentes. | VERIFIED | [Estabilidad en el límite de zona](VERIFICATION_REPORT.md#estabilidad-en-el-límite-de-zona) |

## 9. Sistema avanzado de vehículos

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S09-01 | Crear vehículos y verificar que su eliminación retira la entidad y las referencias a ella. | VERIFIED | [Retirada de flota](VERIFICATION_REPORT.md#retirada-de-flota) |
| S09-02 | Mantener el identificador persistente de cada vehículo tras reiniciar y reasociarlo a su entidad activa. | VERIFIED | [Identidad de flota persistente](VERIFICATION_REPORT.md#identidad-de-flota-persistente) |
| S09-03 | Replicar posición y rotación del vehículo y confirmar ambas transformaciones en observadores. | VERIFIED | [Posición y orientación de vehículos](VERIFICATION_REPORT.md#posición-y-orientación-de-vehículos) |
| S09-04 | Replicar velocidad y verificar que los observadores convergen al valor autoritativo. | VERIFIED | [Velocidad autoritativa](VERIFICATION_REPORT.md#velocidad-autoritativa) |
| S09-05 | Simular aceleración y validar su efecto sobre la velocidad y el desplazamiento. | VERIFIED | [Aceleración simulada](VERIFICATION_REPORT.md#aceleración-simulada) |
| S09-06 | Verificar que un cambio autorizado de dirección deja rumbo y trayectoria coherentes. | VERIFIED | [Rumbo y trayectoria](VERIFICATION_REPORT.md#rumbo-y-trayectoria) |
| S09-07 | Aplicar el frenado validado y comprobar la reducción de velocidad. | VERIFIED | [Frenado simulado](VERIFICATION_REPORT.md#frenado-simulado) |
| S09-08 | Replicar el estado del motor y verificar las transiciones de encendido y apagado. | VERIFIED | [Encendido y apagado](VERIFICATION_REPORT.md#encendido-y-apagado) |
| S09-09 | Mantener el combustible dentro de sus límites y sincronizar su consumo y reposición. | VERIFIED | [Consumo y reposición](VERIFICATION_REPORT.md#consumo-y-reposición) |
| S09-10 | Validar y replicar los daños y su efecto en el estado del vehículo. | VERIFIED | [Daño de vehículos](VERIFICATION_REPORT.md#daño-de-vehículos) |
| S09-11 | Replicar de forma independiente el estado de las puertas. | VERIFIED | [Puertas independientes](VERIFICATION_REPORT.md#puertas-independientes) |
| S09-12 | Replicar de forma independiente el estado de las ventanas. | VERIFIED | [Ventanas independientes](VERIFICATION_REPORT.md#ventanas-independientes) |
| S09-13 | Replicar los estados de luces y sus cambios autorizados. | VERIFIED | [Luces y autoridad](VERIFICATION_REPORT.md#luces-y-autoridad) |
| S09-14 | Registrar cambios de estado de cada rueda y replicarlos en el vehículo correcto. | VERIFIED | [Estado de las ruedas](VERIFICATION_REPORT.md#estado-de-las-ruedas) |
| S09-15 | Validar y sincronizar el estado de los componentes instalados. | VERIFIED | [Componentes instalados](VERIFICATION_REPORT.md#componentes-instalados) |
| S09-16 | Aplicar y replicar personalizaciones válidas del vehículo. | VERIFIED | [Pintura y acabado](VERIFICATION_REPORT.md#pintura-y-acabado) |
| S09-17 | Asignar conductor y comprobar que únicamente su sesión puede conducir. | VERIFIED | [Conducción exclusiva](VERIFICATION_REPORT.md#conducción-exclusiva) |
| S09-18 | Transportar pasajeros y replicar su posición durante el desplazamiento del vehículo. | VERIFIED | [Pasajeros en marcha](VERIFICATION_REPORT.md#pasajeros-en-marcha) |
| S09-19 | Asignar asientos distintos dentro de la capacidad prevista y liberar los que queden vacantes. | VERIFIED | [Capacidad y liberación de asientos](VERIFICATION_REPORT.md#capacidad-y-liberación-de-asientos) |
| S09-20 | Comprobar entrada y salida del vehículo con transiciones válidas y sin cambiar de sesión. | VERIFIED | [Entrada y salida en una sesión](VERIFICATION_REPORT.md#entrada-y-salida-en-una-sesión) |
| S09-21 | Transferir la autoridad de conducción al nuevo titular sin conservar permisos del anterior. | VERIFIED | [Traspaso de conducción](VERIFICATION_REPORT.md#traspaso-de-conducción) |
| S09-22 | Guardar y restaurar el estado persistente del vehículo tras un reinicio ordenado. | VERIFIED | [Guardado integral de flota](VERIFICATION_REPORT.md#guardado-integral-de-flota) |
| S09-23 | Recuperar vehículos válidos tras una interrupción y comprobar la integridad de los datos. | VERIFIED | [Recuperación tras interrupción](VERIFICATION_REPORT.md#recuperación-tras-interrupción) |
| S09-24 | Detectar vehículos abandonados y aplicarles la política de permanencia o retirada configurada. | VERIFIED | [Abandono configurable](VERIFICATION_REPORT.md#abandono-configurable) |
| S09-25 | Prevenir la duplicación de vehículos por reintentos de creación o restauración. | VERIFIED | [Creación idempotente por plaza](VERIFICATION_REPORT.md#creación-idempotente-por-plaza) |
| S09-26 | Interpolar instantáneas de vehículos conservando continuidad en sus transformaciones. | VERIFIED | [Interpolación de vehículos](VERIFICATION_REPORT.md#interpolación-de-vehículos) |
| S09-27 | Reconciliar la predicción del vehículo con el estado del servidor bajo retardo o pérdida. | VERIFIED | [Predicción tras pérdida de red](VERIFICATION_REPORT.md#predicción-tras-pérdida-de-red) |
| S09-28 | Resolver solicitudes simultáneas de control exclusivo con un solo ganador. | VERIFIED | [Control simultáneo del volante](VERIFICATION_REPORT.md#control-simultáneo-del-volante) |
| S09-29 | Simular colisiones de vehículos mediante adaptadores de prueba y validar sus efectos. | VERIFIED | [Colisión contra vehículo estacionado](VERIFICATION_REPORT.md#colisión-contra-vehículo-estacionado) |
| S09-30 | Representar estados físicos relevantes en el adaptador de prueba y comprobar sus transiciones. | VERIFIED | [Estados físicos simulados](VERIFICATION_REPORT.md#estados-físicos-simulados) |
| S09-31 | Identificar en las pruebas y en la documentación qué comportamiento corresponde al adaptador simulado y cuál requerirá integración real. | VERIFIED | [Alcance del simulador de vehículos](VERIFICATION_REPORT.md#alcance-del-simulador-de-vehículos) |

## 10. Sistema profesional de scripting Lua

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S10-01 | Ejecutar scripts Lua de servidor en el contexto dedicado. | VERIFIED | [Lua en el dedicado](VERIFICATION_REPORT.md#lua-en-el-dedicado) |
| S10-02 | Ejecutar scripts Lua de cliente con capacidades acordes a ese contexto. | VERIFIED | [Lua en el cliente](VERIFICATION_REPORT.md#lua-en-el-cliente) |
| S10-03 | Ejecutar módulos Lua compartidos en cliente y servidor y verificar el orden de carga. | VERIFIED | [Carga de Lua compartido](VERIFICATION_REPORT.md#carga-de-lua-compartido) |
| S10-04 | Planificar trabajo Lua mediante un scheduler con tiempos y orden observables. | VERIFIED | [Orden del planificador Lua](VERIFICATION_REPORT.md#orden-del-planificador-lua) |
| S10-05 | Crear, suspender y reanudar coroutines conservando su estado. | VERIFIED | [Corrutinas de Lua](VERIFICATION_REPORT.md#corrutinas-de-lua) |
| S10-06 | Ejecutar hilos cooperativos sin bloquear el tick principal. | VERIFIED | [Turnos cooperativos](VERIFICATION_REPORT.md#turnos-cooperativos) |
| S10-07 | Programar temporizadores y comprobar su activación y cancelación. | VERIFIED | [Activación y cancelación de temporizadores](VERIFICATION_REPORT.md#activación-y-cancelación-de-temporizadores) |
| S10-08 | Completar o cancelar tareas asíncronas y entregar su resultado al recurso correcto. | VERIFIED | [Cancelación y entrega asíncrona](VERIFICATION_REPORT.md#cancelación-y-entrega-asíncrona) |
| S10-09 | Emitir y recibir eventos locales en el contexto previsto. | VERIFIED | [Eventos locales tipados](VERIFICATION_REPORT.md#eventos-locales-tipados) |
| S10-10 | Transmitir eventos de red entre clientes y servidor con origen y destino comprobables. | VERIFIED | [Ida y vuelta de Lua por red](VERIFICATION_REPORT.md#ida-y-vuelta-de-lua-por-red) |
| S10-11 | Invocar callbacks y entregar resultados o errores al solicitante adecuado. | VERIFIED | [Resultados por solicitante](VERIFICATION_REPORT.md#resultados-por-solicitante) |
| S10-12 | Publicar y consumir exports entre recursos conforme a su contrato. | VERIFIED | [Contrato de exports](VERIFICATION_REPORT.md#contrato-de-exports) |
| S10-13 | Registrar y ejecutar comandos según el contexto y los permisos previstos. | VERIFIED | [Comandos por contexto](VERIFICATION_REPORT.md#comandos-por-contexto) |
| S10-14 | Mantener State Bags y replicar sus cambios a los suscriptores autorizados. | VERIFIED | [Estado replicado con autorización](VERIFICATION_REPORT.md#estado-replicado-con-autorización) |
| S10-15 | Serializar los tipos de datos admitidos y rechazar entradas fuera del contrato. | VERIFIED | [Serialización de valores Lua](VERIFICATION_REPORT.md#serialización-de-valores-lua) |
| S10-16 | Gestionar errores de Lua y registrar su origen sin detener recursos sanos. | VERIFIED | [Aislamiento de errores en ejecución](VERIFICATION_REPORT.md#aislamiento-de-errores-en-ejecución) |
| S10-17 | Detectar trabajo Lua problemático e interrumpirlo mediante el watchdog. | VERIFIED | [Watchdog de Lua](VERIFICATION_REPORT.md#watchdog-de-lua) |
| S10-18 | Imponer límites de tiempo o instrucciones por ejecución y verificar su cumplimiento. | VERIFIED | [Presupuesto por turno](VERIFICATION_REPORT.md#presupuesto-por-turno) |
| S10-19 | Imponer límites de memoria por recurso y recuperarse de su agotamiento. | VERIFIED | [Recuperación tras agotar memoria](VERIFICATION_REPORT.md#recuperación-tras-agotar-memoria) |
| S10-20 | Aislar estado, funciones y fallos entre recursos. | VERIFIED | [Aislamiento de máquinas Lua](VERIFICATION_REPORT.md#aislamiento-de-máquinas-lua) |
| S10-21 | Aplicar permisos efectivos a operaciones de scripts y rechazar las no autorizadas. | VERIFIED | [Permisos efectivos de scripts](VERIFICATION_REPORT.md#permisos-efectivos-de-scripts) |
| S10-22 | Medir tiempo y memoria por recurso y verificar el informe de profiling. | VERIFIED | [Perfilado por recurso](VERIFICATION_REPORT.md#perfilado-por-recurso) |
| S10-23 | Permitir depurar una incidencia con información del punto de ejecución y del contexto del recurso. | VERIFIED | [Diagnóstico de fallos Lua](VERIFICATION_REPORT.md#diagnóstico-de-fallos-lua) |
| S10-24 | Recargar código Lua en ejecución y comprobar la transición del recurso y sus suscripciones. | VERIFIED | [Recarga en ejecución](VERIFICATION_REPORT.md#recarga-en-ejecución) |
| S10-25 | Comprobar que RegisterNetEvent o su equivalente declara un evento apto para la red. | VERIFIED | [Registro de eventos de red](VERIFICATION_REPORT.md#registro-de-eventos-de-red) |
| S10-26 | Comprobar que AddEventHandler o su equivalente registra un manejador y lo invoca una vez por evento. | VERIFIED | [Alta de manejadores](VERIFICATION_REPORT.md#alta-de-manejadores) |
| S10-27 | Comprobar que RemoveEventHandler o su equivalente retira el manejador correcto. | VERIFIED | [Retirada de manejadores](VERIFICATION_REPORT.md#retirada-de-manejadores) |
| S10-28 | Comprobar que TriggerEvent o su equivalente despacha eventos locales con sus argumentos. | VERIFIED | [Entrega de argumentos locales](VERIFICATION_REPORT.md#entrega-de-argumentos-locales) |
| S10-29 | Comprobar que TriggerServerEvent o su equivalente entrega el evento del cliente al servidor. | VERIFIED | [Petición Lua al servidor](VERIFICATION_REPORT.md#petición-lua-al-servidor) |
| S10-30 | Comprobar que TriggerClientEvent o su equivalente entrega el evento a los clientes previstos. | VERIFIED | [Respuesta dirigida al cliente](VERIFICATION_REPORT.md#respuesta-dirigida-al-cliente) |
| S10-31 | Comprobar que RegisterCommand o su equivalente registra un comando y entrega sus argumentos. | VERIFIED | [Argumentos de comandos Lua](VERIFICATION_REPORT.md#argumentos-de-comandos-lua) |
| S10-32 | Comprobar que CreateThread o su equivalente inicia trabajo cooperativo. | VERIFIED | [Inicio de trabajo cooperativo](VERIFICATION_REPORT.md#inicio-de-trabajo-cooperativo) |
| S10-33 | Comprobar que Wait o su equivalente suspende la tarea durante el intervalo solicitado. | VERIFIED | [Espera cooperativa](VERIFICATION_REPORT.md#espera-cooperativa) |
| S10-34 | Comprobar que SetTimeout o su equivalente activa la devolución de llamada al vencer el plazo. | VERIFIED | [Ejecución al vencer el plazo](VERIFICATION_REPORT.md#ejecución-al-vencer-el-plazo) |
| S10-35 | Comprobar que Exports o su equivalente conserva la resolución y la invocación esperadas por el recurso consumidor. | VERIFIED | [Resolución de exports publicados](VERIFICATION_REPORT.md#resolución-de-exports-publicados) |
| S10-36 | Comprobar que GetPlayerIdentifiers o su equivalente devuelve los identificadores de jugador permitidos por el contrato. | VERIFIED | [Identificador decimal de sesión](VERIFICATION_REPORT.md#identificador-decimal-de-sesión) |
| S10-37 | Comprobar que GetPlayers o su equivalente enumera las sesiones de jugadores previstas. | VERIFIED | [Enumeración de jugadores](VERIFICATION_REPORT.md#enumeración-de-jugadores) |
| S10-38 | Comprobar que GetPlayerName o su equivalente consulta el nombre del jugador indicado. | VERIFIED | [Nombre por sesión](VERIFICATION_REPORT.md#nombre-por-sesión) |
| S10-39 | Comprobar que GetPlayerPing o su equivalente devuelve la latencia disponible de la sesión indicada. | VERIFIED | [Latencia por sesión](VERIFICATION_REPORT.md#latencia-por-sesión) |
| S10-40 | Comprobar que GetEntityCoords o su equivalente devuelve las coordenadas de la entidad solicitada. | VERIFIED | [Lectura de coordenadas](VERIFICATION_REPORT.md#lectura-de-coordenadas) |
| S10-41 | Comprobar que SetEntityCoords o su equivalente actualiza coordenadas con las validaciones previstas. | VERIFIED | [Actualización de coordenadas](VERIFICATION_REPORT.md#actualización-de-coordenadas) |
| S10-42 | Comprobar que DoesEntityExist o su equivalente distingue entidades vigentes y retiradas. | VERIFIED | [Existencia de entidades](VERIFICATION_REPORT.md#existencia-de-entidades) |
| S10-43 | Comprobar que CreateVehicle o su equivalente crea un vehículo mediante el adaptador autorizado. | VERIFIED | [Vehículos de recursos Lua](VERIFICATION_REPORT.md#vehículos-de-recursos-lua) |
| S10-44 | Comprobar que DeleteEntity o su equivalente elimina solo entidades permitidas y limpia referencias. | VERIFIED | [Retirada de entidades propias](VERIFICATION_REPORT.md#retirada-de-entidades-propias) |
| S10-45 | Comprobar que NetworkGetEntityOwner o su equivalente identifica el propietario de red vigente. | VERIFIED | [Propietario de red vigente](VERIFICATION_REPORT.md#propietario-de-red-vigente) |
| S10-46 | Verificar la semántica de lectura, escritura y propagación de State Bags que esperan los recursos migrados. | VERIFIED | [Semántica de State Bags](VERIFICATION_REPORT.md#semántica-de-state-bags) |
| S10-47 | Clasificar la aplicabilidad técnica de cada API de referencia y registrar las diferencias de comportamiento de VIMP. | VERIFIED | [Alcance técnico de Lua](VERIFICATION_REPORT.md#alcance-técnico-de-lua) |
| S10-48 | Definir contratos de entrada, salida y error para las APIs que dependerán del videojuego. | VERIFIED | [Contratos del mundo simulado](VERIFICATION_REPORT.md#contratos-del-mundo-simulado) |
| S10-49 | Validar los contratos de las APIs dependientes del videojuego con adaptadores simulados. | VERIFIED | [Pruebas de contratos de mundo](VERIFICATION_REPORT.md#pruebas-de-contratos-de-mundo) |
| S10-50 | Vincular cualquier afirmación de compatibilidad completa con resultados reproducibles para todo el alcance que declare. | VERIFIED | [Reproducción de la matriz Lua](VERIFICATION_REPORT.md#reproducción-de-la-matriz-lua) |

## Controles de cierre

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| G01 | Identificar los requisitos originales y documentar sus dependencias | VERIFIED | [Alcance y secuencia del bloque 2](VERIFICATION_REPORT.md#bloque-2-revisión-de-entrada) |
| G02 | Revisar archivos modificados, archivos nuevos y dependencias | VERIFIED | [Inventario del bloque 02](VERIFICATION_REPORT.md#inventario-del-bloque-02) |
| G03 | Comprobar compatibilidad de licencias y procedencia | VERIFIED | [Procedencia del bloque 02](VERIFICATION_REPORT.md#procedencia-del-bloque-02) |
| G04 | Compilar las configuraciones aplicables en el SHA de cierre | VERIFIED | [Compilación del bloque 02](VERIFICATION_REPORT.md#compilación-del-bloque-02) |
| G05 | Pasar todas las pruebas aplicables a la revisión de cierre | VERIFIED | [Pruebas del bloque 02](VERIFICATION_REPORT.md#pruebas-del-bloque-02) |
| G06 | Verificar integración, estabilidad y regresiones | VERIFIED | [Regresiones del bloque 02](VERIFICATION_REPORT.md#regresiones-del-bloque-02) |
| G07 | Completar la revisión defensiva de seguridad y estabilidad | VERIFIED | [Revisión defensiva del bloque 02](VERIFICATION_REPORT.md#revisión-defensiva-del-bloque-02) |
| G08 | Medir rendimiento cuando corresponda en escenarios reproducibles | VERIFIED | [Mediciones del bloque 02](VERIFICATION_REPORT.md#mediciones-del-bloque-02) |
| G09 | Actualizar documentación de arquitectura, protocolos, simulación y API | VERIFIED | [Documentación del bloque 02](VERIFICATION_REPORT.md#documentación-del-bloque-02) |
| G10 | Registrar evidencia rastreable por tarea y revisión | VERIFIED | [Trazabilidad del bloque 02](VERIFICATION_REPORT.md#trazabilidad-del-bloque-02) |
| G11 | Superar la auditoría independiente del SHA de cierre | VERIFIED | [Auditoría independiente del bloque 02](VERIFICATION_REPORT.md#auditoría-independiente-del-bloque-02) `46300dae8e47b77d7d5d3223d244894201a5ee1b` |
| G12 | Consolidar y cotejar el acta de cierre | VERIFIED | [Acta de cierre del bloque 02](VERIFICATION_REPORT.md#acta-de-cierre-del-bloque-02) |
