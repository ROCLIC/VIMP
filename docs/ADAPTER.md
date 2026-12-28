# Contrato de adaptación

Un adaptador que solo implemente posiciones conserva la actualización con giro cero. Para ángulos distintos de cero debe implementar `drive_vehicle` y aplicar posición y orientación juntas. La antigua alternativa descartaba el ángulo y aceptaba el movimiento. Ahora lo rechaza sin mover el vehículo. El proveedor simulado y el contrato dedicado ya implementan esta operación. La prueba de migración de un proveedor mínimo conserva la ruta sin giro.

Tras restaurar una entidad, conservar la correspondencia de claves persistentes y referencias actuales. Destruir y volver a crear invalida la referencia anterior. Reconstruir el índice de interés al modificar el conjunto o las posiciones antes de consultar. Se rechaza una cantidad distinta a la indexada, pero el mismo tamaño no garantiza que las posiciones sigan vigentes.

El servidor dedicado usa `IGameAdapter` para consultar entidades, cambiar posiciones,
crear o retirar objetos y aplicar eventos. El transporte, el directorio, el panel y
la verificación de invitaciones operan fuera del adaptador.

El proveedor enlazado crea `MockGameAdapter` y el escenario de demostración. `--world empty`
omite el escenario para que los clientes y los recursos creen sus propias entidades.
El escenario conoce sus propios identificadores y mantiene por separado los objetos de
jugadores y recursos. El servidor recibe la referencia del vehículo demostrativo desde
la composición de la aplicación.

## Referencia espacial del cliente

Durante `IClientAdapter::present`, `ClientFrame::local_target()` devuelve una copia de la entidad del jugador a pie o del vehículo para conductor y pasajeros. El proveedor puede usarla como referencia de cámara y escucha. La copia conserva la transformación y la animación recibidas aunque caduque la vista prestada. La función rechaza secuencias nulas, vistas demasiado grandes, asientos incoherentes, identificadores ausentes o duplicados, coordenadas no finitas y estados inválidos del objetivo. Ante una ausencia espera al siguiente cuadro y evita seleccionar automáticamente otra entidad.

Este contrato no controla dispositivos, no ejecuta funciones de juegos ni envía coordenadas al servidor. La validación usa entidades simuladas y el envío real de cuadros de VIMP. La cámara, la salida de audio, los recursos del juego y las interfaces reales requieren un proveedor autorizado y pruebas posteriores.

## Invariantes para una integración

- Llama al adaptador desde el hilo de simulación. La recepción de entradas externas debe
  alimentar el ciclo de simulación a través de un despacho acotado.
- Mantén IDs opacos, estables durante la vida de cada entidad y distintos tras reutilizarla.
  Una referencia caducada no debe modificar otra entidad.
- Entrega coordenadas finitas en unidades de mundo. El protocolo actual las cuantiza a
  milímetros y el servidor valida los límites antes de publicar un snapshot.
- Haz que el servidor conserve la autoridad sobre el movimiento, el control de vehículos
  y las operaciones de los recursos. Valida las entradas antes de tocar el entorno recibido.
- Arranca el adaptador antes de escuchar conexiones y cierra sesiones y recursos antes
  de liberar el mundo.

## Validación al conectar un adaptador

1. Ejecuta las pruebas de alta y baja de entidades, caducidad de IDs, posiciones límite
   y reinicio del mundo.
2. Verifica conexión simultánea, observación, predicción, reconciliación y transferencia
   de un vehículo.
3. Ejecuta un recurso Lua y comprueba que la parada del recurso retire sus propios objetos.
4. Prueba la apertura del servidor desde el panel, la parada durante una sesión y la
   recuperación tras una configuración inválida.
5. Mide capacidad y tráfico en el entorno autorizado. La Alpha replica hasta 64 entidades
   completas con `--world-capacity 64` y conserva una vista de 11 para observadores antiguos.
   Los escenarios mayores requieren validar replicación por relevancia.

La integración con GTA VI requerirá interfaces y materiales autorizados, un modelo de
autoridad confirmado en el entorno real y pruebas sobre las capacidades que ofrezca.

## Flota de prueba y recuperación

En la rama principal, el dedicado puede arrancar con 1 a 32 vehículos en el mundo
`demo`. La opción `--world-capacity`, si se indica, debe reservar una entidad más
que el número de vehículos para el resto del escenario.

