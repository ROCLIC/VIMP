# Directorio de servidores

El directorio guarda los servidores enrolados en SQLite. Publica la dirección y el puerto
anunciados, el nombre visible y el último recuento de jugadores. Incluye el servicio y un
agente de presencia en `services/`. Ambos se ejecutan con Python 3.10 o posterior.

En la rama de desarrollo puedes supervisar el proceso, probar si admite escrituras y recuperar el directorio sin sobrescribir la instalación original. Consulta la [guía de recuperación](DIRECTORY_RECOVERY.md).


## Consultar desde el portal

En la rama de desarrollo, puedes autorizar a una sola web HTTPS para consultar el catálogo público. Indica el origen de la web que se abre en el navegador. La dirección del servicio se introduce después en el [buscador de servidores de VIMP](https://vimp-roclic.pages.dev/servidores/).

```powershell
python services/directory_server.py --database directory.sqlite serve --host 0.0.0.0 --port 30201 --tls-cert directorio.crt --tls-key directorio.key --catalog-origin https://vimp-roclic.pages.dev
```

Este ejemplo escucha en todas las interfaces IPv4. Úsalo solo con un certificado válido, reglas de red y nombres de host ya configurados. Si terminas HTTPS en un proxy local, conserva el servicio en la dirección de bucle local y publica únicamente la ruta de lectura necesaria. Introduce en el portal tu URL HTTPS completa terminada en `/v1/servers`, sin consultas, redirecciones ni credenciales.

El permiso CORS está desactivado de forma predeterminada. Solo se añade a respuestas correctas de `GET /v1/servers` con un único encabezado `Origin` coincidente. La opción acepta un nombre de host ASCII en minúsculas o IPv4 y un puerto opcional. Rechaza comodines, usuarios, rutas y parámetros. El portal omite cookies y no recibe permisos de lectura del panel, cuentas, moderación, estado ni servidores privados. Las herramientas fuera de un navegador pueden seguir consultando el listado público. Los servidores privados requieren su propia política de acceso.


## Prueba local

Abre una terminal PowerShell desde la raíz del paquete y arranca el directorio.

```powershell
python .\services\directory_server.py --database .\directory.sqlite serve
```

En una segunda terminal, inicia el servidor con un archivo local de estado.

```powershell
.\bin\vimp-server.exe --config .\configs\server.json --status-file .\server-status.json
```

En una tercera terminal, enrola ese servidor y pasa su token privado al agente.

```powershell
$env:VIMP_DIRECTORY_TOKEN = python .\services\directory_server.py --database .\directory.sqlite enroll local "VIMP Local" 127.0.0.1 30120
python .\services\presence_agent.py --directory http://127.0.0.1:30201 --status-file .\server-status.json
```

Abre el launcher, pulsa **Consultar**, selecciona **VIMP Local** y conecta. El mismo
listado está disponible en `GET /v1/servers`. Para revisar todas las entradas, ejecuta
`directory_server.py --database <ruta> list`. Para retirar una entrada y revocar
su token, ejecuta `directory_server.py --database <ruta> remove <id>`.

En Linux usa los mismos scripts de Python con rutas de tu entorno y `./bin/vimp-server`.

## Presencia y acceso remoto

El agente envía el estado cada diez segundos y el directorio retira la entrada pública
40 segundos después del último anuncio. Si recibe el estado de cierre, la retira de
inmediato. Un archivo de estado con más de 20 segundos se considera antiguo.
El dedicado reintenta el reemplazo del estado final durante un máximo de 300 ms
si el sistema informa un bloqueo o un error de acceso. Esto permite que una lectura
breve del archivo en Windows termine antes de publicar el cierre.

El directorio acepta HTTP local por defecto y HTTPS para conexiones remotas. Para enlazar
en una IPv4 no local, indica `serve --host <IPv4> --tls-cert <certificado.pem> --tls-key <clave.pem>`.
El launcher y el agente verifican el certificado remoto. La IPv4 que se enrola debe ser
alcanzable desde los clientes que usarán el listado.

El token autoriza la presencia de un único servidor. Guárdalo junto a ese agente y protege
la base de datos y el directorio del archivo de estado con permisos del sistema operativo.
La conexión directa al servidor conserva el mismo protocolo de juego.

## Metadatos públicos

Programación de la ficha desde el panel de la rama de desarrollo. Al registrar o editar un servidor con el permiso `directory`, el operador puede especificar región, idioma, categoría, etiquetas y visibilidad. La capacidad disponible se obtiene del dedicado. Si desmarcas la visibilidad, la entrada queda fuera de la lista pública desde la primera transacción. Ocultar un destino no sustituye las invitaciones para el acceso privado.

Si cambias el host o el puerto, el directorio retira la presencia anterior y renueva el token en la misma transacción. Guarda el nuevo token que devuelve `POST /v1/admin/edit` (HTTP 200), reemplázalo en el agente y reinicia el agente. La ficha necesita un nuevo latido para volver a aparecer. Si pierdes el token, rótalo desde el panel. Editar solo metadatos conserva el token del agente (HTTP 204). El latido acredita la posesión del token. La accesibilidad del destino desde Internet requiere otra comprobación.

Las operaciones POST /v1/admin/enroll y POST /v1/admin/edit aceptan un objeto catalog opcional. Incluye las cuatro claves, por ejemplo {"region":"CO","language":"es","category":"rp","tags":["puerto","urbano"]}. Una cadena vacía o una lista vacía retira el valor del campo. El alta acepta también listed de tipo booleano, con valor predeterminado true para clientes anteriores. Si se omite catalog al editar, los valores previos se conservan. Se aplican las mismas reglas de permisos y CSRF del panel. Un catálogo inválido revierte toda la edición. Los cambios por CLI de idioma, categoría o región y etiquetas ahora incrementan revision. Si la revisión no coincide, vuelve a consultar el registro antes de editar o rotar el token.

Tras `python services/directory_server.py --database directory.sqlite` usa las operaciones `category local rp`, `language local es` o `metadata local ES costas urbano`. Se aceptan categorías rp, racing y sandbox e idiomas es, en, pt, fr y de. La región tiene dos letras mayúsculas. Se pueden asignar hasta ocho etiquetas distintas de 1 a 20 caracteres alfanuméricos ASCII en minúsculas, con guiones interiores o finales. Sin etiquetas se guarda la lista vacía. Los campos opcionales sin configurar se omiten. El servidor solo anuncia online y los contadores de plazas, sin nombres de jugadores.

## API pública v1

- `GET /v1/servers` devuelve `{"servers":[...]}` por identificador ascendente. Cada registro contiene id, name, host IPv4, port, players, capacity y online. Puede incluir category, language, region y tags. Solo se incluyen entradas públicas vigentes. Con parámetros añade total antes de paginar, offset y limit. Se admite `?q=puerto&tag=costas&region=ES&category=rp&language=es&occupancy=both&limit=20&offset=0`. La búsqueda acepta hasta 80 caracteres e intersecta palabras sin distinguir mayúsculas en id, nombre, dirección y etiquetas. occupancy admite open, populated o both. Los filtros son acumulativos. limit va de 1 a 500 y offset de 0 a 500. Cada página refleja la presencia en el momento de su consulta.
- `POST /v1/heartbeat` requiere `Authorization: Bearer <token del agente>` y objeto JSON con players entero de 0 a capacity, capacity entera de 1 a 1024 y online booleano. Devuelve 204. La dirección, la visibilidad y la identidad solo se configuran por el operador. El recuento lo declara el agente autorizado y no constituye una comprobación externa del número de jugadores.
- Usa `enroll localpriv "Privado" 127.0.0.1 30121 --private` y luego `access localpriv` para emitir una credencial de descubrimiento privada. Compártela en privado. `POST /v1/private` recibe `{}` y esa credencial como Bearer. Devuelve server con los siete campos básicos del único servidor vigente asociado. Emitir otra credencial, editar el registro o rotar el token la invalida. El anuncio oculto por sí solo no restringe el acceso de juego. Para exigir una [invitación](INVITATIONS.md) configura también la clave en el dedicado.
- Los POST requieren application/json y Content-Length de 1 a 1024 bytes. Las respuestas usan no-store. Los errores incluyen error con 400 para datos o consultas incorrectos, 401 para credenciales ausentes o sin acceso, 404 para rutas desconocidas y 503 para indisponibilidad. No incluyas tokens en URLs.

Reproduce los contratos con `python tests/directory_contract.py --services services` y las pruebas de integración `vimp-directory-smoke`, `vimp-panel-smoke` y `vimp-invite-smoke`.

## Operación y capacidad

Cada proceso admite 24 conexiones de trabajo al mismo tiempo. Mantiene hasta 4096 presupuestos de dirección y grupo. Cada minuto permite por dirección 240 lecturas, 180 POST generales y 3600 anuncios, además de los límites de autenticación. El exceso de cuota devuelve 429 y Retry-After 60. La saturación del límite de conexiones cierra la conexión entrante. Ten en cuenta los clientes que comparten una dirección de salida.

`GET /v1/health` comprueba el acceso a la base y devuelve status ok y metrics con respuestas previas, errores HTTP, excesos de cuota, saturación y aciertos y fallos de caché. Si SQLite no está disponible, responde 503 sin detalles internos. Los contadores son del proceso actual. La caché solo contiene el listado público y dura como máximo cinco segundos o hasta el próximo vencimiento. Cada lectura comprueba una generación en la misma transacción SQLite que la consulta. Los cambios publicados por otras instancias también la invalidan.

Se mantiene un proceso HTTP, una base SQLite WAL y una instantánea local. En la [medición de 500 anuncios](validation/directory-S20-20.json) la caché local redujo el p95 de lectura y el servicio completó 100 solicitudes mixtas con cuatro trabajadores sin rechazos. No se propone añadir una caché remota, cola ni réplicas para esta escala. El ensayo no mide alta disponibilidad, red de Internet, TLS, ni un máximo sostenido. Antes de cambiar de arquitectura mide por separado latencia de escritura, saturación y demanda concurrente en el despliegue real. Reproduce con `python tests/directory_capacity.py --services services`.

## Sesiones de jugador de la API v1

Estas operaciones están implementadas en [el servicio](../services/directory_server.py) y las utiliza el [launcher](LAUNCHER.md#cuentas-de-jugador). Fuera del equipo local requieren TLS. Los cuerpos son objetos JSON enviados por POST.

| Ruta | Entrada y efecto |
|---|---|
| `/v1/player/login` | name y password de la cuenta. Devuelve la sesión autenticada. |
| `/v1/player/session` | Objeto vacío y token Bearer de jugador. Consulta la sesión vigente. |
| `/v1/player/profile` | name y mode con ese token. Modifica el perfil de conexión. |
| `/v1/player/logout` | Objeto vacío con ese token. Invalida la sesión. |

Una solicitud mal formada recibe 400, una sesión inválida 401, el acceso remoto sin TLS 403 y el exceso de intentos 429. Mantén separados los tokens de jugador, de publicación y de acceso privado. La identidad de administración se gestiona en el panel.

## Player lifecycle

The local operator issues a grant to a new private file on the directory host. Resolve account ownership independently before recovery. Use a unique destination outside the repository, public files, backups and served resources. Transfer the code through a trusted private channel and remove the transient copy after delivery.

```text
python services/directory_server.py --database registry.sqlite player-grant register player_a private/signup.code
python services/directory_server.py --database registry.sqlite player-grant recover player_a private/reset.code
```

These are separate operations. Registration requires an absent account. Recovery requires an existing one. The issuer stores only the digest in SQLite, with one grant per account. Reissuing or using the local password command invalidates the old code. A failed file creation rolls back the grant. The launcher submits an exact JSON object containing `name`, `password` and `code` to `POST /v1/player/activate` over HTTPS or loopback. The shared login throttle covers activation. Consumption, verifier replacement and session revocation are atomic. A successful activation returns `{"applied":true}` without a session. Use the normal login flow. This feature has no public email delivery service.

## Dos directorios independientes

Si administras dos directorios, registra el servidor por separado en ambos y asigna al agente un token distinto para cada uno. Mantén una base de datos por instancia. En el ejemplo local deja el primer directorio en 30201 y arranca el segundo en otra terminal.

```powershell
python .\services\directory_server.py --database .\secondary.sqlite serve --port 30202
```

Conserva el primer token en `VIMP_DIRECTORY_TOKEN` y ejecuta el agente con la segunda dirección.

```powershell
$env:VIMP_SECONDARY_DIRECTORY_TOKEN = python .\services\directory_server.py --database .\secondary.sqlite enroll local "VIMP Local" 127.0.0.1 30120
python .\services\presence_agent.py --directory http://127.0.0.1:30201 --secondary-directory http://127.0.0.1:30202 --status-file .\server-status.json
```

El agente lee una muestra y hace los dos envíos en paralelo. Cada token solo se envía al destino configurado para él. Configura HTTPS para direcciones remotas. Si una publicación falla, el agente identifica el destino en el registro y vuelve a intentarlo en la siguiente ronda. `--once` y el último anuncio de cierre devuelven 1 si algún destino falla. Las entradas sin renovar caducan a los 40 segundos.

Ante una caída, selecciona el directorio disponible en el launcher o utiliza conexión directa. El juego sigue funcionando de forma independiente. Las cuentas, los perfiles y las autorizaciones se gestionan por separado. El agente publica presencia y ocupación. No replica bases de datos.
