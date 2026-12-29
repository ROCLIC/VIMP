# Protocolo VIMP, versión 2

## Negociación comprobable

La solicitud puede contener extensiones futuras. Ambos extremos aplican la misma regla a los vehículos. Los detalles necesitan dinámica y la dinámica necesita estado. Una respuesta que incluya bits no pedidos o carezca de sus dependencias se rechaza. El registro de negociación contiene máscara y permiso de compresión, sin credenciales. El indicador permite comprimir fragmentos cuando se reduce su tamaño, no cuenta fragmentos comprimidos.

Para contrastar una referencia moderna, ejecutar `python tests/compatibility.py build/windows-mingw/bin --reference CARPETA --require-extensions`. El ensayo exige observación en cada extremo candidato y acuerdo cuando ambos la registran. La pareja de referencia sin instrumentación conserva la prueba básica. Para la Alpha 0.1.10 omitir la opción.

## Evolución compatible de v2

Los identificadores del 1 al 26 están asignados explícitamente en [Type](../engine/protocol/protocol.hpp). La compilación comprueba cada posición de Packet. Conservar los números publicados aun cuando deje de emitirse un mensaje. Añadir tipos al final, actualizar el control de correspondencia y negociar la capacidad antes de enviarlos. Para cambiar el significado de campos obligatorios se requiere otra versión y rechazo explícito de la versión incompatible. Mantener vectores binarios, mutaciones con cabecera válida y ensayos de cliente y servidor en ambos sentidos.

Cada conexión acepta una sola vez los Ping de las 64 secuencias más recientes. La respuesta Pong sigue vinculada al historial de envíos. No cambian el tamaño, la versión ni los campos de estos mensajes.