```powershell
.\bin\vimp-server.exe --world demo --demo-vehicles 2 --vehicle-db .\flota.sqlite
```

Abre dos clientes con nombres distintos y `--drive east` para ocupar dos vehículos.
Cada asiento se asigna de forma exclusiva. Al terminar una sesión, el siguiente
conductor recibe ese vehículo desde su última posición aplicada por el servidor.

Para probar los asientos durante una sesión, abre dos clientes con `--interactive walk`
y nombres distintos. Con ambos cerca del mismo coche, pulsa **E** en uno y **P** en el
otro. El primero puede conducir con **W/A/S/D** y el pasajero se desplaza con el coche.
Pulsa **F** en cualquier cliente para volver a caminar dentro de la misma sesión.
Cada coche admite un conductor y hasta tres pasajeros en la simulación.

Con `--vehicle-db`, el dedicado recupera las coordenadas X, Y y Z por número de
vehículo al arrancar. Cada arranque comienza con todos los asientos disponibles.
El esquema 2 añade `vehicle_state` y guarda en la misma transacción orientación,
rapidez, motor, combustible, daño, puertas, ventanas, luces, ruedas, componentes,
pintura y acabado. La simulación usa un depósito de 60 l, consume 1 ml por 10 m
con el motor encendido y admite repostaje en reposo con el motor apagado.
La distancia parcial inferior a 10 m y las fracciones de cm/s son transitorias.

Al abrir una base de flota del esquema 1, el servidor conserva las posiciones,
añade la tabla de estado y actualiza la versión en una transacción. Los vehículos
sin estado previo reciben los valores iniciales. Si necesitas volver a la Alpha
que solo admite el esquema 1, conserva una copia antes de abrir la base con esta
revisión. Esa Alpha rechaza la versión 2.
El servidor comprueba cambios una vez por segundo, guarda la flota en una transacción
de SQLite desde un hilo de trabajo y confirma el último guardado al cerrar. Tras una
interrupción brusca, el arranque recupera el último lote confirmado. Al reducir el
tamaño de la flota se conservan las posiciones de los números que vuelvan a habilitarse.

