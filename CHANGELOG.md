# Historial de cambios

## En desarrollo

- Inicio muestra cuántos favoritos y destinos recientes tienes. Ajustes recuerda los reintentos de conexión pública y recupera el valor anterior si falla el guardado.

- El launcher conserva los temporales de sesiones anteriores cuando se vuelve a guardar el perfil y comprueba la escritura antes de reemplazarlo.

- El perfil opcional del dedicado registra contadores y máximos durante toda la sesión. Los percentiles conservan la ventana de 8.192 muestras. Consulta la [guía de medición](docs/PRODUCTION_OPERATIONS.md#detectar-crecimiento-de-memoria).

- Core conserva ticks completados si falla el registro al reiniciar. Se validan las dependencias de las extensiones en ambos extremos y la vigencia de las vistas espaciales.
- El [contrato de adaptación](docs/ADAPTER.md) rechaza giros no admitidos. El editor avisa al usar una API del lado equivocado y la activación de recursos limpia su temporal si falla.
- Al cambiar host o puerto de un servidor, sustituye la credencial del agente según la [guía del directorio](docs/DIRECTORY.md). Se amplían las [pruebas de recuperación y compatibilidad](docs/DEVELOPMENT_PROGRESS.md#segunda-revisión-de-los-quince-sistemas).

- Core detiene el bucle al cerrar desde un callback y protege el ciclo de ejecución ante reentrada y excepciones.
- Cliente y servidor filtran Ping repetidos y conservan el reordenamiento reciente. El banco local separa caudal observado y variación de RTT.
- Se fijan los 26 identificadores de protocolo v2 y se prueban mutaciones de paquetes válidos.

- Indicador de sesión alimentado por el cliente, cierre desde el launcher y selector de reintentos de conexión pública para Windows.

- Panel de operador con visibilidad inicial y ficha de región, idioma, categoría y etiquetas. Las modificaciones por CLI de estos campos incrementan la revisión del servidor.

- Interfaz de Windows con portada, servidores, cuenta, ajustes y consola local F8. Búsqueda por etiquetas y sugerencias por ocupación. Accesos privados desactivados desde su creación hasta que se valida la sesión.

- Instalador adicional de Windows x64 para la Alpha 0.1.11. Incluye el ZIP original, comprueba su integridad, crea el acceso de Inicio y permite reparar o desinstalar desde el mismo asistente. Se mantienen los paquetes originales y su archivo de sumas.

## 0.1.11 Alpha

- El ZIP para Windows x64 incluye la ventana de Roleplay compilada y un intérprete privado. **Probar Roleplay** inicia un servidor privado temporal y un cliente en el mismo equipo con una identidad de prueba. Los datos se descartan al finalizar la sesión.
- Esta entrega reúne las mejoras de Lua, ScriptGuard, personajes, compraventas, copias, directorio y administración acumuladas desde 0.1.10. Las herramientas de autor y los servicios opcionales mantienen sus requisitos propios. La distribución Alpha carece de firma de producción.

- El launcher de Windows permite [abrir Roleplay local](docs/SDK.md#roleplay-local-en-el-launcher) desde una cuenta vinculada en instalaciones de desarrollo preparadas. Al cerrar la ventana, la sesión de cuenta o el launcher, se solicita la desconexión del cliente. La conexión por consola sigue disponible.

- Nuevo [ensayo de capacidad y restauración de recibos](docs/RECEIPT_CAPACITY.md) con dos comunidades sintéticas. El historial visible de cada cuenta conserva dos compras y dos ventas.

- Nueva [ventana de recursos para Windows x64](docs/SDK.md#ventana-nativa-del-sdk-en-windows) de uso opcional. Se abre desde el SDK con un perfil temporal. El cierre de la ventana finaliza la sesión local. El navegador externo conserva su recorrido independiente.

- El recurso de roleplay muestra las dos últimas compras y las dos últimas ventas confirmadas de cada cuenta en la consola y en la interfaz local. Las carteras y los recibos se actualizan juntos. [Uso y compatibilidad](examples/roleplay/README.md#recibos-de-mi-cuenta).

- El directorio añade copias privadas y restauración de los [vínculos de cuentas por servidor](examples/roleplay/README.md#custodia-de-los-vínculos-por-servidor). La comprobación de la etiqueta al arrancar es opcional. Los vínculos requieren archivos normales sin enlaces simbólicos o duros.

- El launcher de Windows ya permite entrar con una cuenta vinculada en un servidor privado de la misma máquina. La invitación se entrega al cliente sin copiarla a mano. Se conservan la conexión directa y los códigos manuales.

- La interfaz de roleplay puede conectarse al cliente independiente en una sesión local. Conserva su secuencia al recargar la pestaña. La consola rechaza caracteres no ASCII sin convertir importes en cantidades distintas.

- Nueva consola opcional de recursos, ofertas con aceptación explícita y escrituras condicionales para confirmar el intercambio de una sola vez. El identificador persistente se limita al permiso de servidor `accounts`.

- Prueba multiplataforma de límites de Lua con dependencias, reinicios y contención de SQLite.
- El directorio puede emitir invitaciones de cuenta para un dedicado privado. El ejemplo de roleplay permite gestionar los personajes propios a través de la sesión verificada.

- El contrato de cliente ofrece una referencia espacial de jugador o vehículo validada y separada de cualquier proveedor de juego.

- El perfil UDP sostenido registra tiempos por cliente tras los cortes, tasas, pérdidas inducidas y consumo del proceso dedicado.

- El catálogo de ScriptGuard permite resolver denuncias, consultar decisiones y paginar el historial local.

- El launcher de Windows valida la unicidad y presentación de las entradas del directorio.

- El panel permite investigar el historial administrativo por operador, ámbito, operación y resultado.

- La orden local de venta de inventario registra las dos carteras en una transacción con la nueva función de servidor `storage.put_pair`.

- Los personajes de ejemplo conservan su identificador y apariencia por ranura tras reiniciar el dedicado.

- El servidor puede reservar salas de voz privadas, consultar sus miembros y revocar el acceso durante una reconexión.

- Al recargar una interfaz NUI se rechazan las peticiones tardías de la sesión retirada sin escribir en un proceso cerrado.

- [ScriptGuard](docs/SCRIPTGUARD.md) permite liberar una plaza individual con `unbind` y conserva el resto de instalaciones vinculadas.

- El [SDK](docs/SDK.md) reproduce los límites de Lua de una configuración local con `--budgets` en ambos perfiladores y en el laboratorio de recursos.

- La vista previa NUI conserva el rechazo HTTP 403 en Windows al recibir un POST fragmentado de un origen no autorizado.

- La [licencia de ROCLIC](LICENSE.md) permite el uso de paquetes oficiales por la comunidad y exige permiso escrito para modificar o reutilizar el código fuente del proyecto. La comprobación de procedencia compara la copia instalada con el original y conserva los avisos de terceros.

- ScriptGuard cifra y firma recursos versionados, comprueba la autorización en el motor y permite instalar actualizaciones verificadas desde el SDK. Incluye una autoridad local, cinco planes de licencia, registro de operaciones y arranque administrado del servidor, cliente y launcher.

- Se añade un ensayo de recuperación con imágenes sintéticas intercambiadas entre Windows y Linux.
- El firmador de Windows puede generar claves bajo el perfil local de DPAPI y verificar el canal antes de publicar.
- Se añaden métricas de sesión, un ensayo de UDP entre dos redes aisladas, cortes periódicos durante sesiones en movimiento y rondas de carga en un mismo proceso dedicado.

- El servicio puede autorizar mediante `--catalog-origin` a un portal HTTPS para leer únicamente la lista pública de servidores.
- El directorio permite crear y verificar copias con el servicio en marcha. Al restaurar, se conservan perfiles y reglas, y se renuevan los accesos.
- Se añaden las rutas de supervisión `/v1/live` y `/v1/ready` y los comandos locales `overview` y `rotate` para consultar revisiones y renovar credenciales de presencia.
- Se negocia la relación entre objetos y entidades visibles. Los clientes anteriores conservan las posiciones absolutas.
- El adaptador del cliente recibe escenas interpoladas y envía intenciones de movimiento. El simulador valida el lote completo antes de aplicar eventos.
- El gestor controla el ciclo de vida de Lua mediante un contrato de ejecución independiente del lenguaje.
- El agente puede publicar la ocupación en dos directorios con credenciales independientes.
- Los servidores privados admiten listas de acceso por instancia. Las suspensiones tienen prioridad.

- El launcher permite registrar y recuperar cuentas mediante códigos temporales del administrador y filtrar servidores por región.
- El panel muestra CPU, RAM residente y pico de memoria de cada servidor supervisado.
- El laboratorio compara 30 y 60 Hz con 64, 128 y 256 clientes en movimiento.
- El dedicado inicializa y cierra el mundo mediante un contrato de proveedor. Se conserva la simulación de prueba.
- El bloque 6 reduce el trabajo de selección por relevancia y mide coste y memoria bajo carga.
- El operador puede acotar por recurso la memoria, las instrucciones y el consumo de CPU de Lua.
- El laboratorio muestra tráfico de dos clientes, vistas y diferencias de estado, y mide retardo y pérdidas.
- Se añaden sesiones de compatibilidad, generación de casos con semilla y diagnósticos nativos en Linux.

Las entregas públicas quedan vinculadas por etiqueta, revisión y archivos en el [inventario](docs/validation/S28-releases.json). La entrada histórica 0.0.1 carece de etiqueta pública en ese inventario. Los incrementos en desarrollo aún no forman parte de una nueva descarga.


- Conductor y hasta tres pasajeros pueden entrar y salir del vehículo durante la misma sesión.
- La demo admite una flota configurable con control exclusivo por vehículo y reasignación al desconectarse el conductor.
- El dedicado puede guardar las posiciones de la flota en SQLite y recuperarlas al arrancar.
- El panel puede supervisar el inicio y el reinicio de una flota persistente.
- El dedicado recibe paquetes en lotes acotados y conserva el presupuesto por ciclo.
- La relevancia por distancia limita las entidades visibles por observador en mundos simulados más amplios.
- El dedicado comparte la codificación del estado entre observadores con la misma vista.
- El banco de carga mide el movimiento simultáneo en cuatro zonas y verifica la vista de cada cliente.
- La prueba de carga con dedicado separado contrasta los cierres de los clientes con el registro del servidor.
- El SDK analiza declaraciones de manifiestos Lua de forma estática y señala qué requiere revisión.
- El SDK informa el tiempo por recurso Lua, su memoria y los fallos del watchdog en servidor y cliente.
- El dedicado puede publicar mediciones acumuladas de Lua en su registro mientras atiende sesiones.
- Los manifiestos admiten Lua local de servidor, cliente y un archivo común evaluado en máquinas virtuales separadas.
- El protocolo 2 negocia eventos fiables de recursos con temas registrados y cuotas por sesión.
- El puerto prueba una consulta Lua de cliente y una respuesta de servidor con el estado de la baliza.
- El SDK permite validar el Lua de cliente con `vimp-resource check-client`.
- Cliente y dedicado pueden encolar comandos locales de recursos. Los exports permiten
  pedir un valor a una dependencia y recibir la respuesta en otro tick.
- El dedicado admite persistencia asíncrona de valores por recurso mediante SQLite.
- El launcher conserva favoritos y conexiones recientes en el perfil local de Windows.

## 0.1.10 Alpha — 13 de diciembre de 2026

- Lua emite eventos individuales de entrada y salida con el identificador y el nombre de cada sesión.
- Los recursos Lua envían mensajes tipados a dependencias directas de su manifiesto.
- En el puerto, la baliza indica al recurso del muelle cuándo levantar o bajar el marcador de atraque.
- El launcher de Windows filtra los servidores descargados por nombre o dirección, con o sin tildes.
- El launcher conserva la selección al filtrar y volver a consultar las entradas que siguen visibles.

## 0.1.9 Alpha — 13 de diciembre de 2026

- Los recursos Lua pueden reaccionar a cambios en las sesiones y consultar la lista de jugadores conectados.
- Los mensajes Lua aparecen en la consola del dedicado con el nombre del recurso y una cuota por VM.
- La baliza del puerto se activa al llegar el primer visitante y vuelve a su posición inicial cuando la sala queda vacía.
- La prueba de carga local permite elegir cantidad de clientes, jugadores en movimiento y separación de arranque.
- Los perfiles del servidor pueden configurar cada recurso Lua con números, valores lógicos y texto.
- Los recursos pueden programar y cancelar temporizadores. El puerto usa uno para retrasar el arranque de la baliza.

## 0.1.8 Alpha — 13 de diciembre de 2026

- Configuración `startResources` para seleccionar paquetes Lua y cargar sus dependencias en orden.
- Escenario original de puerto con dos recursos en el mundo simulado.
- Acceso directo `Start-Puerto.cmd` en el ZIP de Windows y guía de arranque en Ubuntu.
- Sitio público, galería oficial de GTA VI y comunidad en GitHub Discussions.

## 0.1.7 Alpha — 13 de diciembre de 2026

- Los clientes compatibles reciben cambios de mundo en el siguiente ciclo y una copia completa
  cada 500 ms aproximadamente mientras el mundo permanece quieto.
- El servidor valida y codifica cada fragmento una sola vez por ciclo de envío.
- La interpolación retoma el movimiento en una ventana de hasta 150 ms tras una pausa.
- Los clientes anteriores conservan la cadencia de sincronización y el protocolo 2.

## 0.1.6 Alpha — 6 de diciembre de 2026

- La replicación negociada admite hasta 64 entidades por estado del mundo en fragmentos acotados.
- El cliente publica el estado solo cuando lo ha recibido completo. El formato anterior sigue
  disponible para clientes existentes.
- El dedicado, el supervisor del panel y el SDK aceptan configurar la capacidad del mundo.
- Linux ejecuta las pruebas nativas también con AddressSanitizer y UndefinedBehaviorSanitizer.

## 0.1.5 Alpha — 6 de diciembre de 2026

- El panel incorpora búsqueda, visibilidad de las entradas, edición, renovación de tokens y actividad de operadores.
- Un proceso dedicado local puede iniciarse, detenerse y reiniciarse desde el panel con estado, logs,
  invitaciones y publicación opcional en el directorio.
- El escenario de demostración se separa del arranque del servidor y se puede elegir un mundo vacío.
- La CI empaqueta y prueba una distribución binaria para Ubuntu 24.04 x64.

## 0.1.4 Alpha — 6 de diciembre de 2026

- Un servidor puede exigir una invitación asignada a un jugador antes de conceder una sesión.
- Las invitaciones caducan, se consumen al validar el acceso y están vinculadas al arranque del servidor.
- El launcher y el cliente de consola permiten conectarse a un servidor protegido.

## 0.1.3 Alpha — 6 de diciembre de 2026

- Panel web para registrar, consultar y retirar servidores del directorio.
- Autenticación de operadores con sesiones revocables y separación entre el acceso al panel
  y los tokens de presencia.

## 0.1.2 Alpha — 6 de diciembre de 2026

- El directorio registra y muestra servidores con anuncios de presencia vigentes.
- El servidor dedicado puede guardar su estado y un agente lo anuncia al directorio.
- El launcher consulta servidores activos y usa la entrada seleccionada para conectarse.

## 0.1.1 Alpha — 6 de diciembre de 2026

- El launcher nativo de Windows abre el cliente incluido con una dirección y un puerto.
- La ventana valida los campos, permite elegir modo y vuelve a habilitar la conexión al cerrar el cliente.

## 0.1.0 Alpha — 6 de diciembre de 2026

- `--interactive walk` y `--interactive drive` habilitan control de consola con
  cambio de rumbo, parada y salida sin reiniciar la sesión.
- La prueba de procesos comprueba cambios de rumbo del vehículo y su posición
  detenida en el cliente conductor y en el observador.
- Se añade una prueba de carga de 16 sesiones representadas por procesos independientes,
  con ocho personajes movidos por clientes.

## 0.0.9 Alpha — 6 de diciembre de 2026

- `vimp-resource init` genera un recurso Lua con un manifiesto y un script de ejemplo.
- `vimp-resource check` prueba la carga y diez ticks con el cargador del servidor.
- El paquete incluye el esquema JSON del manifiesto y la documentación del SDK.

## 0.0.8 Alpha — 6 de diciembre de 2026

- `--resources` carga paquetes Lua con manifiestos JSON y dependencias.
- El cargador inicia las dependencias primero y revierte el arranque si un recurso falla.
- Un fallo durante la ejecución desactiva ese recurso y sus dependientes. Los demás
  conservan sus scripts y sus objetos.

## 0.0.7 Alpha — 6 de diciembre de 2026

- Lua y sol2 ejecutan scripts de servidor con `on_start` y `on_tick`.
- Los scripts pueden crear, modificar y eliminar sus propios objetos simulados.
- El motor limita memoria, instrucciones y operaciones. Si un script falla, se libera su estado.

## 0.0.6 Alpha — 6 de diciembre de 2026

- Se replican los tipos de objetos, jugadores y vehículos junto a la posición del mundo.
- `--drive` toma el control exclusivo del vehículo de prueba. Tras la desconexión permanece
  en el mapa y su posición pasa al siguiente conductor.
- Los archivos de código propio llevan tres comentarios `ROCLIC` verificados por CI.

## 0.0.5 Alpha — 6 de diciembre de 2026

- Un búfer de 32 muestras interpola las posiciones remotas con un retardo de 150 ms.
- `--move` dirige a un personaje simulado. El servidor asigna la entidad, procesa las
  entradas con su reloj y confirma la posición. El cliente reconcilia su predicción.
- La capacidad de movimiento amplía el protocolo 2 y se negocia al conectar.

## 0.0.4 Alpha — 6 de diciembre de 2026

- El mundo simulado usa EnTT 4.0.0 para almacenar componentes y gestionar altas y bajas.
- El identificador de una entidad cambia al reutilizar su ranura y una referencia antigua
  no puede actualizar ni eliminar la entidad nueva.
- Una segunda entidad entra y sale del mundo de ejemplo. Los clientes reflejan esos cambios
  al recibir el siguiente snapshot completo.

## 0.0.3 Alpha — 6 de diciembre de 2026

- El servidor publica el estado completo del adaptador simulado, con hasta 11 entidades por
  mensaje. La consola del cliente muestra la posición de la entidad que se mueve en el servidor.
- La negociación opcional incorpora POSITION_SNAPSHOT al protocolo 2 y mantiene interoperabilidad con 0.0.2.
- Se valida el tamaño, la sesión, los IDs y el rango de coordenadas. Las secuencias permiten
  ignorar duplicados y recuperar el estado con el siguiente mensaje tras una pérdida.
- `snapshotRateHz` limita la cadencia a 10 Hz por defecto y 20 Hz como máximo.

## 0.0.2 Alpha — 6 de diciembre de 2026

- Protocolo binario 2 con capacidades opcionales y requeridas. Heartbeat/RTT y desconexión
  reconocida son las dos capacidades implementadas; requisitos incompatibles se rechazan.
- Reconexión de un cliente cerrado o fallido con conexión y sesión nuevas; métricas y errores
  se reinician y no se restaura la identidad anterior.
- Ventana fija de 64 PING para reconocer respuestas retrasadas o reordenadas una sola vez.
  Los duplicados, muestras caducadas y respuestas no solicitadas se ignoran.
- Códigos de error de aplicación conservados por el cliente y propagados en el cierre GNS.
- Pruebas con retraso de red, pérdida total, reconexión y negociación; 43 casos locales y
  una prueba con servidor y dos clientes en procesos separados.
- Versión de ejecutables y prueba CLI obtenida de `VERSION.txt`.

Cliente y servidor 0.0.1 deben actualizarse juntos para usar el protocolo 2.

## 0.0.1 Alpha — 6 de diciembre de 2026

- Núcleo C++23, configuración JSON validada, CMake/vcpkg y logging con spdlog.
- Servidor dedicado y cliente de consola con GameNetworkingSockets.
- Protocolo 1, sesiones, heartbeat, timeout, cuotas y cierre ordenado.
- Interfaz de adaptador de videojuego y adaptador simulado independiente.
- 32 casos locales y prueba de procesos; documentación y CI de Windows/Linux.
- Ajuste de la prueba de reinicio para la liberación asíncrona del socket UDP de GNS.
