# Hoja de ruta

VIMP tiene como destino servidores personalizados y comunidades de roleplay para GTA VI.
La Alpha independiente comprueba el núcleo con un mundo simulado. Cada versión requiere
pruebas y documentación. La capacidad de jugadores se determinará mediante medición.

## Qué toma VIMP de los orígenes de FiveM

FiveM creció a partir de un framework que tuvo varias formas desde 2014. Su experiencia
orienta el orden de VIMP. Primero se construyen y prueban el núcleo, el servidor dedicado
y las herramientas para operadores. Después se prueba el adaptador con interfaces
permitidas para GTA VI en PC. [Presentación de FiveM](https://fivem.net/).

El servidor configurable y la comunidad de creadores se desarrollan juntos. VIMP usa
manifiestos propios, selección de recursos al arrancar, dependencias y ejemplos Lua que
se pueden copiar y adaptar al mundo simulado. El sitio y GitHub Discussions ofrecen
un lugar para probar la Alpha, compartir propuestas y reportar errores. [Recursos en FiveM](https://docs.fivem.net/docs/scripting-manual/introduction/introduction-to-resources/) · [Recursos en VIMP](RESOURCES.md).

## Referencia técnica de SixM

Los eventos de scripts, las consultas de jugadores y el cliente de pruebas de SixM
inspiraron dos cambios en VIMP. Los recursos del dedicado reciben el estado de las
sesiones tras el saludo y pueden publicar mensajes en el registro de su recurso. La
prueba de carga mide RTT con clientes propios que se conectan a un dedicado iniciado en
la misma máquina. [Documentación Lua de SixM](https://github.com/DerpyLeader/SixM/blob/da49cccbb4694f13e1fe96fe83b6a276d5f2cb7f/docs/scripting.md) · [Proyecto SixM](https://github.com/DerpyLeader/SixM/tree/da49cccbb4694f13e1fe96fe83b6a276d5f2cb7f).

Las opciones de scripts y los temporizadores de SixM también inspiran la Alpha 0.1.9.
Cada recurso de VIMP lee su propio grupo de opciones y puede programar una acción
aplazada. El puerto usa ambas funciones para activar su baliza cuando hay visitantes.
[Configuración de SixM](https://github.com/DerpyLeader/SixM/blob/da49cccbb4694f13e1fe96fe83b6a276d5f2cb7f/docs/scripting.md#convars) · [API de VIMP](SCRIPTING.md).

| Función revisada en SixM 0.4.0 | Estado en VIMP |
|---|---|
| Dedicado, protocolo, cliente de pruebas y directorio | VIMP tiene dedicado UDP, cliente de consola, directorio y panel de operador. El adaptador simulado replica jugadores, vehículos y objetos |
| Recursos Lua, sesiones y temporizadores | VIMP carga recursos con dependencias y opciones propias. La rama de desarrollo agrega eventos por jugador y mensajes entre recursos |
| Launcher con búsqueda, favoritos e historial | VIMP tiene conexión directa y directorio. La búsqueda se incorpora en la rama de desarrollo. Quedan pendientes favoritos e historial |
| Lua en el cliente, comandos, eventos de red, exportaciones y SQLite para recursos | Quedan pendientes. Requieren permisos, versiones de API, validación de mensajes y almacenamiento con alcance por recurso |
| Integración en GTA VI | SixM publicó una pre-alpha de infraestructura y documenta que su código aún no se ha ejecutado dentro de GTA VI. VIMP valida su infraestructura con un adaptador simulado |

[Publicación de SixM](https://github.com/DerpyLeader/SixM/releases/tag/v0.4.0) · [Estado de integración de SixM](https://github.com/DerpyLeader/SixM/blob/da49cccbb4694f13e1fe96fe83b6a276d5f2cb7f/docs/game-integration.md).

| Versión | Alcance | Criterio de salida |
|---|---|---|
| 0.0.1 | Núcleo y servidor dedicado | Compilar, handshake real con dos clientes, RTT, límites y cierre probado |
| 0.0.2 | Protocolo y sesiones avanzadas | Negociación de capacidades, reconexión definida, errores y pruebas de pérdida/latencia |
| 0.0.3 | Sincronización de posiciones | Snapshots autoritativos del mock y límites de frecuencia/tamaño |
| 0.0.4 | Sistema de entidades | EnTT, ciclo de vida, creación/destrucción y referencias generacionales |
| 0.0.5 | Predicción e interpolación | Historial acotado y pruebas deterministas de reconciliación |
| 0.0.6 | Vehículos y objetos simulados | Autoridad, propiedad y actualizaciones de objetos del mock |
| 0.0.7 | Motor Lua | Lua y sol2, límites de ejecución y API documentada |
| 0.0.8 | Sistema de recursos | Manifiestos, dependencias, carga/descarga y aislamiento de fallos |
| 0.0.9 | SDK de desarrolladores | Contratos públicos versionados, ejemplos reales y compatibilidad |
| 0.1.0 | Alpha funcional independiente | Escenario completo con mock, pruebas de carga y distribución reproducible |
| 0.1.1 | Launcher nativo para Windows | Conexión a un servidor por dirección y puerto, entrada validada y ciclo de vida del cliente |
| 0.1.2 | Directorio de servidores | Enrolamiento, presencia con caducidad y consulta desde el launcher |
| 0.1.3 | Panel y autenticación de operadores | Sesiones revocables, registro, presencia y retirada de servidores |
| 0.1.4 | Autenticación por invitación | Identidad de juego y validación al entrar en un servidor protegido |
| 0.1.5 | Operación y preparación del adaptador | Administración local verificable, directorio editable, escenario opcional y paquetes Windows/Linux |
| 0.1.6 | Replicación ampliada | Hasta 64 entidades por estado, recuperación de fragmentos incompletos y compatibilidad con el formato anterior |
| 0.1.7 | Tráfico de sincronización | Menos envíos en reposo, codificación compartida y recuperación tras pérdida con clientes de distintas versiones |
| 0.1.8 | Primer escenario por perfil | Selección de recursos y dependencias, puerto simulado, paquetes con guía de arranque y prueba real del cliente |
| 0.1.9 | Reglas de escenario configurables | Sesiones de jugador en Lua, opciones por recurso y temporizadores comprobados en el puerto |
| Cuando exista una vía autorizada | Adaptador para GTA VI | Viabilidad técnica y legal verificada, entorno de integración permitido y pruebas verificables |

## Avance 0.1.0 y siguientes incrementos

La versión 0.0.2 implementa negociación de capacidades reales, códigos de error conservados
por el cliente, reconexión con sesión nueva y ventana de 64 muestras de RTT. Incluye pruebas
deterministas de reordenamiento, caducidad, latencia inyectada y pérdida total de paquetes.
La validación por plataforma se registra en `VALIDATION.md`.

La versión 0.0.3 publica snapshots de posiciones autoritativas del adaptador simulado y los
muestra en los clientes. Conserva la compatibilidad con 0.0.2 mediante una capacidad opcional.
La versión 0.0.4 incorpora EnTT y el ciclo de vida de entidades con referencias generacionales.
Los snapshots completos comunican altas y bajas. La 0.0.5 añade interpolación remota y
predicción para un jugador simulado con corrección del servidor. La 0.0.6 añade vehículos
y objetos tipados, sus posiciones compartidas y control de conducción exclusivo.
La 0.0.7 habilita scripts Lua de servidor con acceso acotado a objetos propios. La 0.0.8
carga paquetes con manifiesto y dependencias. La 0.0.9 incluye una herramienta para crear
y ejecutar recursos localmente, con esquema JSON y documentación. La 0.1.0 añade control
manual del mundo simulado y una prueba corta de 16 sesiones en loopback, ocho de ellas
con personajes. Para estimar capacidad sostenida queda pendiente medir CPU, memoria
y colas bajo condiciones de red externas.

El directorio, la autenticación por invitación y la administración local ya tienen flujos
comprobados. La [guía del adaptador](ADAPTER.md) describe el contrato y las pruebas que se
deben repetir al incorporar una integración autorizada. La capacidad sostenida, la
identidad del servidor en redes públicas y la firma de distribución conservan sus propios
criterios de validación.