Usa un archivo SQLite de flota por instancia. La prueba `vimp-vehicle-fleet-smoke`
conduce dos vehículos, comprueba el estado autoritativo con un observador y reinicia
el dedicado con el mismo archivo. `vimp-vehicle-seating-smoke` usa el teclado de dos
clientes para entrar, conducir con un pasajero, salir y volver a entrar.
[Protocolo de conducción](PROTOCOL.md#catálogo-y-vehículos).

## Entidades persistentes

La [API de persistencia](../server/world_checkpoint.hpp) recibe una selección
explícita de entidades. Cada clave persistente es un entero positivo de 32 bits
elegido por el escenario. Su valor es el ID de red actual. Por ejemplo, antes
de apagar el adaptador con dos entidades existentes se puede ejecutar

```cpp
vimp::save_checkpoint("mundo.sqlite", adapter, {{70, doorId}, {90, workerId}});
```

La operación reemplaza la selección anterior en una transacción SQLite. Guarda
tipo, actividad, salud, equipo y coordenadas de hasta 1024 entidades. Las copias anteriores
sin salud o equipo reciben por defecto 100 y ningún accesorio, respectivamente.
El esquema solo se actualiza al guardar. No admite jugadores, entidades
temporales ni tráfico. Usa un archivo independiente de las bases de flota y recursos.
Ejecuta estas operaciones al iniciar o cerrar el mundo, fuera del ciclo de ticks.

```powershell
.\bin\vimp-server.exe --world empty --world-capacity 32 --restore-world .\mundo.sqlite
```

El dedicado lee la copia antes de iniciar los scripts. La opción de consola
no escribe al cerrar. En modo demo, reserva espacio también para la flota y el
objeto inicial. Si faltan plazas, se revierte la incorporación y falla el inicio.
La función `restore_checkpoint` devuelve la relación de claves persistentes
con los IDs asignados por el nuevo mundo. No reutilices IDs de sesiones previas.

## Alcance de la simulación de vehículos

Los casos de S09 usan el mundo local de VIMP. Se pueden repetir con
`ctest --preset windows-mingw --output-on-failure`. Para revisar un caso
individual, usa el nombre completo de la segunda columna con
`build/windows-mingw/bin/vimp-tests.exe --gtest_filter=NOMBRE`.

| Alcance | Caso reproducible | Qué comprueba VIMP | Pendiente en el adaptador del juego |
|---|---|---|---|
| S09-01 a 02 | `VehiclePositionStoreTest.PersistentSlotsRebindAfterRetirementAndRestart` | Claves de flota independientes del ID de red | Asociar identificadores válidos al cargar modelos y zonas |
| S09-03 a 04 | `NetworkTest.VehiclePoseReplicatesAllAxesAndPositionAcrossMixedViews` y `NetworkTest.VehicleSpeedConvergesForMovingStoppedAndLateObservers` | Posición en metros, ángulos y rapidez por observador | Convertir ejes, unidades y orientación nativa |
| S09-05 a 07 | `Entities.VehicleAccelerationIntegratesDistanceAndClampsAtCruiseLimit`, `NetworkTest.SteeringFollowsAuthorizedCardinalStepsAndKeepsOtherAxes` y `Entities.BrakingStopsAtZeroWithoutReverseOrResidualTravel` | Integración plana a aceleración constante y pasos cardinales del conductor | Conectar controles, dirección continua y dinámica de cada vehículo |
| S09-08 a 10 | `NetworkTest.EngineTransitionsReplicateAndAllowBrakingWhileOff`, `NetworkTest.FuelConsumptionAndRefillConvergeWithoutOverflow` y `NetworkTest.VehicleDamageClampsAndDisablesOnlyTheAffectedEngine` | Motor, consumo, frenado y daño de 0 a 100 | Leer y aplicar cambios a las entidades nativas |
| S09-11 a 16 | `NetworkTest.VehicleParts*:*DriverLights*:*VehicleCustomization*` | Estados por pieza, titular, color RGB y acabado | Resolver piezas disponibles por modelo, sus índices y la representación visual |
| S09-17 a 21 | `NetworkTest.DynamicPassengersFollowTheCarAndAConnectionDropFreesTheirSeat` y `NetworkTest.AuthorityHandoffKeepsPassengerAndSeparatesFormerDriversInput` | Un conductor y tres plazas, relevo sin cambiar de sesión | Consultar asientos y puntos de acceso, reproducir animaciones de entrada y salida |
| S09-22 a 25 | `VehiclePositionStoreTest.*:*Abandonment*:*RepeatedFleet*` | Transacciones, caducidad y reintentos por plaza | Validar la disponibilidad de modelos al restaurar |
| S09-26 a 28 | `WorldInterpolation.VehicleBlendsShortestArcAndHoldsDiscretePartsUntilArrival`, `NetworkTest.DrivingPredictionCorrectsAfterLostInputAndDelayedEngineStop` y `NetworkTest.ConcurrentSeatClaimsAndDisconnectPreserveWorldInvariants` | Arco corto, corrección de posición y exclusividad ante solicitudes concurrentes | Medir continuidad en pantalla y latencia con los controles reales |
| S09-29 a 30 | `NetworkTest.SweptCollisionStopsAtContactAndReplicatesDamageOnce` y `Entities.VehicleMotionTransitionsPreserveInertiaUntilBraked` | Contacto con vehículo estacionado y estados derivados de movimiento y motor | Usar las formas, masas, superficies, suspensión e impactos nativos |

La conducción por red conserva pasos de 0,5 m, con norte en +Y y este en +X.
El adaptador permite ensayar por separado aceleraciones y frenadas de hasta
20 m/s² en intervalos de 1 a 1000 ms. El escenario que usa la API decide cuándo
integrar esos pasos. La colisión es una consulta explícita de barrido entre dos
esferas de radio 1 m. Detiene la móvil y aplica daño a ambas. No hay resolución
general de cuerpos rígidos ni detección automática de todos los pares en el dedicado.
Las opciones de piezas representan datos simulados. La verificación se limita a
estas interfaces y a la réplica observada por los clientes de VIMP.

## Matriz de sincronización del mundo

Los casos de [NetworkTest](../tests/network_tests.cpp) usan el adaptador simulado
de VIMP, el servidor y clientes locales. Cada fila señala una prueba de integración.
El [informe](VERIFICATION_REPORT.md) amplía los casos con pruebas de componentes,
presupuestos y condiciones de fallo. La simulación verifica mensajes y estado
observable. Quedan fuera el renderizado del juego, sus animaciones nativas y su física.

En Windows, tras compilar el perfil de pruebas, ejecuta
`ctest --preset windows-mingw --output-on-failure`. Para aislar una fila usa
`build/windows-mingw/bin/vimp-tests.exe --gtest_filter=NetworkTest.NOMBRE`
sustituyendo NOMBRE por el caso de la tercera columna.

| ID | Cobertura | Caso |
|---|---|---|
| S08-01 | Replicar el alta, posición y retirada de jugadores entre observadores relevantes. | `ReplicatesPlayerLifecycleOnlyToRelevantObservers` |
| S08-02 | Replicar el estado de vehículos en sesiones con conductor y observadores. | `VehicleSeatsAndMovementRecoverAfterABriefTransportOutage` |
| S08-03 | Replicar peatones simulados y verificar la continuidad de sus estados al cambiar de zona. | `PedestrianKeepsIdentityAndCurrentStateAcrossZones` |
| S08-04 | Distinguir y replicar NPC con estados propios en un escenario de prueba. | `NpcStatesRemainIndependentInMixedViews` |
| S08-05 | Replicar generación, movimiento y retirada de entidades de tráfico. | `TrafficTripsReplicateFromSpawnToRetirement` |
| S08-06 | Replicar el estado de agentes policiales simulados según la relevancia de cada observador. | `OfficersFollowEachObserversAreaOfInterest` |
| S08-07 | Replicar estados y movimiento de animales simulados. | `AnimalsReplicateMovementAndIndependentActivities` |
| S08-08 | Sincronizar posición y estado de objetos genéricos entre observadores relevantes. | `ObjectStateAndPositionStayInsideTheRelevantView` |
| S08-09 | Replicar props identificables e interacciones con ellos en el escenario simulado. | `PropInteractionsTargetOnlyTheReachableInstance` |
| S08-10 | Verificar que las entidades dinámicas actualizan su estado durante el movimiento. | `AnimalsReplicateMovementAndIndependentActivities` |
| S08-11 | Verificar el alta y la consistencia de entidades estáticas para clientes nuevos y existentes. | `StaticEntitiesMatchForExistingAndJoiningClientsAcrossFragments` |
| S08-12 | Recuperar entidades persistentes y su estado después de una sesión o reinicio. | `PersistentStateSurvivesRestartAndRejectedSaves` |
| S08-13 | Verificar creación y caducidad de entidades temporales. | `TemporaryEntitiesExpireAtDeadlineWithoutTouchingReplacement` |
| S08-14 | Sincronizar animaciones y comprobar que los observadores alcanzan el estado autorizado. | `AnimationConvergesAtCurrentPhaseForLateAndExistingObservers` |
| S08-15 | Replicar los estados de movimiento y sus transiciones. | `ObserversFollowPlayerLocomotionThroughSeatChanges` |
| S08-16 | Replicar estados de salud tras cambios validados por el servidor. | `HealthChangesAreValidatedAndPreserveAnimations` |
| S08-17 | Sincronizar cambios de equipamiento entre observadores relevantes. | `EquipmentTracksRelevanceAndPreservesActorHealth` |
| S08-18 | Replicar acciones autorizadas y verificar su orden visible. | `ActorActionsArriveInOrderOnlyInsideThePublishedView` |
| S08-19 | Replicar daños validados y comprobar la coherencia del estado resultante. | `ValidatedDamageReplicatesOnlyTheResultAndNeverUnderflows` |
| S08-20 | Replicar condiciones ambientales y sus cambios entre clientes. | `EnvironmentChangesReachBothZonesAndLateClientsWithoutPositionChanges` |
| S08-21 | Sincronizar la hora del mundo para clientes que entran en momentos diferentes. | `WorldClockConvergesAcrossMidnightForStaggeredJoinsAndPause` |
| S08-22 | Replicar cambios de clima y convergencia al estado del servidor. | `WeatherConvergesAfterConcurrentChangesAndLateJoin` |
| S08-23 | Sincronizar interacciones entre actores y entidades participantes. | `InteractionIdentifiesBothParticipantsOnlyInTheirSharedView` |
| S08-24 | Publicar y replicar eventos del mundo al conjunto de clientes pertinente. | `WorldEventsReachSubscribedObserversOfTheirSource` |
| S08-25 | Validar la propiedad de entidades y rechazar escrituras de propietarios no autorizados. | `MovementOwnershipRejectsAnotherSessionsInputAndPreservesDriver` |
| S08-26 | Migrar autoridad con un traspaso coherente del estado y un único responsable activo. | `AuthorityHandoffKeepsPassengerAndSeparatesFormerDriversInput` |
| S08-27 | Verificar que el streaming incorpora y retira entidades al cambiar su disponibilidad para un cliente. | `InterestSeparatesPlayersAndSupportsLegacyObservers` |
| S08-28 | Demostrar que el culling descarta entidades irrelevantes y las recupera al volver a necesitarlas. | `CullingRestoresOnlyCurrentActorStateAfterHiddenChanges` |
| S08-29 | Dar prioridad a entidades relevantes bajo un presupuesto limitado de actualizaciones. | `InterestLimitsADenseWorldToTheNearestEntities` |
| S08-30 | Reutilizar entidades del pool con estado limpio y sin conservar referencias anteriores. | `ClientsFollowEntityCreationDestructionAndSlotReuse` |
| S08-31 | Verificar las transiciones permitidas del ciclo de vida desde creación hasta retirada. | `TemporaryEntitiesExpireAtDeadlineWithoutTouchingReplacement` |
| S08-32 | Garantizar identificadores de red únicos y referencias coherentes durante su vigencia. | `FreshReconnectRetiresOldNetworkIdInEveryObserverView` |
| S08-33 | Replicar cambios de estado confirmados y proporcionar el estado inicial a nuevos observadores. | `AnimationConvergesAtCurrentPhaseForLateAndExistingObservers` |
| S08-34 | Resolver actualizaciones incompatibles según una regla autoritativa reproducible. | `ConflictingPropWritesFollowTheSameServerOrderForBothActors` |
| S08-35 | Recuperar una entidad o su estado válido tras pérdida de contexto o restauración del servidor. | `PersistentStateSurvivesRestartAndRejectedSaves` |
| S08-36 | Eliminar entidades y referencias asociadas sin dejar observadores o propietarios inconsistentes. | `RetiredVehicleReleasesLegacyDriverAndPassengerWithoutRebindingReplacement` |
| S08-37 | Limitar la información de cada jugador a lo relevante para su ubicación y su estado. | `InteractionIdentifiesBothParticipantsOnlyInTheirSharedView` |
| S08-38 | Comprobar que el servidor mantiene un mundo consistente tras cambios concurrentes y desconexiones. | `ConcurrentSeatClaimsAndDisconnectPreserveWorldInvariants` |

## Contratos de mundo para recursos Lua

El anfitrión entrega un IGameAdapter inicializado y un PlayerRoster vigente
durante el turno. Toda llamada de mundo usa el hilo del servidor. Cada VM
dispone de cuatro plazas entre objetos y vehículos, y ocho operaciones de
mundo por presupuesto de ejecución. Las entradas de posición son tres
números finitos por eje dentro de ±1 000 000 en el adaptador simulado.

| Operación Lua | Contrato del anfitrión | Resultado y error |
|---|---|---|
| world.spawn_object y world.spawn_vehicle | spawn_entity con Position y EntityKind correspondiente | Handle entero local o nil si faltan plazas, presupuesto o posición válida |
| world.get_position | position del ID asociado al handle propio | x, y, z o tres nil |
| world.set_position | update_entity con ID propio y Position | true al actualizar, false por rechazo o posición inválida |
| world.exists | position del ID vigente | true si se resolvió, false si no existe o se agotó el presupuesto |
| world.remove | despawn_entity sobre el ID propio | Resultado booleano del adaptador. Al intentar la baja se invalida la referencia local |
| world.owner | Consulta de control activo suministrada por el servidor en PlayerRoster | ID decimal, "0" para control del servidor o nil sin consulta disponible o referencia válida |

El presupuesto agotado o un handle desconocido impiden la operación.
Un error inesperado del adaptador se propaga al control de fallos del recurso.
Crear un vehículo no lo incorpora automáticamente a la flota conducible.
Para probar conducción el anfitrión lo registra antes de iniciar la simulación.
La propiedad local del recurso y el control de movimiento son independientes.
La integración con un videojuego deberá suministrar el adaptador y validar
sus propias unidades, disponibilidad, ciclo de vida y errores.

## Procedencia del registro nativo

| ID de VIMP | Función | Origen comprobado | Entorno |
| --- | --- | --- | --- |
| 1 | runtime_name | Constante del núcleo | Ambos |
| 2 | length_2d | Cálculo con std::hypot | Ambos |
| 3 | owned_exists | ScriptRuntime resuelve un identificador propio mediante IGameAdapter::position | Servidor simulado con permiso world |

Los identificadores son internos de VIMP. El catálogo de producción solo admite los contratos de esta tabla y se verifica desde el SDK. El punto de extensión C++ está reservado al anfitrión de confianza. No se registran direcciones de memoria, desplazamientos ni funciones internas de GTA VI. Para evaluar cualquier futura incorporación se exige fuente autorizada verificable, versión concreta, permiso de uso, revisión de procedencia y una prueba reproducible separada del simulador. Sin esas evidencias queda fuera del catálogo.

## Dedicated provider lifecycle

The dedicated application now uses [IServerAdapter and IServerScenario](../adapters/interface/server_adapter.hpp). The current [build](../CMakeLists.txt) selects one provider via `vimp_server_provider`. The [mock provider](../adapters/mock/server_provider.cpp) is the only implementation shipped here. A replacement must supply both factory functions, preserve the existing server-facing contracts and pass the same conformance tests. This is a C++ source boundary, not a binary plugin ABI. No code or libraries are loaded from resources.

1. Construct a fresh, uninitialized adapter for the configured entity capacity. `AdapterSession` holds exclusive ownership and initializes it on the simulation thread. A null provider is rejected. After a failed start, shutdown must tolerate partial initialization.
2. The demo factory receives a borrowed adapter and an optional slot-ordered position list. An empty world skips this factory. Restore persistent state before exposing the server. All hosts must implement vehicle orientation, state, lights, prop interactions and expiry explicitly.
3. Network input is validated by the session owner. Resource calls retain their permissions. Read positions and actors through the existing stateful interface. Expire temporary handles before stepping the scenario. Observers consume validated views through the existing protocol.
4. Shut down consumers before the adapter. The scenario, resource runtimes and server are scoped inside the provider lifetime. A failed tick unwinds the same lifetime. The engine outlives the provider.

[Contract tests](../tests/network_tests.cpp) exercise initialization failure, exception cleanup, empty-world startup, failed fleet creation, spawn rollback, invalid yaw and valid pose retention. The single-entity substitute exercises lifecycle behavior independently of the full simulation. It does not provide a second game integration.

## Client presentation and intent

[ClientFrame](../adapters/interface/client_adapter.hpp) is a synchronous view borrowed during `present`. Copy values that must survive the callback. The client owns the interpolated transforms and applies local prediction before presentation. Each frame carries at most 64 entities, the local assignment, optional vehicle and seat, and available day time, weather and environment. The scene uses VIMP protocol value types. Missing negotiated details remain optional. A running clock needs an offset estimate. Rendering before the first valid world or outside an active session returns false.

`Client::sample_movement` reads at most one cardinal direction when prediction can accept input. Invalid directions do not consume sequence numbers. The server owns the actual transform. Continue to use the typed action, interaction and world event sinks on Client. Server actor state and vehicle operations belong to IServerAdapter. Mock transform batches now check all positions and IDs before writing up to 1024 changes. [Client and server tests](../tests/network_tests.cpp) run against the simulated provider. No game API is assumed.

## Server-owned attachments

Dedicated providers implement `attach(child, parent, offset)` and `detach(child)`. Rebuild external providers implementing IServerAdapter with these two operations. The mock accepts one level of objects or props on a live parent. Offsets are translations along world axes within ±32 units per axis. There is no rotation inheritance or bone binding. Direct moves of a child fail. Detach, parent removal and an offset crossing the world boundary leave the last valid world position intact. Removal of the child releases the link. IDs include the generation. Server code controls membership. No client packet grants this authority.

Links are transient. A checkpoint of a selected entity contains its absolute position. A provider must recreate links after restore if required. [Wire negotiation](PROTOCOL.md#attachment-extension).

A locally predicted player carries attached props by the same displacement until the authoritative acknowledgement. The correction applies to the sampled presentation only. The authoritative snapshot and interpolation history remain unchanged. Presentation suppresses links while negotiation is pending or declined.
