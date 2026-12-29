# Arquitectura de VIMP 0.1.11

## Ciclo de ejecución del Core

Durante los mensajes de inicio y cierre, una llamada recursiva a `initialize()` desde el destino de registro se rechaza con `std::logic_error`. Al cerrar se intenta vaciar el registro incluso si falla el mensaje final. Si el destino sigue fuera de servicio, la entrega no se garantiza. El contrato se limita al hilo de la aplicación.

`Engine::run` se llama desde el hilo de aplicación, requiere tick y condición de salida y rechaza bucles anidados. Cualquiera de los callbacks puede pedir `shutdown()`. Se completa la función que se está ejecutando y se omiten los callbacks posteriores y la espera. Un tick que devuelve el control normalmente se contabiliza incluso si pidió el cierre. Un tick que lanza una excepción no se contabiliza. La excepción se propaga, el bucle libera su estado y el registro de cierre conserva el recuento final. Tras cerrar se puede inicializar de nuevo una vez que haya salido el bucle. Este contrato no habilita acceso concurrente desde otros hilos.

The dedicated binary now selects its world implementation through a [provider contract](ADAPTER.md#dedicated-provider-lifecycle). The [entry audit](MASTER_AUDIT.md) describes the earlier revision and the remaining deployment limits.

La aplicación funciona sin un videojuego. El servidor decide cuándo una conexión obtiene
una sesión, qué mensajes admite y cuándo la cierra. Los clientes no asignan identificadores.

[Estado y ejemplos de las interfaces](INTERFACES.md).

## Módulos actuales

| Módulo | Responsabilidad | Dependencias directas |
|---|---|---|
| `engine/core` | Configuración, versión, logging, ciclo y tiempo | spdlog, nlohmann-json |
| `engine/protocol` | Tipos de mensajes y codificación binaria | Biblioteca estándar |
| `engine/networking` | Runtime RAII de GNS, envío, cuotas y ventana de PING | core, protocol, GameNetworkingSockets |
| `engine/entities` | Identificadores generacionales, ciclo de vida y componentes de posición | EnTT |
| `engine/scripting` | VMs Lua de servidor y cliente, watchdog, eventos y acceso a operaciones por contexto | Lua, sol2, contratos de recurso y adaptador |
| `engine/resources` | Manifiestos, selección, dependencias y ciclo de vida de recursos | scripting, nlohmann-json |
| `engine/resources/resource_database` | Persistencia asíncrona con espacio de claves por recurso | SQLite y contratos de almacenamiento, libpq o Connector/C opcionales |
| `engine/voice` | Captura, códec y salida de voz | miniaudio, Opus y Threads |
| `engine/synchronization` | Captura, cuantización, relevancia, ensamblado de estados e interpolación | protocol, tipos de entidades |
| `server` | Admisión, sesiones, invitaciones, estado autoritativo y asientos | networking, synchronization, OpenSSL Crypto |
| `server/vehicle_position_store` | Persistencia en segundo plano de posiciones y estado de la flota simulada, esquema 2 | SQLite y tipos del protocolo de movimiento |
| `server/world_checkpoint` | Guardado y restauración transaccional de entidades persistentes del simulador | SQLite y tipos de entidades |
| `client` | Sesiones, RTT, snapshots y respuesta local al movimiento y a cambios de asiento | networking, synchronization, audio |
| `adapters/interface` | Contratos de proveedor y presentación | Tipos de entidades, valores de protocolo y biblioteca estándar |
| `adapters/mock` | Estado simulado en memoria y eventos | interface, entities, límite de protocolo |
| `sdk` | Creación, validación, análisis estático de manifiestos y perfil local de recursos | resources, mock, nlohmann-json |
| `launcher` | Cliente Windows nativo para elegir un servidor y abrir vimp-client | Win32, WinHTTP, protocolo |
| `services` | Directorio, presencia, panel, cuentas de operador, emisión de invitaciones y supervisión del dedicado | Python, SQLite, ejecutable del dedicado y estado local |
| `tests` | Verificación unitaria, red y procesos | Módulos anteriores, GoogleTest, Python |

```mermaid
flowchart TD
  ServerExecutable[vimp-server] --> Server
  ServerExecutable --> Provider[vimp_server_provider]
  Provider --> MockGameAdapter
  MockGameAdapter --> IServerAdapter
  IServerAdapter --> IStatefulGameAdapter
  IStatefulGameAdapter --> IGameAdapter
  Client --> IClientAdapter
  ResourceManager --> IResourceRuntime
  ScriptRuntime --> IResourceRuntime
  ClientExecutable[vimp-client] --> Client
  Server --> Networking
  Client --> Networking
  Networking --> Core
  Networking --> Protocol
  Networking --> GameNetworkingSockets
```

Los ejecutables componen los módulos y sus tiempos de vida. El núcleo no conoce ni el servidor
ni los adaptadores. El protocolo no depende del transporte. No hay referencias circulares.

## Concurrencia y propiedad

Cada proceso tiene un `NetworkRuntime`, que vive más que todos sus servidores y clientes.
GameNetworkingSockets tiene un runtime global propio; una guardia impide poseerlo dos veces
simultáneamente. Las aplicaciones lo inicializan una vez y lo destruyen al terminar el proceso.
Las pruebas comparten una única inicialización para todo el ejecutable.

La lógica de aplicación es monohilo. `Server::poll`, `Client::poll` y las operaciones de los
adaptadores se ejecutan desde el hilo principal. GNS mantiene sus hilos internos de transporte.
Los módulos de aplicación no son una API concurrente: acceder desde varios hilos requiere una
capa explícita de despacho, aún no implementada.

El trabajador SQLite de recursos escribe y consulta fuera del hilo principal. El hilo de
aplicación recibe un lote terminado y ejecuta su consumidor fuera del mutex del trabajador.
Se pueden encolar operaciones nuevas durante esa entrega. Los resultados pendientes por
rechazo o excepción conservan su orden y su cuota hasta que el consumidor los acepta.
[Pruebas de concurrencia y cierre](VERIFICATION_REPORT.md#entrega-concurrente-de-resultados-sqlite).

El servidor recibe cambios de conexión por callback. El callback obtiene el userdata actual
de la conexión, no su copia histórica. Antes de cerrar una conexión, el servidor invalida esa
referencia; durante el cierre procesa los callbacks pendientes antes de destruirse.
Los mensajes recibidos se liberan mediante `unique_ptr` con deleter de GNS.

## Ciclo de ejecución

1. Leer y validar configuración antes de abrir la red.
2. Crear logger y núcleo; inicializar GNS y adaptador simulado.
3. Crear poll group y escucha IP; registrar la escucha solo si se creó correctamente.
4. En cada tick, despachar callbacks, recibir hasta 256 mensajes y evaluar temporizadores.
5. Al solicitar el cierre, notificar a las conexiones, drenar tráfico fiable hasta 250 ms,
   cerrar conexiones y escucha, destruir poll group y liberar los módulos.

El reloj de intervalos es `steady_clock`. El bucle evita acumular ticks de recuperación
ilimitados cuando una iteración se retrasa. El servidor usa `tickRate` y permite `idleTickRate` en reposo. El cliente consulta
la red a 200 Hz. El RTT incluye estas frecuencias y no representa exclusivamente la red física.

El cierre de los handles de aplicación no garantiza que el puerto del sistema operativo
quede disponible en el mismo instante. GNS difiere la destrucción del socket UDP a su hilo
de transporte. La prueba de reinicio comprueba disponibilidad eventual con un límite de
2,5 segundos, además del cierre del cliente y de las conexiones de aplicación.

## Adaptador simulado

`MockGameAdapter` crea la entidad 1 en el origen. Permite consultar su posición, actualizarla
y aplicar lotes de eventos de movimiento. Rechaza valores no finitos, coordenadas cuyo valor
absoluto excede 1 000 000 y lotes de más de 1024 eventos. Los eventos se aplican en orden;
si uno falla, los anteriores ya aplicados se conservan. No promete transacciones.

El adaptador guarda sus componentes de posición en un registro EnTT 4.0.0.
Al reutilizar una ranura se incrementa su generación. El ID externo usa 32 bits para la
generación y 32 bits para la ranura más uno. El adaptador retira la ranura si se agota su
generación. Los IDs son opacos para el protocolo y tienen alcance de mundo.

El ejecutable del servidor inicializa y libera el adaptador. Su bucle mueve la entidad inicial
en una trayectoria circular y alterna la presencia de un marcador cada dos segundos. El
servidor lee el estado y los snapshots completos reflejan las altas y bajas en los clientes.
Con relevancia activa, el dedicado indexa el estado cuantizado en una cuadrícula y
elige una vista por conexión a partir de su posición autoritativa.
[Reglas de relevancia](PROTOCOL.md#relevancia-por-observador).
El servidor puede crear, eliminar y mover las entidades de jugador a través del adaptador.
Si el estado excede el formato o contiene posiciones inválidas, se omite el snapshot completo.
El cliente conserva hasta 32 snapshots aceptados con el instante monotónico local de llegada.
La consola usa un margen inicial de 150 ms. [WorldInterpolation](../engine/synchronization/interpolation.cpp) suma la mitad del RTT suavizado y dos veces su variación, con un máximo de 300 ms. Las entidades presentes en dos
snapshots adyacentes interpolan sus coordenadas. Las altas y bajas siguen los límites de
cada snapshot. Un retraso superior al búfer mantiene el último estado recibido.

Cuando el cliente solicita movimiento, el servidor le asigna una entidad. Cada paso usa una
dirección cardinal y una distancia de 250 mm. El servidor procesa hasta una entrada por tick
con un intervalo objetivo de 50 ms. El cliente aplica sus entradas de inmediato y las
reconcilia con la posición del servidor y las últimas entradas confirmadas.

EnTT registra el tipo de cada entidad. Además de objetos, jugadores y vehículos se representan peatones, NPC, tráfico, agentes, animales y props. En el formato compacto el servidor distribuye esa
información en un catálogo fiable separado de las posiciones. En el fragmentado viaja con el estado. Envía un catálogo al nuevo
observador y otro cuando cambia el conjunto de entidades. Los clientes asocian tipo e ID
cuando presentan los snapshots.

El servidor mantiene un conductor exclusivo y tres asientos de pasajero por vehículo.
Las solicitudes de entrada y salida cambian el rol con la misma sesión activa. El
servidor actualiza las posiciones de los ocupantes antes de construir los snapshots.
El siguiente conductor parte de la posición confirmada del vehículo y avanza en
pasos cardinales de 500 mm. [Negociación y asientos](PROTOCOL.md#entrada-salida-y-pasajeros).

## Dependencias y decisiones

Se fija el baseline de vcpkg `0e54c56a29db185d784a3afeb864b8ca822c1866`. Sus puertos actuales
son GameNetworkingSockets 1.6.1, spdlog 1.17.0#1, nlohmann-json 3.12.0#2 y GoogleTest 1.18.0.
OpenSSL también se enlaza directamente desde servidor, SDK y launcher. Protobuf, Abseil, fmt y utf8-range llegan de forma transitiva.
No se usa Protobuf para el protocolo VIMP: lo requiere GNS internamente.

`vcpkg-configuration.json` aplica una receta local de GNS 1.6.1, revisión 1, para pasar
`Protobuf_USE_STATIC_LIBS` de acuerdo con el triplet. La receta del baseline omitía esa
opción y generaba importaciones DLL incompatibles al enlazar con Protobuf estático en MSVC.
Se conservan el código fuente y el hash del release oficial; solo cambia la configuración
de compilación. El resto de dependencias usa las recetas del baseline sin modificaciones.

La biblioteca JSON analiza la configuración del servidor y los manifiestos de recursos.
El protocolo usa un formato binario explícito y acotado. EnTT almacena el mundo simulado.
Lua 5.5.1 y sol2 3.5.0#1 ejecutan scripts de servidor, de cliente y compartidos. Se desactiva ICE/P2P porque este
prototipo utiliza conexiones directas cliente-servidor.

Referencias: [GameNetworkingSockets](https://github.com/ValveSoftware/GameNetworkingSockets),
[puerto vcpkg](https://github.com/microsoft/vcpkg/tree/0e54c56a29db185d784a3afeb864b8ca822c1866/ports/gamenetworkingsockets),
[modo manifest](https://learn.microsoft.com/en-us/vcpkg/concepts/manifest-mode).

## Sesiones y muestras de latencia

El handshake negocia heartbeat/RTT, desconexión reconocida y snapshots de posiciones.
El servidor conserva la intersección de capacidades solicitadas y admitidas; rechaza requisitos
que no puede satisfacer antes de asignar una sesión. Cada conexión queda ligada a esa negociación.

`PingTracker` reserva al emitir el primer PING una ventana circular de hasta
64 muestras. El servidor dimensiona la ventana según el intervalo y el timeout.
Cada sesión expone su último RTT confirmado al censo de Lua.
Los PONG se aceptan una sola vez mientras su muestra siga en la ventana y no haya caducado.
La llegada de una respuesta anterior al último PING ya no impide medir el RTT. Si se pierden
muchas respuestas, se sobrescriben las muestras más antiguas y la memoria permanece acotada.

Una llamada explícita a `connect()` desde Closed o Failed abre otra conexión
con nuevo nonce y sesión, y limpia métricas, errores y capacidades.
La [reanudación negociada](PROTOCOL.md#reanudación-de-una-sesión) sigue una
ruta separada. Al configurar entre uno y cinco reintentos, un corte recuperable
permite solicitar la sesión reservada mediante una credencial temporal.
La desconexión voluntaria cancela los reintentos.

## Replicación y herramientas

`engine/entities` conserva las entidades del mundo simulado. `engine/synchronization`
produce una vista ordenada con posiciones cuantizadas, ensambla fragmentos y conserva el
historial de interpolación del cliente. El servidor compara esa vista entre ciclos,
resuelve qué conexiones necesitan un estado completo y comparte la codificación de cada
fragmento entre ellas. Cada conexión conserva su propio identificador de sesión y plazo
para el siguiente reenvío en reposo.

`engine/scripting`, `engine/resources` y `sdk` permiten ejecutar y desarrollar recursos del
mundo simulado. `launcher` inicia sesiones desde Windows. El directorio y el panel operan
por HTTP con sus propias credenciales y sesiones de administración. El transporte de la
partida usa UDP y negocia capacidades e invitaciones en su propio protocolo.

## Seguir una actualización de extremo a extremo

El [grafo de compilación](../CMakeLists.txt) separa las bibliotecas de los ejecutables. `vimp-server` compone red, mundos, recursos y almacenamiento en [main](../server/main.cpp). `vimp-client` combina la sesión, la voz y el runtime de recursos. El inspector utiliza ambas bibliotecas y el adaptador en un proceso de ensayo. Los trabajadores de selección de vistas solo se emplean en el banco comparativo.

1. Tras negociar la [sesión](PROTOCOL.md#estados-y-direcciones), [Server](../server/server.cpp) recibe lotes de hasta 32 mensajes, máximo 256 por sondeo. La sesión vincula la orden al jugador. Se comprueban secuencia, permisos y cuotas antes de aplicar cambios.
2. [EntityStore](../engine/entities/entity_store.cpp) valida clase y posición en `spawn`. La falta de espacio devuelve una opción vacía. `find` y `position` consultan por ID generacional. `update` mueve una entidad. Los setters de estado, salud, equipo, animación y vehículo validan las [combinaciones admisibles](../engine/entities/kind.hpp). `despawn` invalida el ID. Salir de la zona visible solo cambia la réplica.
3. Un [cambio de asiento](PROTOCOL.md#entrada-salida-y-pasajeros) debe confirmarse antes del siguiente. Para comprobarlo con procesos locales, ejecutar `ctest --preset windows-mingw -R '^vimp-vehicle-(fleet|seating)-smoke$'`. Verificar también el estado tras desconectar al conductor.
4. El servidor intenta capturar el mundo cada `ceil(1000 / snapshotRateHz)` ms, sujeto a los ticks y al presupuesto. [WorldInterest](../engine/synchronization/interest.cpp) recorta la vista y ordena por ID. El refresco en reposo negociado tiene un intervalo de 500 ms. La pérdida de un fragmento impide publicar esa vista incompleta. El cliente necesita la base correspondiente para usar un delta y puede converger con un nuevo estado completo.
5. Para investigar divergencias, [comparar por observador](SCENARIOS.md#inspector-de-sesiones-locales) secuencia, entidad y visibilidad antes de comparar coordenadas. Los contadores de [Client](../client/client.cpp) representan mensajes y bytes recibidos por la aplicación. Las tasas del transporte y el RTT incluyen efectos del sondeo y tienen unidades distintas.
