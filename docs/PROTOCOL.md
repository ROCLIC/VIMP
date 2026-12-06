# Protocolo VIMP, versión 2

GameNetworkingSockets delimita los mensajes sobre UDP. Cada mensaje de aplicación contiene
exactamente un paquete VIMP; no se concatenan paquetes ni se transmiten estructuras C++.
Todos los enteros son **sin signo, en big endian**, sin alineación ni padding.

## Cabecera de 12 bytes

| Offset | Bytes | Campo | Validación |
|---|---|---|---|
| 0 | 4 | Magic | `56 49 4D 50` (ASCII `VIMP`) |
| 4 | 2 | Version | `00 02` |
| 6 | 1 | Message type | 1..6 |
| 7 | 1 | Reserved flags | Siempre 0 |
| 8 | 4 | Payload length | Exactamente `tamaño recibido - 12` |

Tamaño total admitido: 12..256 bytes antes de validar el tipo. Los tamaños concretos de cada
tipo son más restrictivos. Se rechazan truncamientos, tipos desconocidos, campos inválidos y
bytes sobrantes. La capa GNS también limita el tamaño de cada mensaje recibido a 256 bytes.

Las cadenas usan `u8 longitud` seguido de esa cantidad de bytes ASCII imprimibles `0x20..0x7E`.
No contienen terminador NUL y no se admiten cadenas vacías. Esta primera versión no admite
nombres Unicode; hacerlo requerirá reglas de codificación y validación explícitas.

## Mensajes

| ID | Nombre | Payload en orden | Tamaño total | Transporte |
|---|---|---|---|---|
| 1 | CLIENT_HELLO | `u64 nonce`, `u32 requestedCapabilities`, `u32 requiredCapabilities`, `string name` (1..32) | 30..61 | Fiable |
| 2 | SERVER_WELCOME | `u64 session`, `u64 echoedNonce`, `u32 heartbeatMs`, `u32 timeoutMs`, `u32 capabilities` | 40 | Fiable |
| 3 | CLIENT_DISCONNECT | `u64 session`, `u16 reason` | 22 | Fiable |
| 4 | PING | `u64 session`, `u64 sequence` | 28 | No fiable |
| 5 | PONG | `u64 session`, `u64 sequence` | 28 | No fiable |
| 6 | ERROR | `u16 code`, `string message` (1..128) | 16..143 | Fiable |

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

`requiredCapabilities` debe incluir heartbeat y ser subconjunto de `requestedCapabilities`.
Los bits opcionales desconocidos se ignoran. Si un bit requerido no está admitido, el servidor
envía ERROR 9 y cierra sin asignar sesión. WELCOME anuncia la intersección solicitada/admitida;
el cliente verifica que solo incluya bits solicitados y satisfaga todos los requeridos.

El cliente estándar solicita y requiere ambas capacidades. La API permite una conexión mínima
con heartbeat. En ese caso, `disconnect()` cierra localmente el transporte y lo registra como
cierre local sin reconocimiento de aplicación; no envía CLIENT_DISCONNECT. Si un cliente envía
ese mensaje sin haber negociado el bit 1, el servidor lo rechaza.

El protocolo 2 no acepta paquetes del protocolo 1. La migración desde 0.0.1 requiere actualizar
cliente y servidor juntos; no hay una conversión silenciosa entre formatos.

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
Después solo admite PING, PONG y CLIENT_DISCONNECT con la sesión de esa conexión.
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

`Client::connect` puede llamarse desde Idle, Closed o Failed. Una reconexión crea una sesión
nueva y limpia muestras RTT, contadores, errores y capacidades; no reanuda la sesión anterior.
Invocarlo mientras existe una conexión activa produce un error de lógica.

## Heartbeat y RTT

Ambos extremos envían PING periódicamente y responden PONG con la misma sesión y secuencia.
Cada emisor conserva sus últimas 64 secuencias en una ventana fija y sus instantes monotónicos
de envío. Un PONG pendiente calcula `steady_clock::now() - sentAt` y consume su muestra. Las
respuestas reordenadas dentro de la ventana se aceptan. Los duplicados, secuencias no solicitadas,
muestras sobrescritas o más antiguas que el timeout se ignoran y no renuevan actividad.

Un PING válido también cuenta como actividad. El timeout mide ausencia de mensajes válidos
de aplicación, aunque el transporte continúe conectado. Las frecuencias de polling influyen
en el RTT. La ventana conserva como máximo los últimos 64 envíos: con heartbeat de 100 ms,
una muestra puede ser sustituida tras 6,4 segundos aunque el timeout configurado sea mayor.

## Errores

| Código | Nombre | Uso |
|---|---|---|
| 1 | InvalidPacket | Paquete, cabecera o fiabilidad inválidos |
| 2 | UnexpectedMessage | Dirección, estado o sesión incorrectos |
| 3 | ServerFull | Reservado para mensaje de aplicación; capacidad se rechaza antes de aceptar |
| 4 | HandshakeTimeout | No se completó el saludo |
| 5 | Timeout | Sin actividad válida en el tiempo permitido |
| 6 | RateLimit | Exceso de mensajes o bytes |
| 7 | ServerShutdown | Cierre ordenado del servidor |
| 8 | InternalError | Fallo al enviar heartbeat o agotamiento de IDs |
| 9 | UnsupportedCapabilities | No se satisfacen las capacidades requeridas |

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
