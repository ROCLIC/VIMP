# Launcher de Windows

## Interfaz en desarrollo

La rama de desarrollo incluye la nueva interfaz. La descarga pública 0.1.11 conserva su presentación original. La navegación se organiza en cinco vistas.

- **Inicio** abre la partida temporal de Roleplay con Luna en el paquete con runtime. En la compilación de desarrollo abre el buscador. Las tarjetas Favoritos y Recientes muestran los recuentos del perfil local también en su nombre accesible. Un fallo de guardado conserva el último recuento confirmado. También permite ir a Favoritos, Recientes, conexión directa y la guía para crear servidores.
- **Servidores** reúne el directorio, los filtros y el destino manual. Busca también etiquetas con #. Sugerir destino selecciona entre los resultados en línea con plazas libres el de mayor número de jugadores. Los empates se resuelven en orden de lista. Revisa IP y puerto y pulsa Conectar. Una entrada guardada no certifica disponibilidad.
- **Cuenta** muestra el directorio elegido, el acceso con contraseña, el alta mediante código y los perfiles por comunidad. Al salir de la vista se vacían la contraseña y el código. El avatar de iniciales deriva del nombre de cuenta.
- **Ajustes** comprueba la presencia de archivos, muestra la ruta y abre las guías, novedades, descargas y registro. El diagnóstico de presencia no sustituye la comprobación de integridad del instalador. El botón de operador abre el panel local predeterminado si la URL elegida es http://127.0.0.1:30201. El operador debe haber iniciado el servicio con el panel habilitado. Para otro origen HTTPS canónico con nombre DNS o IPv4, copia la dirección de panel mostrada. El operador se autentica en el navegador. La sesión del jugador permanece en el launcher.
- **Consola** se abre y se cierra con F8. Admite ayuda, estado, ping, listas, cuenta y limpiar. El comando cuenta exige sesión. Los mensajes se mantienen en memoria, con un límite de tamaño. La entrada de comandos no se copia al registro. La consola no ejecuta programas ni órdenes del sistema.

En Servidores, F3 enfoca el buscador y selecciona el texto para reemplazarlo. Esc en el buscador borra solo ese texto. Se conservan la dirección y el puerto manuales.

En la ficha de un servidor en línea se muestran la ocupación y las plazas libres anunciadas. Si falta el aforo, aparece «Capacidad desconocida». Si el servidor deja de anunciarse, se oculta la ocupación anterior. «Sugerir destino» solo está disponible cuando algún resultado visible anuncia plazas libres. El número de plazas puede cambiar antes de conectar.

Usa Tab y Mayús+Tab para recorrer cada vista. La barra superior también es accesible con teclado. El indicador de ping se alimenta de las muestras del cliente. Abrir un proceso no confirma que el servidor haya aceptado una conexión.

## Sesión del cliente en desarrollo

El pie de la ventana muestra la última fase comunicada por el cliente de Windows. Iniciando indica que se abrió el proceso. Conectando y Negociando preceden a Sesión activa, que corresponde al estado Active del cliente. Algunas transiciones pueden completarse entre dos lecturas. El valor de ping se mantiene separado. El estado y el ping se restablecen al terminar el proceso.

En **Ajustes**, elige entre cero y cinco reintentos para las próximas conexiones públicas por consola. La rama de desarrollo conserva el valor de cero a cinco en el campo opcional publicRetries de launcher-servers.json. Los perfiles antiguos o con un valor no válido empiezan con los reintentos desactivados. Si falla la escritura, vuelve el último valor confirmado. Una versión anterior puede descartar esta preferencia al guardar. Los otros cuatro selectores conservan su formato. Se utiliza la [recuperación del protocolo](PROTOCOL.md). El servidor debe aceptar la capacidad correspondiente. Una pérdida recuperable tras la conexión puede reintentarse. Una invitación manual o de cuenta nunca se reutiliza desde este selector.

**Desconectar** solicita al cliente que cierre su sesión. Durante una prueba de Roleplay se cierra además el entorno supervisado. Para clientes antiguos que solo envían el ping, sal desde el propio cliente. El control no envía comandos de administración al servidor.

## Instalador de prueba de la interfaz

El instalador de prueba VIMP-Preview-Setup.exe se genera para una compilación concreta, como f6d5885 o 51f9ad2. Comprueba su suma con VIMP-Preview-Setup-SHA256.txt. Guarda el asistente en una carpeta local privada con permisos de escritura. La cabecera debe indicar **VISTA PREVIA** y la revisión que vas a instalar. No tiene firma de producción.

