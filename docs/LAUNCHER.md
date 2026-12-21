# Launcher de Windows

El paquete Windows x64 incluye `bin/vimp-launcher.exe`. Inicia un servidor
o consigue la dirección IPv4 y el puerto de uno activo. Abre el launcher,
introduce los datos y tu nombre, elige el modo y pulsa **Conectar**. Para descubrir
servidores, introduce la URL de un [directorio](DIRECTORY.md), pulsa **Consultar** y
selecciona un servidor activo. El launcher rellena su dirección y su puerto.

**Buscar por nombre, dirección o puerto** filtra la última lista descargada por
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
**Conducir** solicita un vehículo disponible al conectar. El cliente se abre en una consola
con los controles descritos en la [partida de prueba](ALPHA.md).
Con los binarios de `main`, en **Caminar** o **Conducir** puedes pulsar **E** para
sentarte al volante, **P** para viajar como pasajero y **F** para salir del coche.
[Prueba con dos clientes](ADAPTER.md#flota-de-prueba-y-recuperación).

El launcher busca `vimp-client.exe` junto a su propio ejecutable. Conserva ambos
archivos en la carpeta `bin`. Puedes cerrar el launcher mientras el cliente
está abierto. Si el cliente se cierra, el botón permite abrir una nueva sesión.

La prueba de Windows abre la ventana, comprueba que el puerto cero se rechaza,
filtra un directorio real, verifica la selección al volver a consultarlo y conecta mediante el
cliente incluido. Comprueba también que el botón vuelve a habilitarse al terminar
el servidor de prueba y recupera favoritos e historial al volver a abrir el launcher.

Si el servidor es privado, pega el código recibido en **Código de invitación** y
escribe el nombre exacto para el que se emitió. El campo se borra al abrir el cliente.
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