GameNetworkingSockets delimita los mensajes sobre UDP. La [voz](#extensión-de-voz-de-vimp) usa tramas propias en el canal 2. En los canales de control y mundo cada mensaje de aplicación contiene
exactamente un paquete VIMP; no se concatenan paquetes ni se transmiten estructuras C++.
Los enteros se codifican en **big endian** sin alineación ni padding. Las coordenadas
del snapshot son enteros con signo en complemento a dos. Los demás campos son sin signo.

## Cabecera de 12 bytes

| Offset | Bytes | Campo | Validación |
|---|---|---|---|
| 0 | 4 | Magic | `56 49 4D 50` (ASCII `VIMP`) |
| 4 | 2 | Version | `00 02` |
| 6 | 1 | Message type | 1..26 según [Type](../engine/protocol/protocol.hpp) |
| 7 | 1 | Flags | 0. El valor 1 identifica un WORLD_FRAGMENT comprimido cuando se negoció el bit 11 |
| 8 | 4 | Payload length | Exactamente `tamaño recibido - 12` |

Tamaño total admitido: 12..256 bytes antes de validar el tipo. Los tamaños concretos de cada
tipo son más restrictivos. Se rechazan truncamientos, tipos desconocidos, campos inválidos y
bytes sobrantes. La capa GNS también limita el tamaño de cada mensaje recibido a 256 bytes.

Los campos `string` usan `u8 longitud` seguido de bytes ASCII imprimibles `0x20..0x7E`,
con longitud mínima de uno. El valor binario de RESOURCE_EVENT tiene su propia regla.

## Mensajes

| ID | Nombre | Payload en orden | Tamaño total | Transporte |
|---|---|---|---|---|
| 1 | CLIENT_HELLO | `u64 nonce`, `u32 requestedCapabilities`, `u32 requiredCapabilities`, `string name` (1..32), `string invitation` (112) si se exige el bit 6 | 30..61 o 143..174 | Fiable |
| 2 | SERVER_WELCOME | `u64 session`, `u64 echoedNonce`, `u32 heartbeatMs`, `u32 timeoutMs`, `u32 capabilities`, extensión de reanudación si se negocia el bit 12 | 40, 73 o 102 | Fiable |
| 3 | CLIENT_DISCONNECT | `u64 session`, `u16 reason` | 22 | Fiable |
| 4 | PING | `u64 session`, `u64 sequence` | 28 | No fiable |
| 5 | PONG | `u64 session`, `u64 sequence`. Del dedicado al cliente, añade `u64 receivedUs` y `u64 sentUs` si se negoció el bit 13 | 28 o 44 | No fiable |
| 6 | ERROR | `u16 code`, `string message` (1..128) | 16..143 | Fiable |
| 7 | POSITION_SNAPSHOT | `u64 session`, `u64 sequence`, `u8 count`, `count` registros `(u64 id, i32 xMm, i32 yMm, i32 zMm)` | 29..249 | No fiable |
| 8 | MOVE_INPUT | `u64 session`, `u64 sequence`, `u8 direction` | 29 | Fiable |
| 9 | PLAYER_ASSIGNED | `u64 session`, `u64 entity`, `i32 xMm, i32 yMm, i32 zMm` | 40 | Fiable |
| 10 | PLAYER_STATE | `u64 session`, `u64 acknowledged`, `i32 xMm, i32 yMm, i32 zMm` | 40 | No fiable |
| 11 | WORLD_CATALOG | `u64 session`, `u8 count`, `count` registros `(u64 id, u8 kind)` | 21..120 | Fiable |
| 12 | WORLD_FRAGMENT | `u64 session`, `u64 sequence`, `u8 total`, `u8 start`, `u8 layout`, registros con ID, posición, tipo y campos negociados | 31..256 sin compresión | No fiable |
| 13 | RESOURCE_EVENT | `u64 session`, `string resource`, `string topic`, `u8 valueType`, valor tipado | 25..216 | Fiable |
| 14 | VEHICLE_ACTION | `u64 session`, `u64 request`, `u8 action`, `u64 vehicle` | 37 | Fiable |
| 15 | VEHICLE_ACTION_RESULT | `u64 session`, `u64 request`, `u8 status`, `u64 acknowledged`, `u64 entity`, `u64 vehicle`, `u8 seat`, `i32 xMm, i32 yMm, i32 zMm` | 66 | Fiable |
| 16 | CLIENT_RESUME | `u64 session`, `u64 nonce`, 32 bytes de credencial | 60 | Fiable |
| 17 | WORLD_DELTA | `u64 session`, `u64 sequence`, `u64 baseline`, `u8 count`. Cada registro contiene `u64 id` y `u8 kind`, seguidos de `i32 xMm, i32 yMm, i32 zMm` cuando corresponde | 37..256 | No fiable |
| 18 | ACTION_REQUEST | `u64 session`, `u8 action` | 21 | Fiable |
| 19 | ACTOR_ACTION | `u64 session`, `u64 sequence`, `u64 actor`, `u8 action` | 37 | Fiable |
| 20 | ENVIRONMENT_UPDATE | `u64 session`, `u64 revision`, `u16 visibilityMeters`, `u16 windCmPerSecond`, `u16 windDegrees` | 34 | Fiable |
| 21 | WORLD_CLOCK | `u64 session`, `u64 revision`, `u64 serverUs`, `u32 dayMs`, `u8 rate` | 41 | Fiable |
| 22 | WEATHER_UPDATE | `u64 session`, `u64 revision`, `u8 kind`, `u8 intensity` | 30 | Fiable |
| 23 | PROP_REQUEST | `u64 session`, `u64 target`, `u8 open` | 29 | Fiable |
| 24 | PROP_INTERACTION | `u64 session`, `u64 actor`, `u64 target`, `u8 open` | 37 | Fiable |
| 25 | EXTENSIONS | `u64 session`, `u32 mask` | 24 | Fiable |
| 26 | WORLD_EVENT | `u64 session`, `u64 source`, tema y valor tipado | 31–191 | Fiable |

`nonce`, `session` y `sequence` deben ser distintos de cero. El nonce correlaciona el saludo;
no es una prueba de identidad. `reason` solo admite 0 (desconexión normal).
`heartbeatMs` admite 100..10000; `timeoutMs` debe ser al menos tres veces el heartbeat y como
máximo 60000. El cliente verifica el nonce antes de adoptar la sesión.

Los emisores usan `ReliableNoNagle` para control y `UnreliableNoNagle` para PING/PONG. Los
receptores exigen transporte fiable para los mensajes de control. PING/PONG también pueden
recibirse fiablemente; no se presupone orden entre ambos canales de fiabilidad.

## Negociación de capacidades

| Bit | Máscara | Capacidad implementada |
|---|---|---|
| 0 | `0x00000001` | Heartbeat y medición RTT; obligatorio |
| 1 | `0x00000002` | CLIENT_DISCONNECT reconocido por cierre remoto |
| 2 | `0x00000004` | Snapshots de posiciones del servidor |
| 3 | `0x00000008` | Control y predicción de una entidad de jugador |
| 4 | `0x00000010` | Catálogo de entidades. Requiere el bit 2 |
| 5 | `0x00000020` | Control exclusivo del vehículo simulado. Requiere el bit 3 |
| 6 | `0x00000040` | Invitación de acceso para un servidor privado |
| 7 | `0x00000080` | Estado de mundo fragmentado. Requiere el bit 2 |
| 8 | `0x00000100` | Reducción de envíos en reposo. Requiere el bit 7 |
| 9 | `0x00000200` | Eventos de recursos. El dedicado lo ofrece con el gestor de recursos conectado |
| 10 | `0x00000400` | Asientos durante la sesión activa. Requiere los bits 2 y 3 y una flota en el servidor |
| 11 | `0x00000800` | Compresión adaptativa de WORLD_FRAGMENT. Requiere el bit 7 |
| 12 | `0x00001000` | Reanudación de la sesión. Requiere el bit 1 |
| 13 | `0x00002000` | Marcas de reloj del dedicado en PONG |
| 14 | `0x00004000` | Actualizaciones delta de la vista autoritativa. Requiere el bit 8 |
| 15 | `0x00008000` | Estado de peatones simulados. Requiere el bit 7 |
| 16 | `0x00010000` | Actividades independientes de NPC. Requiere el bit 7 |
| 17 | `0x00020000` | Entidades de tráfico. Requiere el bit 7 |
| 18 | `0x00040000` | Agentes policiales simulados. Requiere el bit 7 |
| 19 | `0x00080000` | Actividad animal. Requiere el bit 7 |
| 20 | `0x00100000` | Estado activo de objetos. Requiere el bit 7 |
| 21 | `0x00200000` | Estado de props. Requiere el bit 7 |
| 22 | `0x00400000` | Animaciones simuladas. Requiere el bit 7 |
| 23 | `0x00800000` | Movimiento del avatar. Requiere el bit 7 |
| 24 | `0x01000000` | Salud de actores. Requiere el bit 7 |
| 25 | `0x02000000` | Equipamiento simulado. Requiere el bit 7 |
| 26 | `0x04000000` | Acciones de avatar. Requiere el bit 7 |
| 27 | `0x08000000` | Condiciones ambientales. Requiere el bit 7 |
| 28 | `0x10000000` | Hora del mundo. Requiere los bits 7 y 13 |
| 29 | `0x20000000` | Clima simulado. Requiere el bit 7 |
| 30 | `0x40000000` | Interacciones con participantes. Requiere el bit 21 |
| 31 | `0x80000000` | Negociación de extensiones. Requiere el bit 7 |

`requiredCapabilities` debe incluir heartbeat y ser subconjunto de `requestedCapabilities`.
Los bits opcionales desconocidos se ignoran. Si un bit requerido no está admitido, el servidor
envía ERROR 9 y cierra sin asignar sesión. WELCOME anuncia la intersección solicitada/admitida;
el cliente verifica que solo incluya bits solicitados y satisfaga todos los requeridos.

El cliente estándar requiere heartbeat y desconexión reconocida. Solicita posiciones como
capacidad opcional. Un servidor sin adaptador omite ese bit. La API permite una conexión mínima
con heartbeat. En ese caso, `disconnect()` cierra localmente el transporte y lo registra como
cierre local sin reconocimiento de aplicación; no envía CLIENT_DISCONNECT. Si un cliente envía
ese mensaje sin haber negociado el bit 1, el servidor lo rechaza.

El protocolo 2 no acepta paquetes del protocolo 1. La migración desde 0.0.1 requiere actualizar
cliente y servidor juntos; no hay una conversión silenciosa entre formatos.

Las versiones 0.0.2 a 0.0.6 usan el protocolo 2. La negociación permite conectar esas
versiones y habilita los snapshots cuando ambos extremos admiten la capacidad.

El modo privado verifica la invitación antes de reservar una entidad o asignar sesión.
Cuando se solicita el bit 6, debe marcarse también como obligatorio y el saludo incluye
112 caracteres hexadecimales en minúscula. Los primeros 16 codifican la caducidad Unix
en segundos, los siguientes 32 contienen el nonce de la invitación y los últimos 64
contienen HMAC-SHA256. La firma vincula nombre, vigencia, nonce y arranque del servidor.
Una invitación ausente, vencida o reutilizada produce ERROR 10. El saludo público
conserva su formato anterior.

La extensión opcional de cuentas conserva la longitud del saludo y la firma HMAC-SHA256. El emisor usa el dominio separado `VIMP-ACCOUNT-1` en lugar de `VIMP-JOIN-1`. Los primeros ocho dígitos del campo de 32 codifican un identificador local entre 1 y 2147483647, seguidos de 24 dígitos aleatorios. La firma cubre el dominio, el arranque, el nombre exacto y la carga completa, separados por saltos de línea. Solo se interpreta el identificador tras validar el dominio de cuentas. La invitación tradicional mantiene sus 32 dígitos aleatorios y nunca concede una identidad de cuenta. Los servidores anteriores rechazan la nueva variante. El dedicado reserva una única sesión por cuenta, incluso durante el plazo de reanudación. La cuenta no se incorpora a las instantáneas públicas.

## Eventos de recursos

El tipo 13 está disponible con el bit 9 negociado. La sesión del paquete debe coincidir
con la asignada a la conexión. El nombre del recurso y el tema siguen la sintaxis del
manifiesto VIMP, de 1 a 32 caracteres ASCII.

| valueType | Contenido |
|---|---|
| 1 | Booleano falso |
| 2 | Booleano verdadero |
| 3 | Número IEEE 754 de 64 bits en big endian. Debe ser finito |
| 4 | `u8 longitud` y hasta 128 bytes sin conversión. Puede estar vacío |

Cada dirección admite hasta 12 eventos por segundo y por conexión, dentro de las cuotas
generales del dedicado. El destinatario entrega únicamente los temas inscritos por el
recurso local. Los eventos fuera de cuota o sin destino inscrito se descartan. La API
Lua usa el identificador asignado por el servidor para el remitente. El nombre del recurso
identifica el destino. El script debe validar el valor recibido antes de actuar.
[API Lua](SCRIPTING.md#eventos-de-red).

La réplica de estado por recurso usa el mismo mensaje fiable y el prefijo
reservado `vimpbag_` seguido de una clave de hasta 24 caracteres. El servidor
envía el valor actual a sesiones que el recurso autorizó. El cliente valida
el origen de servidor y actualiza su copia incluso si hay 16 eventos ordinarios
en espera. Esta ruta no requiere net.listen. El servidor rechaza escrituras de
cliente con ese prefijo. Los scripts tampoco pueden usarlo con net.send o
net.listen. La negociación de eventos habilita el transporte. Para interpretar
estas copias se requiere un cliente con la [API de estado](SCRIPTING.md#estado-replicado-por-recurso).

## Snapshots de posiciones

Solo el servidor publica POSITION_SNAPSHOT a sesiones que hayan negociado el bit 2.
Cada mensaje representa la vista completa del destinatario en ese momento. Se admiten entre
0 y 11 entidades con IDs estrictamente crecientes y distintos de cero. Cada coordenada usa
milímetros de mundo, con rango cerrado de −1 000 000 000 a 1 000 000 000. Un mensaje vacío
indica que no hay entidades visibles en esa vista. El filtro de interés puede excluir entidades presentes en el mundo.

El servidor comparte la secuencia de mundo con todos los destinatarios, incluye la sesión
de cada uno en su mensaje y envía sin reintentos. La cadencia máxima es configurable de 1 a
20 Hz y queda acotada por el ritmo de ticks. Una actualización retrasada antes de WELCOME
se ignora. Una vez activa la sesión, el cliente acepta snapshots de su sesión, aplicando
solo secuencias mayores que la última recibida. Los saltos de secuencia son válidos y el
siguiente mensaje completo recupera el estado tras una pérdida. Los snapshots no renuevan
el heartbeat y reconectar limpia el estado previo.

Cada snapshot sustituye por completo al anterior. Los IDs ausentes se eliminan del estado
local y los nuevos se incorporan. Un ID es opaco para el cliente. La simulación puede reutilizar
la ranura de una entidad destruida con una generación nueva y, por tanto, con otro ID.

### Reproducción en el cliente

El cliente conserva hasta 32 instantáneas completas y ordenadas. La reproducción parte de
un margen objetivo de 150 ms. Las respuestas de heartbeat válidas ajustan el margen con
la media suavizada de RTT y su variación, hasta un máximo de 300 ms. El reloj de reproducción
avanza entre el 75 % y el 125 % del tiempo local mientras converge al nuevo margen.
El búfer y sus estimaciones se reinician al abrir la conexión o reanudarla.

El cliente interpola posiciones compartidas y aplica altas y bajas en el límite entre
instantáneas. Cuando el búfer se agota, mantiene la última posición. Al llegar el siguiente
estado, retoma la interpolación desde la posición que ya estaba mostrando. El movimiento
propio se muestra según la predicción local y se corrige con las confirmaciones del dedicado.

## Estado del mundo fragmentado

Cuando ambos extremos negocian el bit 7, el servidor envía WORLD_FRAGMENT con posiciones
y tipos. Todos los fragmentos de un estado tienen la misma sesión, secuencia y número total
de entidades. El total admite 0..64. En el formato básico cada fragmento empieza en un múltiplo de diez y
contiene diez entidades salvo el último, que contiene las restantes. El estado vacío usa
un solo fragmento con total, inicio y cantidad iguales a cero. El tipo 0 indica entidad
sin categoría.

El cliente acumula un estado incompleto a la vez. Puede recibir fragmentos fuera de orden
y descarta duplicados idénticos. Rechaza fragmentos contradictorios e IDs repetidos a
través de sus límites. Solo publica el estado tras completarlo. Al recibir una secuencia
nueva abandona la incompleta anterior y mantiene visible el último estado completo.

Si también se negocia el bit 8, el servidor ofrece el primer estado y los cambios de
posiciones cuantizadas, estados, tipos o entidades en el siguiente ciclo de sincronización.
Con el mundo en reposo, ofrece un estado completo en el primer ciclo que llegue al menos
500 ms después de haber encolado todos los fragmentos del estado anterior. El reenvío
tiene una secuencia nueva y permite recuperar paquetes perdidos sin pedir una retransmisión.
Si falla el encolado de algún fragmento, el siguiente ciclo vuelve a intentar el estado
completo. Con solo el bit 7, el servidor conserva la frecuencia configurada en todos los casos.
El heartbeat y las confirmaciones de movimiento mantienen sus ciclos de envío.

Para conexiones con el bit 7, el dedicado configura dos canales de envío
del transporte. Los mensajes de control, eventos fiables y estado del jugador
mantienen la prioridad del canal 0. Los fragmentos de mundo usan el canal 1,
de menor prioridad. Su entrega es no fiable y el transporte puede
descartarlos si la cola impide un envío oportuno. Las reglas de entrega y
validación de los mensajes VIMP se conservan.

### Compresión adaptativa de fragmentos

Con el bit 11 negociado, el dedicado puede marcar el fragmento con el valor
`0x01` en el byte de flags. La cabecera y el identificador de sesión inicial
mantienen su formato. El resto del fragmento se representa mediante bloques
de 1 a 128 bytes. Los siete bits bajos del byte de control indican la longitud
menos uno. Con el bit alto a cero siguen los bytes literales. Con el bit alto
a uno se expande ese número de bytes a cero.

El dedicado selecciona esta representación únicamente si reduce el tamaño
total. La variante se prepara una vez por vista y conserva el identificador
de sesión de cada destinatario. Los clientes con el bit 7 solo reciben el
formato de siempre. El cliente limita el paquete expandido a 256 bytes y
vuelve a aplicar todas las validaciones de WORLD_FRAGMENT tras expandirlo.
La prueba compara ambos formatos por UDP y conserva la misma vista.
[Pruebas del protocolo](../tests/protocol_tests.cpp) · [Prueba UDP](../tests/network_tests.cpp).

Con clientes que no negocian el bit 7, el servidor envía POSITION_SNAPSHOT y WORLD_CATALOG
según sus capacidades. En la vista común, si el mundo supera once entidades, contiene
las once con menor ID. La confirmación autoritativa de movimiento conserva su propio mensaje.

### Estado de peatones

En WORLD_FRAGMENT y en las altas y cambios de WORLD_DELTA, el byte de tipo
reserva los cuatro bits bajos para la categoría y los cuatro superiores para el estado.
Con el bit 15 negociado, `0x04` es un peatón quieto y `0x14` uno que camina.
Una actualización sigue ocupando 21 bytes. El valor `0xff` solo indica una baja
en un delta. Se rechazan estados inválidos y etiquetas sin negociar, también
después de descomprimir.

El dedicado proyecta el peatón como objeto con el mismo ID y posición para
clientes sin el bit 15. WORLD_CATALOG conserva el formato anterior. Cada cliente
usa la referencia completa que le corresponde para reconstruir deltas. Las vistas
con los mismos IDs pueden compartir codificación si sus etiquetas coinciden.

### Actividades de NPC

El bit 16 permite recibir un NPC en reposo (`0x05`), trabajando (`0x25`)
o conversando (`0x35`). Los bits 15 y 16 son independientes. El dedicado
sustituye por objetos solo las categorías que el receptor desconoce.
El cliente rechaza un estado de marcha en un NPC y una actividad de NPC
en un peatón. Las mismas reglas se aplican a deltas y fragmentos.

### Tráfico simulado

El bit 17 habilita la categoría 6. El estado de circulación usa `0x46`
y el reposo usa `0x06`. El servidor conserva la autoridad sobre las rutas.
Estas entidades quedan fuera de la flota de vehículos conducibles.

### Agentes por zona

El bit 18 habilita los estados en reposo (`0x07`), patrulla (`0x57`)
y asistencia (`0x67`). Cada observador recibe solo los agentes de su área.
La salida de una vista no modifica la actividad del agente en el servidor.

### Animales simulados

Con el bit 19, el tipo 8 admite reposo (`0x08`), marcha (`0x18`),
pastoreo (`0x78`) y carrera (`0x88`). La posición y la actividad
viajan en la misma actualización.

### Objetos activos

El bit 20 habilita el estado activo (`0x91`) en los objetos.
Un objeto inactivo usa el byte original `0x01` con cualquier versión.
Cuando un cliente carece del bit 20, mantiene ID, posición y tipo del
objeto sin recibir su actividad.

### Interacción con props

El bit 21 habilita props cerrados (`0x09`) o abiertos (`0xa9`).
El adaptador simulado aplica la interacción en el servidor para un jugador
y un prop a una distancia máxima de 2 m en tres dimensiones. La operación
es idempotente y la red replica el resultado.

### Animaciones simuladas

Con el bit 22, la máscara `0x10` en el byte de cantidad de WORLD_FRAGMENT
añade dos bytes a cada entrada. Los cuatro bits inferiores indican la cantidad.
Todos los fragmentos de la vista comparten máscara. Con este campo se envían
hasta nueve entidades por fragmento. Sin él se conserva el formato básico.

El primer byte indica ausencia de gesto (0), saludo (1) o asentimiento (2).
El segundo representa la fase de 0 a 255. El gesto ausente requiere fase
cero. Jugadores, peatones, NPC y agentes admiten gestos. En WORLD_DELTA,
`0xfe` introduce la máscara y el tipo antes de las coordenadas y los campos
adicionales. Una actualización con gesto ocupa 25 bytes. Para retirar el
gesto se transmite el estado básico de la entidad.

### Movimiento del avatar

Con el bit 23 el avatar puede estar en reposo (`0x02`), caminando (`0x12`),
al volante (`0x42`) o como pasajero (`0xb2`). Los últimos dos estados
describen el asiento con independencia de la velocidad. El servidor conserva
la marcha tras cada desplazamiento efectivo durante el mayor de 250 ms y dos
intervalos de instantánea. Salir del vehículo restablece el reposo. Sin este
bit se mantiene `0x02` y se conservan las animaciones negociadas.

### Salud de actores

El bit 24 permite el campo `0x20`, un byte de salud tras el gesto si este
está presente. El rango es de 0 a 100. Solo jugadores, peatones, NPC, agentes
y animales pueden tener valores distintos de 100. El valor por defecto es
100 si se omite el campo. Una vista con gesto y salud admite nueve entradas
de 24 bytes por fragmento. Las máscaras de un delta solo incluyen valores
distintos de los predeterminados.

### Equipamiento simulado

El bit 25 habilita el campo `0x40`. Se añade un byte tras los campos
presentes de gesto y salud. Sus dos bits bajos representan mochila y radio.
El cero indica ausencia de equipo. Se rechazan otros bits. Pueden llevar
estas piezas jugadores, peatones, NPC y agentes simulados.

### Acciones de avatar

El bit 26 habilita ACTION_REQUEST y ACTOR_ACTION. Los valores de acción
son saludar (1), asentir (2) y aplaudir (3). El solicitante indica su sesión
y la acción. El dedicado exige un avatar activo a pie, resuelve el actor y
admite hasta ocho acciones por segundo de esa conexión.

Los receptores con el actor en la vista publicada reciben hasta 64 eventos
por segundo. Cada encolado correcto incrementa la secuencia del receptor.
La primera vale uno en cada conexión. El cliente valida sesión y orden antes
de llamar a `set_action_sink`. Se contabilizan los envíos omitidos por límite
o fallo de encolado. Las acciones son transitorias y no se reproducen al entrar.

### Condiciones ambientales

El bit 27 activa el mensaje fiable ENVIRONMENT_UPDATE. La visibilidad admite
de 1 a 50000 m, la velocidad del viento de 0 a 10000 cm/s y el rumbo de 0 a
359 grados. Cada revisión distinta se ofrece en el siguiente ciclo de réplica
y se vuelve a intentar si falla el encolado. Una asignación idéntica conserva
la revisión. La sesión receptora exige revisiones positivas y crecientes.

### Hora del mundo

El bit 28 requiere los bits 7 y 13. WORLD_CLOCK incluye una referencia
monotónica del servidor en microsegundos, milisegundos desde la medianoche
simulada (0 a 86399999) y un multiplicador entero de 0 a 60. El cero pausa
el reloj. Una hora en marcha solo se muestra con una estimación del desfase
obtenida por el sincronizador. El servidor envía la referencia al incorporarse
y al cambiar de revisión. Los clientes calculan el avance módulo 24 horas.

### Clima simulado

El bit 29 activa WEATHER_UPDATE. El tipo 0 significa despejado e intensidad
cero. Los tipos 1, 2 y 3 representan nubosidad, lluvia y niebla. Admiten
intensidades de 1 a 100. El servidor publica la revisión vigente por sesión
y agrupa los cambios ocurridos antes de la siguiente réplica.

### Interacciones con participantes

El bit 30 requiere el bit 21 y un gestor de interacciones en el servidor.
PROP_REQUEST indica un objetivo y el estado deseado (0 cerrado, 1 abierto).
El servidor usa el personaje a pie de la sesión, exige un objetivo de su
vista y aplica las reglas del adaptador. PROP_INTERACTION es fiable y
solo llega a sesiones que tienen al actor y al objetivo en su vista publicada.
El estado del prop viaja también por la réplica ordinaria. Ambos mensajes
comparten los límites de frecuencia de las acciones del avatar.

### Eventos del mundo

Tras recibir el bit 31, el cliente ofrece una máscara mediante EXTENSIONS. El servidor devuelve la intersección una vez por conexión. El bit 0 activa WORLD_EVENT. El servidor publica un tema de 1 a 32 caracteres con las reglas de nombre de recurso y un booleano, número finito o texto de hasta 128 bytes. El origen 0 es global. Cualquier otro origen debe existir y estar en la última vista publicada del destinatario. Se comparte el límite de salida de acciones y se devuelve el número de envíos aceptados.

### Orientación de vehículos

El bit 1 de EXTENSIONS habilita el campo `0x80` de la máscara de entidad.
Tras los campos de actor se escriben tres enteros de 16 bits sin signo
en orden de red. Representan rumbo, cabeceo y balanceo en centésimas de grado,
de 0 a 35999. Los demás tipos llevan ceros cuando la vista comparte máscara.
Un cambio puede acompañar a la posición en el mismo delta. Volver a cero
restablece la orientación inicial. Los clientes sin la extensión conservan
tipo, posición e identidad sin recibir este campo.

### Dinámica de vehículos

El bit 2 de EXTENSIONS requiere el bit 1. La máscara `0x88` añade 16 bytes
tras los tres ángulos. Los dos primeros contienen la rapidez sin signo
en cm/s (0 a 15000). El bit bajo del tercer byte indica motor apagado.
Los bytes 4 y 5 indican los mililitros que faltan para llenar el depósito de
60000 ml. El motor se apaga al llegar a cero combustible. El byte 6 mide el daño acumulado entre 0 y 100. Al alcanzar 100 el
motor queda apagado.
El byte 7 identifica las puertas abiertas. Los bits 0 a 3 corresponden
a delantera izquierda, delantera derecha, trasera izquierda y trasera derecha.
El byte 8 indica ventanas abiertas en el mismo orden que las puertas.
El byte 9 indica posición, cruce, intermitente izquierdo y derecho en los bits 0 a 3.
El byte 10 registra ruedas dañadas con el mismo orden que las puertas.
El byte 11 identifica la instalación de alerón, portaequipajes, faldones y parachoques especial en los bits 0 a 3.
Los bytes 12 a 14 indican color RGB y el 15 selecciona acabado normal,
mate, metalizado o perlado (0 a 3). Los demás bits y el último byte se
reservan a cero. El bit 3 de EXTENSIONS requiere el 2 y habilita los
detalles de los bytes 3 a 15. Sin él, el servidor transmite solo rapidez
y reserva esos bytes a cero. La simulación
limita la rapidez a 150 m/s. La rapidez por defecto es cero.

Con orientación sola caben como máximo ocho entidades por fragmento.
Los valores de cantidad 9 a 15 con el bit alto indican dinámica y codifican
la cantidad en los tres bits inferiores. Sigue aplicándose la capacidad
calculada con todos los campos. En deltas se usa directamente la máscara.

### Actualizaciones delta de la vista

El bit 14 permite que el dedicado envíe WORLD_DELTA por el canal no fiable del mundo.
Cada delta referencia la secuencia de la última vista completa encolada para ese
destinatario. La referencia contiene los mismos límites y reglas de relevancia que
los fragmentos completos. La secuencia del delta siempre es posterior a su referencia.

Los cambios se ordenan por ID ascendente. El tipo `0xff` elimina una entidad de la
referencia y ocupa 9 bytes. Las entradas básicas insertan o sustituyen la entidad y ocupan
21 bytes con las tres coordenadas. Un delta vacío reconstruye la vista de referencia.
El dedicado selecciona un delta únicamente si cabe en 256 bytes y ocupa menos que
la vista completa equivalente con la compresión negociada.

Cada delta se reconstruye sobre la vista completa, por lo que una pérdida de otro
delta se puede recuperar con la actualización siguiente. Si falta la vista de
referencia, el cliente conserva su última vista válida. El dedicado sigue enviando
una vista completa en el primer ciclo a partir de 500 ms desde la última vista completa.
Al restablecer el transporte, el cliente reinicia el reensamblado y el dedicado
vuelve a publicar una vista completa.

### Relevancia por observador

La rama principal permite configurar `interestRadius` en el JSON del dedicado.
Usa un valor entero entre 1 y 5000 unidades de mundo para activar el filtrado en los
ejes X e Y. El valor 0, que también se aplica al omitir la opción, conserva la vista común.

El centro de la vista es la posición autoritativa del personaje o vehículo asignado.
Los observadores sin una entidad asignada reciben la vista alrededor del origen.
Cada vista reserva lugar para la entidad controlada y el vehículo ocupado si son distintos y están presentes. Completa el cupo por distancia XY al cuadrado, con el menor ID primero en los empates. Una entidad que
ya estaba visible puede permanecer hasta un 12,5 % más lejos del centro. Dentro del
límite de cada formato, se ordena por ID antes de serializar.

El mundo simulado puede contener hasta 1024 entidades con el filtro activado. Cada
estado transmitido conserva su límite de 64 entidades fragmentadas o de 11 en el
formato anterior. Cada estado reemplaza la vista del receptor, de modo que una entidad
que se aleja desaparece de esa vista. Los clientes existentes usan sus mensajes
y capacidades habituales.

Con el bit 8 negociado, el dedicado conserva el intervalo de recuperación para la
vista de cada receptor. Un cambio que solo afecta objetos lejanos evita un envío
adicional al receptor que mantiene la misma vista.

El dedicado codifica una sola vez las vistas idénticas de un mismo estado. Cada envío
conserva el identificador de sesión de su receptor.

### Presupuesto de réplica por conexión

Cuando se configura `worldBytesPerSecond`, cada conexión reserva los bytes VIMP
de la actualización de mundo antes de encolarla. La reserva incluye todos los
fragmentos de una vista completa o el delta negociado. En el formato compacto
incluye las posiciones y el catálogo pendiente. El presupuesto se renueva en
ventanas de un segundo y la siguiente actualización usa la vista más reciente
cuando vuelve a haber capacidad. Si una sola vista indivisible supera el
presupuesto de una ventana, el servidor acumula el saldo sin usar hasta
cubrir esa vista. El envío puntual puede superar la cuota de una ventana.
Las vistas que caben en una ventana mantienen la renovación habitual.

La reserva refleja los bytes ofrecidos al transporte. Un aplazamiento por cuota
conserva la vista pendiente de actualizar. Los latidos, eventos y confirmaciones
de movimiento conservan sus rutas de control.

## Movimiento de jugador

El cliente solicita el bit 3 mediante `--move`. El servidor reserva una entidad y envía
PLAYER_ASSIGNED fiablemente después de WELCOME. Si se agota el espacio del mundo, omite un bit
opcional o rechaza un requisito con ERROR 3.

MOVE_INPUT usa secuencias contiguas desde 1 y una dirección de 1 a 4 para norte (+Y), este (+X),
sur (−Y) y oeste (−X). El servidor vincula el movimiento a la entidad de la sesión. La cola
admite hasta 32 entradas. El servidor aplica pasos de 250 mm a intervalos de 50 ms según su
reloj y el ritmo de ticks.

PLAYER_STATE confirma periódicamente la última entrada aplicada. El valor 0 indica que aún
no se aplicó ninguna. El cliente conserva la posición confirmada y reaplica las entradas
pendientes para predecir su posición. Ignora confirmaciones antiguas y descarta actualizaciones
que lleguen antes de la asignación. El cierre definitivo libera la entidad de jugador. Una pérdida de transporte con reanudación negociada puede reservarla temporalmente.

## Catálogo y vehículos

El servidor envía WORLD_CATALOG a los clientes que negocian el bit 4. El mensaje representa
un catálogo completo de hasta 11 entradas con IDs distintos de cero y orden ascendente.
Los tipos 1, 2 y 3 corresponden a objeto, jugador y vehículo. Se envía al conectar y cuando
cambia el catálogo. Las posiciones del mundo siguen usando POSITION_SNAPSHOT.

El cliente puede solicitar el bit 5 mediante `--drive`. El servidor asigna el primer
vehículo libre de la flota configurada mediante PLAYER_ASSIGNED y aplica los comandos
de movimiento con pasos de 500 mm. Cada vehículo tiene un asiento de conducción exclusivo.
Cuando la flota está ocupada, el servidor responde con ERROR 3 si el bit es obligatorio.
Una solicitud opcional puede recibir control a pie si negocia el bit 3. Al cerrar la sesión,
el asiento vuelve a estar disponible desde la última posición aplicada en el servidor.

### Entrada, salida y pasajeros

Con el bit 10, un cliente activo puede entrar como conductor (`action=1`), entrar
como pasajero (`2`) o salir (`3`). Cada solicitud fiable usa su propia secuencia `request`,
que empieza en 1 y aumenta de uno en uno durante la sesión. El cliente espera su respuesta
antes de enviar otra. Para entrar, se puede seleccionar un ID de vehículo o pasar `0` para
buscar el vehículo más cercano con un asiento disponible. Salir requiere `vehicle=0`.

El servidor valida hasta 6 unidades de distancia tridimensional para entrar. Cada coche tiene
el asiento `0` de conductor y tres plazas de pasajero numeradas `1..3`. A pie se usa
`seat=255` y `vehicle=0`. El conductor controla el ID del vehículo mientras conduce.
El pasajero conserva su entidad de jugador, se desplaza con el vehículo y carece de control
sobre la conducción. Al salir, el avatar reaparece al lado del vehículo. Cuando se desocupa
el volante, los pasajeros conservan sus asientos y otro jugador puede ocupar el del conductor.

La respuesta describe la entidad controlada, el vehículo, el asiento y la posición actuales.
`status` admite `0` aplicado, `1` ya sentado, `2` a pie, `3` vehículo no disponible, `4`
distancia excedida y `5` asiento ocupado. Los rechazos se comunican sin cerrar la sesión.
Al aplicar una transición, el servidor descarta los movimientos pendientes del modo anterior y
confirma hasta el último número recibido. El cliente comienza desde la posición de la
respuesta y descarta actualizaciones de movimiento que preceden a esa confirmación.
La secuencia de movimiento y la sesión continúan al cambiar de asiento.
La vista por relevancia prioriza el avatar controlado y el vehículo ocupado. El
formato de once entidades también reserva espacio para ambos cuando se negocia el bit 10.

## Estados y direcciones

```mermaid
stateDiagram-v2
  [*] --> TransportConnecting
  TransportConnecting --> AwaitingHello: conexión aceptada
  AwaitingHello --> Active: CLIENT_HELLO válido / SERVER_WELCOME
  AwaitingHello --> Closed: timeout o mensaje inválido
  Active --> Active: PING / PONG
  Active --> Closed: CLIENT_DISCONNECT / cierre de transporte
  Active --> Closed: timeout, error o cierre del servidor
```

El servidor reserva una plaza desde la aceptación del transporte, antes del handshake. Solo
acepta CLIENT_HELLO en ese estado. Al aceptarlo, asigna una sesión monotónica y no nula.
Después admite PING, PONG y los mensajes negociados CLIENT_DISCONNECT y MOVE_INPUT,
siempre con la sesión de esa conexión.
No admite otro saludo, SERVER_WELCOME ni ERROR enviados por un cliente.

El cliente pasa de Connecting a Handshaking al establecerse el transporte y enviar su saludo.
Solo adopta SERVER_WELCOME en Handshaking. En Active admite PING/PONG de su sesión y ERROR.
ERROR se permite también durante el handshake para comunicar rechazos.

Al desconectarse, el cliente envía CLIENT_DISCONNECT y espera hasta dos segundos a que el
servidor cierre el transporte con el código de aplicación 1000. Solo ese cierre por el peer
cuenta como reconocimiento; un fallo local del transporte se informa como error.

El servidor cierra la conexión ante el primer paquete inválido. Los eventos de conexión de
jugadores se registran después de aceptar el saludo y encolar correctamente la bienvenida.
Una bienvenida encolada no demuestra que el cliente la haya procesado; su siguiente mensaje
válido con la sesión confirma actividad de aplicación.

`Client::connect` inicia una sesión desde Idle, Closed o Failed y limpia las
muestras RTT, contadores, errores y capacidades anteriores. Invocar `connect`
mientras hay una conexión o un reintento activo produce un error de lógica.

### Reanudación de una sesión

El launcher de desarrollo permite configurar el número de reintentos de la consola pública. En Windows la memoria local de telemetría mantiene el RTT original en la primera palabra de 32 bits. Las tres palabras adicionales son la marca de versión 0x56494d02, la fase observada y una petición de cierre. Un cliente compatible con el formato anterior puede seguir publicando solo RTT. Esta señalización es local a la sesión de Windows y no es un mecanismo de autenticación. No contiene invitaciones ni credenciales y no modifica el protocolo de red.

La consola acepta `--reconnect-attempts 0..5`, con cero como valor inicial. Si
se habilita, el cliente solicita el bit 12 y espera 500 ms antes de reintentar un
corte recuperable. La desconexión solicitada cancela el reintento. Un cierre
anunciado o un rechazo del protocolo se trata como cierre definitivo.

Con el bit 12, SERVER_WELCOME añade 32 bytes de credencial y un `u8` que
indica si sigue un estado restaurado. Cuando vale 1, siguen `u64 entity`,
`u64 vehicle`, `u8 seat` y tres `i32` de posición. Tras perder el transporte,
el servidor puede reservar la sesión y su entidad durante ocho segundos. El
cliente presenta la credencial en CLIENT_RESUME y el servidor comprueba su
vigencia antes de reasignar el transporte. La credencial se rota y la anterior
se invalida al recibir un heartbeat válido en el nuevo transporte.
La credencial es un permiso de posesión emitido por el dedicado para esa sesión.
Se transmite mediante el transporte de la conexión y no autentica por sí sola
la identidad del servidor.

Se conservan el identificador de sesión, las capacidades, la entidad y el
asiento autorizados. Las entradas pendientes del transporte anterior se
descartan y se reinicia su secuencia de movimiento. Una desconexión confirmada
o el vencimiento de la reserva libera la entidad y su asiento. Un saludo
nuevo en un servidor privado sigue sujeto a invitación. En un servidor
público, si la reserva ya no es válida, el cliente puede abrir una sesión
nueva. Una invitación usada se mantiene consumida, incluso tras reanudar.
`--run-for-ms` conserva el plazo establecido en la primera negociación.

## Heartbeat y RTT

Ambos extremos envían PING periódicamente y responden PONG con la misma sesión y secuencia.
Cada emisor conserva las secuencias recientes y sus instantes monotónicos
de envío, con un máximo de 64. El dedicado limita además la ventana a
`1 + timeout / intervalo`. Un PONG pendiente calcula `steady_clock::now() - sentAt` y consume su muestra. Las
respuestas reordenadas dentro de la ventana se aceptan. Los duplicados, secuencias no solicitadas,
muestras sobrescritas o más antiguas que el timeout se ignoran y no renuevan actividad.

Un PING válido también cuenta como actividad. El timeout mide ausencia de mensajes válidos
de aplicación, aunque el transporte continúe conectado. Las frecuencias de polling influyen
en el RTT. La ventana conserva como máximo los últimos 64 envíos: con heartbeat de 100 ms,
una muestra puede ser sustituida tras 6,4 segundos aunque el timeout configurado sea mayor.
Si la cola de envío se llena, se omite esa sonda o respuesta y el ciclo de latidos
continúa. Las sondas omitidas se retiran del historial de RTT. El plazo de inactividad
sigue aplicándose durante la congestión.

### Desfase de reloj

El cliente conserva el instante local de envío del PING. Con el bit 13
negociado, el dedicado añade a su PONG dos marcas de reloj monotónico
en microsegundos, tomadas al procesar el PING y al preparar la respuesta.
El cliente usa su instante de recepción para separar el tiempo de
respuesta del dedicado del tránsito de ida y vuelta. Los PONG que el
cliente envía al dedicado conservan el formato de 28 bytes.

El centro del intervalo de desfase es la estimación del reloj del
dedicado menos el reloj local. La mitad del tránsito, redondeada hacia
arriba, es el margen de incertidumbre de la muestra. El cliente descarta
muestras invertidas o que atribuyen al dedicado una duración mayor que
el RTT, y selecciona la de menor demora entre las últimas ocho muestras
válidas. Una nueva conexión reinicia la ventana. Los dos relojes son
monotónicos y no representan hora civil.
[Cálculo de cuatro marcas](https://datatracker.ietf.org/doc/html/rfc5905#section-8).

## Errores

Los rechazos de aplicación conservan el código VIMP y el motivo recibido.
Cuando el cierre remoto llega primero, el cliente conserva el código de
transporte y su motivo. Los códigos de cierre del dedicado se expresan
como 1.000 más el código VIMP. El vencimiento local de los latidos se
identifica con el código VIMP 5.

| Código | Nombre | Uso |
|---|---|---|
| 1 | InvalidPacket | Paquete, cabecera o fiabilidad inválidos |
| 2 | UnexpectedMessage | Dirección, estado o sesión incorrectos |
| 3 | ServerFull | Capacidad de transporte o plazas de sesión agotadas |
| 4 | HandshakeTimeout | No se completó el saludo |
| 5 | Timeout | Sin actividad válida en el tiempo permitido |
| 6 | RateLimit | Exceso de mensajes o bytes |
| 7 | ServerShutdown | Cierre ordenado del servidor |
| 8 | InternalError | Fallo al enviar heartbeat o agotamiento de IDs |
| 9 | UnsupportedCapabilities | No se satisfacen las capacidades requeridas |
| 10 | AuthenticationFailed | Falta una invitación válida para el servidor protegido |
| 11 | ResumeUnavailable | Credencial o estado de reanudación no disponible |
| 12 | ResumePending | El transporte anterior de la sesión autenticada sigue activo |

El transporte puede rechazar antes de que exista un canal apto para enviar ERROR. Por
capacidad, se usa el motivo GNS 1003. Los cierres ordinarios usan 1000; los errores de aplicación
usan `1000 + código ERROR`, incluido 1009 para capacidades incompatibles. Otros fallos tempranos
pueden cerrar con 1008. El cliente conserva el código recibido en ERROR o en el motivo del
transporte mediante `error_code()`. La entrega de ERROR no se garantiza frente a pérdida de conexión.
Al detener el servidor se drena la cola fiable hasta 250 ms, un plazo acotado y no una promesa
de recepción en el peer.

## Ejemplo verificable

PING con sesión `0x0102030405060708` y secuencia 9:

```text
56 49 4D 50 00 02 04 00 00 00 00 10
01 02 03 04 05 06 07 08 00 00 00 00 00 00 00 09
```

La prueba `Protocol.GoldenPingUsesNetworkByteOrder` comprueba estos bytes exactos.

## Extensión de voz de VIMP

El bit 4 de extensiones negocia la voz con el servidor habilitado, jugador con movimiento y mundo fragmentado. El canal de transporte 2 usa entrega no fiable sin espera y prioridad inferior a control (0) y mundo (1). La conexión física y el presupuesto de recepción del bucle se comparten. El servidor comprueba la sesión del emisor y exige secuencia creciente. Cada trama PCM tiene 177 bytes, con enteros en orden de menor a mayor peso.

| Campo | Bytes |
| --- | ---: |
| Marca 0x56 y formato 1 | 2 |
| Sesión de origen distinta de cero | 8 |
| Secuencia distinta de cero | 4 |
| Ruta 0 proximidad, 1 privada o 2 radio | 1 |
| Canal, cero solo para proximidad | 2 |
| 80 muestras mono con signo de 16 bits a 8 kHz | 160 |

La voz permanece desactivada por defecto. El anfitrión llama a `Server::enable_voice(radio)` antes de negociar y asigna un canal privado o de radio con `set_voice_channel`. El cliente habilita y pulsa con `enable_push_to_talk` y `press_to_talk` antes de enviar mediante `send_voice`. La recepción usa `set_voice_sink`. El control `mute_microphone` inhibe el envío y `mute_voice` bloquea a un participante en el receptor. `set_voice_gain` admite de 0 a 2 y satura al intervalo de 16 bits.

### Dispositivos

Activa proximidad en el dedicado con `--voice-radius 15`. En el cliente, `--voice-list 1` enumera por separado entradas y salidas disponibles. Con la selección de índices de tu equipo usa `--interactive walk --voice-input 0 --voice-output 0`. Cada dispositivo es opcional. Tras negociar voz, T abre el micrófono seleccionado y R lo cierra. Cada pulsación dura como máximo diez segundos. No se abre la entrada al enumerar. Los controladores de audio transfieren muestras mediante colas acotadas sin ejecutar lógica del mundo. Las pruebas automáticas utilizan el controlador virtual y excluyen verificación acústica de hardware.

### Voz comprimida y reproducción

El formato 2 conserva los primeros 17 bytes de la trama, salvo el discriminante de formato. Sustituye las 80 muestras por un paquete Opus de 1 a 160 bytes correspondiente a 10 ms mono a 8 kHz. El servidor retransmite los bytes sin decodificarlos. El cliente de consola selecciona un objetivo de 24 kb/s para el micrófono. El receptor valida la duración antes de decodificar. Mantiene hasta 32 emisores con 16 paquetes por emisor, usa 30 ms de espera por defecto y permite 0 a 100 ms con `set_voice_delay`. El reproductor ordena los paquetes recibidos, descarta duplicados y cubre hasta tres ausencias consecutivas si ya hay una trama posterior del mismo canal. Para PCM inserta silencio. Tras 200 ms sin llegadas o una pausa larga reinicia el búfer. Los controles de sesión y secuencia de servidor descartan tramas antiguas antes de retransmitir.

El presupuesto de prueba local de 120 ms cubre captura virtual, datos de audio generados, codificación y transporte local, búfer, decodificación y salida virtual. Se mide desde el inicio estimado de cada periodo de captura, sin latencia de hardware físico. Repite con `vimp-tests --gtest_filter=*VoiceCaptureThrough* --gtest_repeat=5`. Para el [banco del códec](validation/s15-codec.csv) ejecuta en PowerShell de Windows con System.Speech `./tests/audio_fixture.ps1 -OutputFile voz.raw` sobre una ruta nueva fuera del repositorio y después `vimp-audio-bench voz.raw`. La muestra local usó la voz Sabina, SHA-256 `ec5c1ae8340bee7ebb2b5b5c82f88ef479056f16b7c37ece58055302f1a890ef`. La SNR mide el error frente a la señal original con compensación del retardo del codificador. La tasa VIMP incluye los 17 bytes de cabecera, excluye el transporte y las medidas de tiempo dependen del equipo.

El anfitrión concede o revoca por sesión `set_voice_permissions(session, {transmit, listen, admin})`. Con voz negociada se permite hablar y escuchar por defecto. Administrar requiere concesión explícita. `manage_voice_channel(actor, target, channel)` exige que el anfitrión identifique al actor autenticado y comprueba ese permiso antes de asignar un canal válido. Ninguna trama de audio otorga permisos. La revocación afecta al reenvío desde ese instante, sin recuperar audio ya entregado.

La ventana fija de un segundo admite 110 mensajes por emisor y 440 por receptor, con sus topes de bytes respectivos de 110 y 440 veces el tamaño máximo de paquete. Los intentos rechazados también consumen entrada. Cada `Server::poll` admite hasta 512 intentos de reenvío de audio. `voiceSent` cuenta encolados, `voiceRejected` tramas inválidas o denegadas, `voiceLimited` cortes por cuota de entrada o del ciclo y `voiceSkipped` omisiones por destino o transporte. La entrega puede ser desigual en saturación. Las ventanas fijas permiten ráfagas en sus bordes.

### Elección del códec

En [1.031 tramas de voz sintética](validation/s15-codec.csv), PCM lineal de 16 bits mono a 8 kHz requiere 128 kbit/s de muestras y 141,6 con cabeceras VIMP. Se conserva como referencia exacta sin retardo de codificación. Opus 1.6.1 a objetivo 24 kbit/s consumió 28,82 kbit/s con cabeceras (79,6 % menos), 31,90 µs por ida y vuelta del códec y 52 muestras de retardo (6,5 ms). Frente al objetivo de 16, mejora de 9,48 a 9,69 dB con 4,27 kbit/s adicionales. A 32 se ganan solo 0,02 dB más. Conservamos 24 como equilibrio en este corpus. La SNR no mide inteligibilidad ni generaliza a otros hablantes.

Cotejamos el archivo `share/opus/copyright` instalado con las [condiciones de Opus](https://opus-codec.org/license/). Para redistribuir la biblioteca conservamos el aviso completo, las condiciones y la exención de garantía en los materiales del paquete. Las marcas ROCLIC identifican el código propio. No implican respaldo de los autores de la biblioteca.

### Evaluación de servicio de voz separado

El piloto [voice_tunnel.py](../tests/voice_tunnel.py) usa el [esquema MumbleUDP.proto de 1.5.939](https://raw.githubusercontent.com/mumble-voip/mumble/v1.5.939/src/MumbleUDP.proto) y los [identificadores de mensajes](https://github.com/mumble-voip/mumble/blob/v1.5.939/src/MumbleProtocol.h). Mantén el esquema fuera del árbol con sus avisos originales. Ejecuta `python tests/voice_tunnel.py RUTA_VIMP_AUDIO_BENCH RUTA_PROTOC RUTA_MumbleUDP.proto`. Solo abre TCP en 127.0.0.1. Verifica que el mensaje de audio conserve la carga Opus y el número de trama en ambos sentidos tras decodificación y recodificación con protoc. Con 18 bytes de audio midió 32 y 34 bytes por mensaje de túnel según el sentido. También rechaza longitudes superiores a 256 antes de leer el cuerpo.

Un servicio aparte podría descargar reenvíos, pero exige asociar sesiones, replicar permisos y posiciones, resolver caídas parciales y configurar identidad, cifrado y puertos adicionales. TCP conserva el orden a costa de retener audio posterior durante retransmisiones. Mantenemos el transporte integrado. Es una evaluación del formato moderno sobre un túnel local, sin servidor externo, negociación de versiones, TLS ni validación del transporte UDP cifrado. No se distribuye una implementación de terceros.

### Decisiones de audio

| Alternativa evaluada | Decisión en VIMP | Límite |
|---|---|---|
| Distancia declarada por el cliente | Calcular proximidad con posiciones del servidor | Coste de recorrer los destinos |
| Destinos múltiples configurables | Una pertenencia privada o de radio por sesión y proximidad independiente | Sin escucha simultánea de varias radios |
| Cola común de reproducción | Búfer por emisor y mezcla de las voces disponibles cada 10 ms mediante `set_playback_sink` | Hasta 32 emisores residentes, sin espacialización |
| Mezcla propia del motor | Ganancia individual y suma con saturación final en el cliente | Salida mono, posible recorte con señales fuertes |
| Servicio externo | Transporte integrado con cuotas por sesión | Comparte enlace y bucle con el mundo |

`set_voice_sink` sigue entregando las tramas individuales. El dispositivo seleccionado recibe solo la mezcla. La auditoría de implementaciones externas se conserva por separado.

### Presupuesto concurrente local

Con mundo en movimiento y envío a 20 Hz, el ensayo `VoiceLoadPreservesWorldCadence` exige al menos 32 actualizaciones en dos segundos y p95 entre actualizaciones de hasta 100 ms (dos periodos). El p95 de `Server::poll` debe quedar dentro de 33,33 ms para el objetivo de 30 ticks/s. Compara primero silencio y después seis emisores de tramas de 10 ms con un oyente adicional en loopback. El ensayo requiere respuestas de control, audio mezclado y descartes de salida por cuota. No mide Internet ni 500 micrófonos simultáneos.

La reanudación autenticada conserva permisos de voz, canal, cuotas y secuencia de la sesión. El cliente mantiene también silenciamientos y ganancias al retomar la sesión. Cada apertura descarta el audio pendiente y deja cerrado el pulsador. Una conexión nueva sin reanudación reinicia las preferencias por sesión. El estado del codificador se reinicia al abrir la conexión y al cambiar de ruta o de número de canal.

## Attachment extension

Extension bit 5 (0x20) is independent of vehicle state. Version 2 peers request it through Extensions. A sender only transmits links to peers that negotiated the bit. Other views retain absolute positions. The server clears the parent ID if the parent is outside the selected view.

In a WorldFragment, bit 7 of the total byte flags a parent column. The low seven bits give the total, still at most 64. Keep the layout byte and its count rules unchanged. In an extended WorldDelta entry, field bit 2 (0x04) identifies a parent. Append the unsigned 64-bit network-order ID after existing optional fields. Zero means detached. Deltas omit the field for a detached item because each updated record replaces the previous record. Before the reliable extension reply arrives, the decoder accepts only requested extension fields to tolerate reordered world traffic. Presentation hides attachment IDs until confirmed. After the reply, decoding uses the confirmed mask and rejects unnegotiated fields. A fragment with all fields carries four 55-byte entities, plus 31 header bytes. The largest uncompressed view fits 4016 bytes in the existing 4096-byte minimum burst.

Validate the graph after full assembly or delta application. Only objects and props may have a nonzero parent. That ID must exist in the same assembled view and must itself have no parent. This rejects self-links, dangling references, chains and cycles. The interpolation buffer stores the link with the source frame. [Wire and assembly tests](../tests/world_assembly_tests.cpp) and [mixed-client tests](../tests/network_tests.cpp).

## Medir la compresión

El servidor contabiliza los fragmentos aceptados por el transporte y muestra el resumen Queued con logLevel debug. El cliente contabiliza los fragmentos de la sesión activa tras validar su formato y muestra Received al salir. saved_bytes suma el tamaño sin comprimir menos el tamaño transmitido para cada fragmento. Se excluyen cabeceras del transporte, reenvíos, deltas y otros mensajes. Los contadores no modifican el formato en la red. Ver [matriz](COMPATIBILITY_MATRIX.md#contadores-de-fragmentos).