Al pulsar **Instalar**, crea una carpeta y un acceso para esa revisión, por ejemplo VIMP-preview-f6d5885 y VIMP Preview f6d5885.lnk, junto al asistente, incluso al abrirlo sin argumentos. Usa **Abrir VIMP** para verificar y abrir la aplicación. Cierra VIMP y vuelve a ejecutar el asistente desde la misma carpeta para reparar o desinstalar. La Alpha pública conserva sus archivos y su acceso. El perfil de Windows sigue compartiendo las preferencias del launcher. No ejecutes ambas versiones a la vez.

## Instalar en Windows x64

1. Desde [Descargas](https://vimp-roclic.pages.dev/descargas/), elige VIMP-Preview-Setup.exe y comprueba su suma en el verificador. Si difiere o el antivirus lo bloquea, no lo ejecutes. Esta vista previa carece de firma de producción.
2. Para la vista previa, sigue los pasos de la sección anterior. Para el ZIP portátil, sigue la sección siguiente. Conserva una copia de tus datos antes de reparar.
3. Si usas una instalación antigua, conserva sus archivos y cualquier carpeta Anterior-… por separado. El instalador original fue retirado. Evita mezclar archivos de distintas revisiones.

En la rama de desarrollo, **Ajustes → Revisar instalación** distingue un cliente ausente, vacío o detectado y muestra tamaños en KiB. El servidor, la herramienta de recursos y updates.json son opcionales para la conexión básica. El tamaño no valida la firma. **Descargas y reparación** abre la página oficial.

## Primera partida en la Alpha 0.1.11

Descarga el [ZIP de Windows x64](https://vimp-roclic.pages.dev/descargas/), comprueba su suma SHA-256 y extrae la carpeta completa en un directorio local de confianza. Abre **bin/vimp-launcher.exe**, mantén **Observar** y pulsa **Probar Roleplay** antes de iniciar sesión. El ZIP incluye el intérprete y el anfitrión compilado. La ventana necesita .NET Framework 4.8 y [WebView2 Runtime de Microsoft](https://developer.microsoft.com/microsoft-edge/webview2/). La Alpha se distribuye sin firma de producción.

La prueba usa un servidor de una plaza en 127.0.0.1 con puerto dinámico. Crea una clave y una identidad temporales para ese servidor. Pulsa **Ver mis personajes** y selecciona la ranura 1 para consultar el perfil de Luna. Las compraventas requieren dos jugadores vinculados en un servidor compartido. El destino escrito en el launcher, los perfiles y la invitación manual quedan fuera de la prueba. Al cerrar la ventana o el launcher se retiran el cliente, el servidor y la base temporal. No uses esta sesión para guardar progreso. Un cierre forzado puede dejar archivos temporales.

Para entrar con tu cuenta inicia sesión en un directorio local vinculado. **Roleplay local** usa el servidor privado configurado por su operador. [Guía del servidor](../examples/roleplay/README.md#personajes-de-cuentas-verificadas). El intérprete incluido se reserva para la ventana. Para las herramientas de autor y el panel consulta sus requisitos.

## Conexión directa

El paquete Windows x64 incluye `bin/vimp-launcher.exe`. Inicia un servidor
o consigue la dirección IPv4 y el puerto de uno activo. Abre el launcher,
introduce los datos y tu nombre, elige el modo y pulsa **Conectar**. Para descubrir
servidores, introduce la URL de un [directorio](DIRECTORY.md), pulsa **Consultar** y
selecciona un servidor activo. El launcher rellena su dirección y su puerto.

El launcher rechaza listas ambiguas con claves JSON repetidas, direcciones duplicadas, identificadores repetidos o nombres con controles de dirección de texto. Si el directorio publica identificadores, deben respetar el formato del servicio. Se mantienen las listas antiguas sin identificador. Se excluyen la dirección sin especificar y las IPv4 de multidifusión. Estas comprobaciones de formato no acreditan la identidad del servidor UDP.

**Nombre, dirección, puerto o etiqueta** filtra la última lista descargada por
nombre, IPv4 o puerto. La búsqueda admite mayúsculas y tildes. Borra el filtro para
volver a ver todas las entradas. Si el servidor seleccionado sigue visible al cambiar
el filtro o al consultar el directorio de nuevo, el launcher conserva la selección.
Los campos de conexión directa siguen disponibles.

En la rama principal, cambia la lista entre **Directorio**, **Favoritos** y **Recientes**.
Tras elegir un servidor o introducir su dirección y puerto, pulsa **Guardar o quitar favorito**
para guardarlo o quitarlo. **Recientes** recoge las últimas direcciones para las que
el launcher abrió el cliente. Cada lista conserva hasta 20 direcciones.

Los favoritos y el historial se guardan por usuario en
`%LOCALAPPDATA%\VIMP\launcher-servers.json`. El archivo guarda dirección y puerto.
El campo de invitación se utiliza solo para iniciar la conexión.

**Observar** sigue el estado del mundo. **Caminar** controla un personaje y
**Conducir** solicita un vehículo disponible al conectar. En la rama de desarrollo, Observar se inicia en segundo plano sin ventana de consola. Caminar y Conducir solicitan una consola minimizada para conservar los [controles de teclado](ALPHA.md). Ábrela desde la barra de tareas para mover al personaje.
Con los binarios de `main`, en **Caminar** o **Conducir** puedes pulsar **E** para
sentarte al volante, **P** para viajar como pasajero y **F** para salir del coche.
[Prueba con dos clientes](ADAPTER.md#flota-de-prueba-y-recuperación).

El launcher busca `vimp-client.exe` junto a su propio ejecutable. Conserva ambos
archivos en la carpeta `bin`. Al cerrar el launcher en Observar se solicita la desconexión y se espera la salida del cliente. Los modos interactivos pueden seguir abiertos en su propia consola. Si el cliente se cierra, el botón permite abrir una nueva sesión.

La prueba de Windows abre la ventana, comprueba que el puerto cero se rechaza,
filtra un directorio real, verifica la selección al volver a consultarlo y conecta mediante el
cliente incluido. Comprueba también que el botón vuelve a habilitarse al terminar
el servidor de prueba y recupera favoritos e historial al volver a abrir el launcher.

Para un servidor privado selecciona primero el destino y escribe el nombre exacto del jugador.
Después pega el código en **Invitación para servidor privado**. El launcher lo vacía al cambiar
la dirección, el puerto o el jugador y al iniciar el cliente. Si cambias de servidor, usa su propia invitación.
Consulta [Invitaciones de acceso](INVITATIONS.md) para emitir un código.

## Búsqueda y tiempo de respuesta

Combina fragmentos con un signo más rodeado de espacios, por ejemplo `30120 + elite`. El orden de los fragmentos no importa. Durante la consulta el launcher comprueba el resultado cada 16 ms y al terminar vuelve al intervalo de 200 ms.

[Mediciones locales](validation/launcher-s19.json) de `python tests/launcher_profile.py anterior.exe nuevo.exe` en Windows. Cinco pares en el orden indicado, perfiles temporales, ventana oculta y catálogo HTTP local de 500 servidores. Cada ejecución comprobó 60 filtros. El tiempo de arranque llega hasta el primer control que responde y el de consulta incluye sondeo del observador cada 25 ms. El consumo es memoria residente al terminar los filtros. Estos tiempos no incluyen el renderizado visible ni la latencia de Internet.

## Cuentas de jugador

En el host de confianza ejecuta `python services/directory_server.py --database directory.sqlite player visitante` y proporciona la contraseña en las dos solicitudes ocultas. El identificador empieza con una letra minúscula y admite letras minúsculas, números, guiones y guiones bajos hasta 32 caracteres. La contraseña tiene de 12 a 128 caracteres. Volver a establecerla revoca las sesiones de la cuenta.

En el launcher comprueba el origen del directorio antes de usar la cuenta. Solo se permite HTTP sin TLS en 127.0.0.1. Introduce los datos y pulsa **Iniciar sesión**. Al confirmar la sesión el launcher bloquea el origen. **Cerrar sesión** revoca el token en el directorio. Si se pierde la conexión al salir, la sesión remota caduca al cumplirse una hora desde el acceso. Los tokens se mantienen en memoria. Las cuentas de jugador están separadas de los operadores y de las invitaciones al dedicado. Se mantiene la conexión como invitado.

Tras verificar la cuenta, escribe un nombre de jugador y selecciona un modo. Pulsa **Guardar perfil** para conservarlos. Al guardar de nuevo el mismo nombre se actualiza su modo. **Mis perfiles** permite recuperar hasta doce nombres de esa cuenta. Cambiar de perfil vacía el código de invitación. Los favoritos y el historial siguen siendo locales de Windows.

En el directorio, **Ocupación** permite exigir plazas libres, jugadores presentes o ambas condiciones a la vez. Se combina con la búsqueda. Las entradas sin capacidad conocida se excluyen de estos filtros. Las vistas locales de favoritos y recientes conservan sus direcciones aunque no tengan datos de ocupación.

## Conexión rápida

Elige el servidor o escribe su dirección y puerto. **Fijar destino** guarda ese par en la configuración de Windows. **Conexión rápida** lo recupera y abre el cliente con el nombre y modo elegidos. Si el destino cambia y hay una invitación escrita, el launcher la descarta y espera a que compruebes el nuevo destino. Puedes seguir usando **Conectar** para la dirección actual.

## Presencia y latencia

Al consultar el directorio se muestra el estado y la ocupación conocida. La vista vuelve a consultar el mismo origen cada 15 segundos. Una dirección que desaparece se muestra una consulta como **Sin conexión** si queda espacio en el catálogo. También puede deberse a que el operador retiró el anuncio.

**Ping** indica la última medición de ida y vuelta de la sesión de juego abierta desde el launcher. El cliente de Windows comparte el dato en memoria local, en décimas de milisegundo. Antes de recibir la medición y al salir se muestra **Ping sin muestra**. Este indicador es informativo.

## Idioma y categoría

En el directorio usa `python services/directory_server.py --database directory.sqlite language local es` y `python services/directory_server.py --database directory.sqlite category local rp` con el identificador registrado. Los idiomas admitidos son es, en, pt, fr y de. Las categorías son rp, racing y sandbox. [La interfaz](validation/launcher-S19-19.png) combina idioma de la comunidad, categoría, ocupación y texto. Los anuncios sin metadatos siguen visibles al elegir todos.

## Canal de actualización para Windows x64

El actualizador exige números de serie enteros sin signo en state.json. Si existe una versión anterior, debe ser menor que la activa. El máximo registrado nunca puede ser menor que la activa. Ante valores inválidos, la verificación y la actualización devuelven el código 8 sin descargar ni reescribir el estado. Conserva el archivo para diagnóstico. Evita modificar manualmente el máximo registrado.

Para ensayar la custodia de una clave sin guardarla en texto plano, usa la [guía del firmador con DPAPI](PRODUCTION_OPERATIONS.md#custodiar-una-clave-de-prueba-en-windows). Los modos `--init-protected`, `--sign-protected` y `--verify` comparten el formato de actualización del launcher. Sigue disponible el método de semilla privada para los flujos existentes.

El binario instalado actúa como punto de entrada estable. Por defecto no consulta ningún canal. Para operar uno, compila el objetivo `vimp-release` y usa `vimp-release 1 bin semilla.bin canal-1` en un entorno de publicación privado. La semilla Ed25519 de 32 bytes aleatorios debe estar protegida y fuera del proyecto y del directorio servido. Usa un número de serie creciente, una carpeta nueva y binarios estáticos de confianza. El comando copia los dos ejecutables y produce una clave pública y un manifiesto firmado.

Distribuye `update.pub` por un medio de confianza junto al launcher original. Sirve en la raíz HTTPS los dos ejecutables y `release.vimp` con soporte de Range. Publica el manifiesto al final. En una instalación privada escribible añade `updates.json` junto al launcher con `{"automatic":true,"origin":"https://updates.example.org"}` y sustituye el origen de ejemplo. Se admite HTTP solo en 127.0.0.1 para pruebas. No hay redirecciones ni descarga de claves. Con `automatic` en falso sigue disponible la versión activada sin consultar la red. Conserva la carpeta base y protege sus permisos.

Cada inicio con política habilitada consulta el manifiesto antes de abrir la interfaz. El formato usa 64 bytes de firma Ed25519 sobre el prefijo ASCII `VIMP-win64-v1` seguido de LF y el JSON UTF-8 del número de serie y los dos ficheros con tamaño y SHA-256. El máximo son 4096 bytes de manifiesto y 128 MiB por archivo. Solo se aceptan los dos nombres locales predeterminados. Se reutilizan archivos coincidentes y se reanuda un parcial de la misma huella con respuesta 206 y Content-Range exactos. Los parciales se consumen al promoverse. Los directorios de versiones anteriores se conservan y ocupan espacio adicional en disco.

VIMP prueba el cliente con `--version` y crea la ventana del launcher sin mostrarla. Tras aprobar ambos ensayos cambia atómicamente el estado en `.vimp-updates/state.json`. Una candidata fallida deja intacta la selección previa. Si se daña la activa se comprueba la anterior y se conserva la serie máxima aceptada. Para reparar por el canal publica una serie superior. La instalación base permanece como última recuperación local y su custodia corresponde al instalador. La prueba de arranque no detecta fallos tardíos de una sesión.

Ejecuta el launcher original con `--update-only` para aplicar la política sin abrir la interfaz, o con `--verify-only` para verificar la versión activa sin red. Los códigos son 0 éxito, 2 sin política o sin versión verificable, 3 manifiesto local inválido o reversión, 31 cliente ausente o modificado, 32 launcher ausente o modificado, 4 firma, 5 transferencia, 6 integridad, 7 arranque y 8 configuración, serie o almacenamiento. La prueba `vimp-launcher-update` usa claves y binarios de prueba en una carpeta temporal y no configura un canal de producción.

## Preferencias y accesibilidad

Si el guardado falla, cierra cualquier programa que bloquee el archivo y vuelve a intentar el cambio. El launcher crea un temporal exclusivo en la misma carpeta, comprueba la escritura y reemplaza el archivo definitivo con ese temporal solo tras vaciar los búferes. Si ya existe un temporal del mismo nombre, prueba otro nombre hasta un máximo de 32 intentos. Los temporales anteriores se conservan y no se cargan automáticamente.

Los desplegables de modo, ocupación, idioma y categoría se guardan con los destinos locales en `launcher-servers.json` bajo LOCALAPPDATA/VIMP. Las instalaciones anteriores parten de los primeros valores. No se persisten claves, invitaciones ni contraseñas en ese archivo. Usa Tab y Mayús+Tab para desplazarte, flechas para seleccionar y Espacio para activar un botón con foco. Las etiquetas explícitas se publican a Windows UI Automation. Los diagnósticos del canal distinguen fallos de firma, descarga, integridad y arranque.

Introduce primero la URL del directorio y el nombre de cuenta. Al editar esos campos VIMP vacía la contraseña para evitar que se envíe a otro servicio o con otra identidad.

## Entrar con cuenta local

En una instalación de desarrollo de Windows, inicia el [dedicado privado y el directorio de cuentas](../examples/roleplay/README.md#personajes-de-cuentas-verificadas) en el mismo equipo. En el launcher sigue estos pasos.

1. Escribe la URL del directorio con la IP 127.0.0.1 e inicia sesión.
2. En **Conexión**, escribe 127.0.0.1 y el puerto UDP del dedicado. Deja la invitación manual vacía.
3. Pulsa **Entrar con cuenta local**. El directorio valida el vínculo del jugador. VIMP abre el cliente con el nombre de cuenta y conserva el alias del perfil para las conexiones manuales.

La solicitud usa una invitación de un solo uso que vence a los 30 segundos. Cambiar de destino durante la solicitud, escribir un código o cerrar la sesión cancela la apertura. Si falla, comprueba la configuración del servidor y solicita otra invitación. El botón no reintenta como invitado. El acceso remoto sigue usando la ruta manual. La comprobación del puerto depende del estado local protegido por el operador.

## Alta y recuperación de cuenta

El alta es por invitación del administrador del directorio. Para recuperar la cuenta, el administrador debe verificar por un canal de confianza que la solicitud procede del titular antes de emitir el código. El código de la cuenta es distinto de la invitación a un servidor.

1. Comprueba el directorio de la comunidad y escribe tu cuenta. El identificador empieza por una letra minúscula y admite hasta 32 letras minúsculas, números, guiones o guiones bajos.
2. Escribe la nueva contraseña de 12 a 128 caracteres. Pega el código en **Código de alta o recuperación** y elige **Aplicar código**.
3. Inicia sesión con tu contraseña. El código caduca a los diez minutos. Emitir otro reemplaza el anterior. La recuperación conserva los perfiles y cierra las sesiones anteriores del directorio.

**Región** filtra los servidores del directorio por código de dos letras, por ejemplo CO o ES. Puedes combinarlo con búsqueda, ocupación, idioma y categoría. Borra el código para incluir las entradas sin región. Se mantiene fuera de las preferencias guardadas y se ignora en favoritos e historial.

## Validar una vista previa antes de distribuirla

En Windows x64 con WebView2, .NET Framework y el entorno de pruebas del proyecto, usa una carpeta de salida nueva y el ZIP de una vista previa registrada en `scripts/build_setup.py`.

~~~powershell
python -B scripts/build_setup.py --validate-preview $zip build/preview-verificada
~~~

El proceso comprueba la huella del ZIP, el manifiesto y los archivos de Roleplay. Trabaja sobre una copia temporal del mismo ZIP. Ejecuta `portable_launcher.py` y `setup_windows.py --preview` en escritorios aislados. Solo al terminar ambas pruebas mueve el asistente y su suma al destino. Si falla una prueba, revisa la salida y conserva la descarga vigente. El modo anterior `--preview` sigue disponible para compilar sin ejecutar las dos baterías. La validación local no firma ni publica el archivo.
