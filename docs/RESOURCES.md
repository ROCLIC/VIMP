# Recursos Lua de VIMP

Un recurso es una carpeta con un manifiesto `resource.json` y un punto de entrada Lua.
El servidor carga las carpetas hijas de la ruta indicada con `--resources`. Para probar
el ejemplo incluido, ejecuta desde la raíz del paquete:

```powershell
.\bin\vimp-server.exe --config .\configs\server.json --resources .\examples\resources
```

```text
resources/
  orbit/
    resource.json
    main.lua
```

```json
{
  "name": "orbit",
  "script": "main.lua",
  "dependencies": []
}
```

El nombre debe coincidir con la carpeta. Empieza con una letra minúscula y admite hasta
32 caracteres ASCII, entre letras minúsculas, dígitos, guion y guion bajo. El punto de
entrada usa una base de 1 a 60 letras ASCII, dígitos, guiones o guiones bajos con extensión
`.lua`. Debe ser un archivo dentro de la carpeta del recurso. Cada manifiesto admite
hasta 4 KiB y se pueden cargar hasta ocho entradas iniciales. Con `startResources` se resuelven hasta 24 recursos en total contando dependencias. El descubrimiento automático conserva el límite de ocho carpetas. `dependencies` es opcional.

## Lua en el cliente

En la rama principal, `script` indica el punto de entrada de servidor y `clientScript`
el del cliente. El manifiesto debe declarar al menos uno. Cada ejecutable carga el archivo
de su lado y resuelve las dependencias con el mismo orden. Un recurso sin script para
ese lado no se ejecuta ahí. Los manifiestos existentes con `script` conservan su formato.

Usa `sharedScript` para constantes y funciones comunes. Cada lado que carga el recurso
ejecuta ese archivo antes de su punto de entrada, dentro de su propia VM.
Cada archivo Lua admite hasta 64 KiB.

Después de iniciar el puerto, ejecuta un cliente con los recursos locales para que su
script consulte al servidor el estado de la baliza.

```powershell
.\bin\vimp-client.exe --host 127.0.0.1 --port 30120 --name HarborGuest --resources .\examples\scenarios\harbor\resources
```

También puedes validar el lado cliente con `vimp-resource check-client`.
[SDK](SDK.md) · [Eventos de red en Lua](SCRIPTING.md#eventos-de-red).

## Elegir los recursos de un servidor

El archivo del servidor puede incluir una lista de arranque. El orden de la lista se
respeta entre recursos independientes. Cada dependencia se activa antes del recurso
que la pide, aunque la lista no la nombre. El límite es de ocho nombres iniciales y hasta 24 recursos resueltos al incluir las dependencias.

```json
{"serverName":"VIMP Harbor Roleplay","startResources":["harbor-beacon"]}
```

El campo `startResources` ausente conserva la carga de todas las carpetas en la ruta
`--resources`. Una lista vacía arranca sin paquetes. Una lista con nombres requiere
`--resources`. Se leen los manifiestos del conjunto seleccionado y de sus dependencias.

El escenario original de puerto usa el mundo simulado. El recurso `harbor-layout`
coloca tres referencias y `harbor-beacon` añade una baliza que se mueve. Desde el ZIP
de Windows, abre `Start-Puerto.cmd` y conecta el launcher a `127.0.0.1:30120` en modo
Observar o Caminar. También puedes iniciar el escenario desde PowerShell, en la carpeta
extraída del paquete:

```powershell
.\bin\vimp-server.exe --world empty --config .\examples\scenarios\harbor\server.json --resources .\examples\scenarios\harbor\resources
```

La baliza empieza a moverse al entrar el primer visitante y se estaciona cuando
el puerto queda vacío. El registro del dedicado muestra estos cambios. Edita
`examples/scenarios/harbor/server.json` antes de iniciar el servidor para ajustar el recurso.
Este perfil coloca la baliza a tres unidades de altura y espera medio segundo al entrar.

```json
{
  "serverName": "VIMP Harbor Roleplay",
  "startResources": ["harbor-beacon"],
  "resourceSettings": {
    "harbor-beacon": {"height": 3, "amplitude": 0.7, "speed": 1, "start-delay": 0.5, "announce": true}
  }
}
```

`height` fija la altura de reposo, `amplitude` cuánto sube y baja, `speed` el ritmo,
`start-delay` la espera tras el primer visitante en segundos y `announce` los mensajes del
puerto en el registro. Reinicia el dedicado para aplicar cambios. [API Lua](SCRIPTING.md).

El registro muestra la entrada y salida de cada sesión
si `announce` está activado. Al encenderse la baliza, `harbor-beacon` indica a su dependencia
`harbor-layout` que levante el marcador de atraque. El marcador baja cuando el puerto queda vacío.

En Ubuntu 24.04 x64, ejecuta estos comandos desde el paquete extraído, en dos terminales.

```bash
./bin/vimp-server --world empty --config examples/scenarios/harbor/server.json --resources examples/scenarios/harbor/resources
./bin/vimp-client --host 127.0.0.1 --port 30120 --name HarborGuest
```

## Dependencias y ciclo de vida

El cargador valida el conjunto antes de arrancar los scripts y rechaza dependencias
faltantes o circulares. Las dependencias se cargan antes de sus dependientes. Cada recurso
tiene su propia máquina virtual y accede a sus propios objetos mediante la
[API de scripting](SCRIPTING.md). La dependencia define el orden de arranque y el ciclo
de vida. Cada script conserva sus propias variables Lua.

Si falla el arranque, el servidor revierte lo que ya cargó y devuelve un error. Si falla
un recurso durante un tick, se desactivan ese recurso y sus dependientes, se liberan sus
objetos y el servidor continúa con los independientes. El cierre normal descarga los
recursos en orden inverso al de inicio.

El servidor rota los callbacks activos. Deja de empezar callbacks al alcanzar el
presupuesto aproximado de 5 ms del conjunto, aunque el último callback puede terminar
después del límite. Un recurso diferido acumula hasta 250 ms de tiempo simulado. Las
cuotas de Lua se aplican también a cada callback individual.

## Medir recursos durante una sesión

Con `--resources` activo, configura `resourceProfileIntervalMs` entre 1000 y 60000 en
el JSON del dedicado. Cada intervalo añade al registro una línea `[LUA-PROFILE]` por
recurso con el número de ticks ejecutados, el tiempo acumulado y máximo por tick,
y los bytes de memoria Lua vivos y de pico. Los contadores se acumulan desde que
arranca cada recurso. Si el watchdog detiene uno, su línea conserva el pico y muestra
`active=false` y cero bytes vivos. Los recursos independientes siguen ejecutándose.

Con `0` o al omitir el campo, el dedicado deja el cronometraje por recurso desactivado.
El registro del perfil usa el nivel `info`. [Perfil local desde el SDK](SDK.md#perfil-de-ejecución-lua).

### Descubrimiento y validación

El gestor descubre los subdirectorios directos en cada inicio sin selección.
Ignora archivos sueltos y no recorre carpetas anidadas como recursos.
Ordena los nombres, valida los manifiestos de todo el grafo antes de
ejecutar y antepone dependencias a consumidores. Un ciclo o un nodo
ausente impide iniciar el grupo. El SDK puede inspeccionar el orden con
resource_load_order sin iniciar las VM.

## Versiones de recursos

El campo opcional `"version": "1.10.0"` admite tres enteros de hasta seis cifras sin ceros iniciales. Cada carpeta ofrece una sola versión. Una dependencia simple como `lib` sigue funcionando sin versión. Con `lib@1.10.0` se exige igualdad, con `lib@>=1.9.9` se exige un mínimo y con `lib@^1.2.0` se admite desde 1.2.0 hasta antes de 2.0.0. Para `^0.2.3` el límite es 0.3.0 y para `^0.0.3` solo se acepta 0.0.3. Todas las restricciones deben cumplirse antes de iniciar Lua.

## Ciclo individual en ResourceManager

- `stop_resource(name)` detiene primero a los dependientes activos, retira objetos y descarta eventos pendientes del emisor. Devuelve falso si ya estaba detenido o el nombre no existe.
- `restart_resource(name)` usa la última copia aceptada del código y archivos en memoria. Reinicia los dependientes activos y conserva las ramas independientes. Tras una parada explícita, reactiva cada recurso en orden de dependencia.
- `reload_resource(name)` valida la carpeta y toma el nuevo código del disco. Los cambios de versión, dependencias o restricciones requieren `reload(root, selected)`. Un fallo conserva la rama previa y su código.

Durante la preparación se bloquean los envíos de red, las solicitudes de almacenamiento y los eventos hacia otras ramas. Los mensajes de diagnóstico siguen visibles. Cada instancia filtra por generación los resultados de almacenamiento. La copia de reinicio ocupa memoria del gestor además del presupuesto Lua. Estas operaciones son para el hilo de aplicación, entre ticks.

## Paquetes locales versionados

En un directorio de trabajo de confianza y con un único escritor, cada operación crea una raíz nueva. Usa una ruta hermana fuera de los recursos y de los conjuntos anteriores. Solo se copian el manifiesto, los scripts y los archivos declarados. Los recursos gestionados requieren versión.

```text
vimp-resource sign paquetes/lib privado.bin lib.pub lib.sig
vimp-resource sign paquetes/app privado.bin app.pub app.sig
vimp-resource sign nuevas/lib privado.bin nueva.pub nueva.sig
vimp-resource install - paquetes/lib grupo1 confianza.pub lib.sig
vimp-resource install grupo1 paquetes/app grupo2 confianza.pub app.sig
vimp-resource update grupo2 nuevas/lib grupo3 confianza.pub nueva.sig
vimp-resource check grupo3
vimp-resource check-client grupo3
vimp-resource uninstall grupo3 app grupo4 confianza.pub
```

El editor firma con una semilla privada Ed25519 de 32 bytes aleatorios en formato binario, guardada fuera del proyecto y de los paquetes. Los dos archivos de salida deben ser nuevos. El operador mantiene por separado una clave pública de confianza de 32 bytes, verificada de forma independiente. Cada grupo usa un único firmante. La firma de 64 bytes cubre el prefijo ASCII `VIMP-resource-v1` seguido de LF y, en orden de ruta, cada ruta y contenido con longitud decimal en bytes seguida de `:`. Incluye los bytes exactos de resource.json. El instalador conserva vimp.sig, vuelve a comprobar cada paquete previo y verifica el conjunto preparado. La carga directa de carpetas de desarrollo sigue disponible sin firmas. Protege la raíz tras instalarla, ya que la firma se comprueba al gestionar paquetes.

La herramienta compila Lua en modo texto sin ejecutar los scripts durante la instalación. Comprueba los archivos escritos y el grafo en ambos contextos antes de publicar la carpeta. Una actualización exige una versión mayor que la instalada. La desinstalación rechaza dependencias rotas. Una raíz vacía representa la retirada del último paquete. Las carpetas temporales `.vimp-stage-*` de operaciones fallidas se conservan para diagnóstico. Las raíces anteriores permiten volver a cargar el conjunto previo. El operador selecciona la raíz al arrancar o recargar. Los comandos `check` y `check-client` sí ejecutan código.

## Permisos y diagnóstico

Las listas opcionales `serverPermissions` y `clientPermissions` limitan las capacidades de cada lado. Ambos admiten `network` y `files`. Solo el servidor admite `world`, `storage` y `accounts`. El permiso `accounts` para consultar identificadores verificados exige declaración explícita, incluso cuando las demás capacidades conservan sus valores anteriores. Una lista vacía desactiva esas capacidades. Omitir el campo mantiene el acceso anterior sujeto al contexto y a los servicios disponibles. El anfitrión puede restringir cada nombre con `set_permissions` antes de iniciar el gestor. Los archivos de interfaz declarados se distribuyen aparte de la API Lua de lectura.

`vimp-resource profile <raíz>` y `profile-client` muestran por recurso `name`, `version`, `dependencies`, `active`, `failure`, tiempos y memoria Lua. Una parada voluntaria no añade un error. Ante un fallo de tick, el gestor desactiva la rama y mantiene el motivo hasta su reactivación. Corrige el código y usa `reload_resource` empezando por la dependencia. Los dependientes desactivados se reanudan de forma explícita.

## Matriz de fallos y recuperación

| Escenario | Comprobación | Prueba reproducible |
| --- | --- | --- |
| Sintaxis inválida y bytecode | Ningún script previo produce efectos | `ResourceTest.PreflightsEverySelectedScriptBeforeAnySideEffect` |
| Bucle infinito | El servidor desactiva al infractor y mantiene conectado al observador | `vimp-resource-failure-smoke` |
| Demasiadas instrucciones | Se renueva el presupuesto entre ticks y se rechaza el exceso | `ScriptRuntime.ResetsBudgetBetweenTicksAndRejectsOversizedFiniteWork` |
| Exceso de memoria | Se libera la memoria de Lua, se conserva el error y se recarga la corrección | `ResourceTest.RecoversAfterQuotaFailureOnlyWhenExplicitlyReloaded` |
| Fallo del proveedor | Se detienen los dependientes y se mantiene el recurso independiente | `ResourceTest.StopsDependentsOnTickFailureAndKeepsIndependentResources` |
| Recarga fallida | Se mantienen la suscripción y la instancia anterior | `ResourceTest.ReloadsOneBranchWithoutLeakingFailedStartOrOldSubscriptions` |
| Respuestas tardías | Cada resultado se filtra por instancia | `ResourceTest.RestartsOnlyLiveBranchAndFiltersLateResultsByInstance` |
| Datos alterados o dependencia incompatible | No aparece la nueva raíz de destino | `vimp-sdk-smoke` |

Para repetir los casos de unidad, ejecuta `vimp-tests --gtest_filter=ResourceTest.*:ScriptRuntime.* --gtest_repeat=50 --gtest_fail_fast`. Para la integración en Windows usa `ctest --preset windows-mingw -R "vimp-(resource-failure|sdk)-smoke" --output-on-failure --repeat until-fail:3`.

## Contrato de adaptadores de almacenamiento

`ResourceDatabase` conserva la cola asíncrona de `ResourceStorage`. El constructor que recibe una ruta usa `sqlite_storage`. El constructor con `StorageFactory` abre el adaptador en el trabajador al llegar la primera solicitud. Cada respuesta conserva identificador, generación y recurso. Solo el trabajador ejecuta SQL. Un fallo de la fábrica o una excepción estándar del adaptador devuelve `error` sin reproducir la escritura.

`Get` devuelve `ok` con valor o `missing`. `Put` acepta booleanos, números finitos y cadenas binarias de hasta 128 bytes. Devuelve `stored` o `quota` al superar 128 claves distintas por recurso. Se permite actualizar una clave existente con la cuota llena. `Erase` distingue `removed` de `missing`. Se mantienen los límites de ocho solicitudes sin confirmar por recurso y ocho recursos con trabajo pendiente.

### PostgreSQL

Activa `-DVIMP_POSTGRES=ON` con las cabeceras y biblioteca libpq disponibles para CMake. Ejecuta el dedicado con `--resources directorio --resource-adapter postgresql` y define `PGDATABASE` explícitamente. Configura host, puerto, usuario y un archivo protegido de credenciales mediante las [opciones de libpq](https://www.postgresql.org/docs/current/libpq-envars.html). Para servidores remotos comprueba el certificado y nombre del servidor con `PGSSLMODE=verify-full` y una autoridad de confianza. Evita introducir claves en argumentos, código y logs.

El usuario de la aplicación necesita crear o utilizar la tabla `public.vimp_resource_values` en una base dedicada. Los [parámetros de libpq](https://www.postgresql.org/docs/current/libpq-exec.html) separan datos de SQL. La escritura toma un bloqueo transaccional por recurso para comprobar la cuota. Las conexiones se crean en el trabajador. Un error al ejecutar descarta la conexión. Los valores remotos usan prefijos b, d y s con booleano, bits de doble precisión o bytes de texto en hexadecimal.

El flujo `storage-contract` utiliza bases vacías y aisladas. Ejecutar la prueba con `VIMP_DISPOSABLE_DATABASE=postgresql` solo en una base desechable. La prueba escribe datos de conformidad y comprueba su persistencia.

### MySQL

Compila con `-DVIMP_MYSQL=ON` y [Connector/C](https://mariadb.com/docs/connectors/mariadb-connector-c) disponible para CMake. Define `VIMP_MYSQL_FILE` con la ruta absoluta a un archivo de opciones protegido y externo al repositorio. En el grupo `[client]` define host, usuario, contraseña y base de datos. Para TCP remoto exige TLS con validación del certificado y autoridad de confianza. El usuario necesita permisos de creación, lectura y escritura sobre la base dedicada. Usa `--resources directorio --resource-adapter mysql`. La aplicación prepara las consultas con valores enlazados y serializa la comprobación de la cuota mediante una fila de bloqueo InnoDB por recurso. Una prueba de conformidad requiere una base desechable vacía y `VIMP_DISPOSABLE_DATABASE=mysql`.

### MariaDB

La opción `-DVIMP_MYSQL=ON` habilita también la fábrica `mariadb_storage` mediante Connector/C. Selecciona `--resource-adapter mariadb` y define `VIMP_MARIADB_FILE` con su propio archivo de opciones protegido. El adaptador comprueba que la versión comunicada por el servidor corresponde a la familia seleccionada antes de crear tablas. Cada motor tiene su propia prueba de conformidad en una instancia desechable. Para MariaDB la variable de prueba es `VIMP_DISPOSABLE_DATABASE=mariadb`.

### Conexiones compartidas

`pooled_storage(factory, capacidad)` comparte de una a 32 conexiones entre los trabajadores que usan la fábrica devuelta. La reserva incluye aperturas en curso. Se adquiere de forma exclusiva por operación, sin mantener el cerrojo del pool durante E/S. El exceso recibe `busy`. La siguiente solicitud puede volver a intentarlo. Un error descarta la conexión afectada. El dedicado usa un trabajador y una conexión reutilizable por defecto para conservar el orden.

### Transacciones por recurso

`ResourceDatabase::submit_transaction(generation, resource, changes)` valida de una a 32 modificaciones y encola el lote como una sola solicitud. Cada `StorageChange` incluye clave y valor, o una clave sin valor para retirar una entrada existente. Las operaciones se aplican en orden dentro de una conexión. El resultado `committed` confirma el lote completo. Una clave ausente al retirar o un exceso de cuota revierte los cambios y comunica `missing` o `quota`. Un error de conexión al confirmar puede dejar el resultado incierto. VIMP no repite automáticamente una escritura.

Las sentencias de datos se preparan por conexión mediante SQLite, libpq o Connector/C. Cada operación vuelve a enlazar los argumentos. Las sentencias se identifican por la operación o el SQL fijo del adaptador y se liberan al cerrar la conexión. `StorageAdapter::prepared_count()` en una conexión física indica cuántas sentencias se prepararon. En SQLite se enlazan tipos nativos. Los adaptadores remotos usan la representación etiquetada para conservar tipos y bytes sin interpolar valores en SQL.

### Migración y caché SQLite

En la primera apertura de una base anterior, VIMP conserva `resource_values(resource,key,value)` y crea en una transacción `vimp_storage_schema`, la tabla de revisiones y tres disparadores. La versión del módulo `resources` es 1. Las revisiones se inicializan según los registros existentes y se actualizan al confirmar cada cambio. Si falla la migración se revierte y no se sirve la base desde ese adaptador.

La clave primaria compuesta se usa para el acceso por recurso y clave. Cada conexión SQLite puede conservar hasta 128 valores. Cada lectura comprueba la revisión del recurso en la base y reutiliza solo un valor con esa revisión. Se invalidan las entradas al modificar la clave. Las revisiones sobreviven a la retirada de la última clave para distinguir altas posteriores. Evita alterar las tablas de control y los disparadores fuera de VIMP.

### Copia de seguridad de recursos

Ejecuta en un directorio protegido `python scripts/resource_backup.py backup sqlite copia.sqlite --database datos.sqlite`. La API de copia en línea obtiene los cambios confirmados. Se comprueban integridad, esquema, disparadores, tipos y revisiones antes de publicar el archivo. El destino debe ser nuevo y el sistema de archivos debe permitir enlaces duros. El límite local es de 1.024 páginas y el presupuesto para la copia incremental es de 30 segundos.

### Recuperación entre distribuciones

En Windows x64, ejecuta `python tests/resource_storage_smoke.py --bin-dir build/windows-mingw/bin --reference-bin-dir RUTA/bin` con un servidor publicado diferente. El servidor anterior escribe un saldo decimal y una cadena con byte nulo en una base temporal. El actual lee, copia durante una escritura sin confirmar y restaura. Ambos leen la copia restaurada. Se verifican las filas y la integridad de SQLite. No se abre ninguna base del operador.

Pasaron la Alpha 0.1.11 (`aef08fb6b418`) y la vista previa f6d5885 (`2691e756b06f`) frente al dedicado de desarrollo (`22d5789c153a`). Los identificadores entre paréntesis son prefijos SHA-256 del ejecutable. La 0.1.10 rechazó `--resource-db` y no acredita este contrato.

### Copia portable

Para migrar los valores de SQLite ejecuta `python scripts/resource_backup.py export sqlite copia.vimp --database datos.sqlite`. Restaura con `python scripts/resource_backup.py restore postgresql copia.vimp` en una base vacía (o indica `mysql` o `mariadb`). Detén las escrituras antes de la migración definitiva. Comprueba que una nueva copia del destino coincide byte a byte con el archivo exportado antes de cambiar de proveedor. Se conservan claves y valores tipados, incluidos bytes nulos. Las revisiones internas no se transfieren. Conserva la copia nativa para volver a SQLite.

Para PostgreSQL, MySQL o MariaDB usa `python scripts/resource_backup.py backup postgresql copia.vimp` cambiando el motor y usando las variables de conexión indicadas arriba. Se requiere el cliente de consola del motor. Una única consulta ordenada de valores en PostgreSQL o InnoDB obtiene el estado confirmado. Se valida cada registro, se limita la exportación tabular a 16 MiB y se incluye una suma SHA-256 contra corrupción accidental. Solo se guardan los datos de recursos. Protege los archivos de copia como los originales.

### Restaurar en una base nueva

Ejecuta `python scripts/resource_backup.py restore sqlite copia.sqlite --database recuperada.sqlite`. La copia se valida antes de publicar la nueva base. Arranca el dedicado con la ruta recuperada y comprueba sus recursos. La herramienta nunca reemplaza la base anterior.

Para un motor remoto selecciona una base nueva con la configuración del cliente y usa `python scripts/resource_backup.py restore postgresql copia.vimp`, sustituyendo el motor según corresponda. El destino debe carecer de la tabla de valores. Los datos se validan antes de crearla, se insertan dentro de una transacción y se vuelven a leer y comparar. En MySQL y MariaDB un fallo posterior a la creación puede dejar una tabla vacía. Conserva el destino fallido para diagnóstico y utiliza otro destino nuevo. Restaura solo archivos de procedencia confiable. Una suma de comprobación no autentica el origen.

### Diagnósticos y versiones

`on_storage_result(id, status, value, diagnostic)` conserva los tres argumentos originales. En una operación normal, el diagnóstico es nulo. Se entregan códigos fijos sin consultas, rutas, claves de conexión ni texto del motor. `busy` indica contención o falta de plaza, `quota` un límite de datos, `unavailable` un error de apertura, `schema` un esquema rechazado, `invalid_data` un valor inesperado, `io` un fallo de E/S y `query` un fallo de ejecución. `uncertain` indica que no se puede confirmar el resultado de una escritura. Comprueba su efecto antes de volver a solicitarla.

Los cuatro motores mantienen la versión 1 del módulo `resources` en `vimp_storage_schema`. Una versión diferente impide abrir el adaptador. Las copias lógicas remotas se validan y restauran como versión 1. Una restauración requiere un destino nuevo sin tablas de recursos ni metadatos.

### Registros Lua de servidor

Copia [profiles.lua](../examples/persistence/profiles.lua) en un recurso de servidor, decláralo como `sharedScript` sin cliente y concede `storage`. El módulo utiliza la cola y las cuotas de ese recurso. Asigna identificadores enteros positivos de hasta 2147483647 desde el servidor. Usa un único escritor por recurso. La cuenta conserva un nombre de 1 a 32 bytes y la fecha de alta en segundos. Mantén las credenciales fuera de este registro.

`profiles.save("user", 7, "María", 1700000000)` y `profiles.load("user", 7)` devuelven el identificador de solicitud. Espera a `stored` antes de reconocer una escritura. Al obtener `ok`, usa `local name, created = profiles.decode("user", 7, value)` y comprueba que el primer campo exista. Un resultado ausente de envío indica rechazo local. Un registro inválido no se transforma en una cuenta nueva.

`records.pack(...)` y `records.unpack(bytes)` admiten de 1 a 24 campos y hasta 128 bytes en conjunto. Tras el byte ASCII 1, cada campo lleva una etiqueta ASCII s para bytes o i para entero decimal canónico con signo, un byte de longitud y el contenido. Un error devuelve cero resultados. El módulo añade el tipo y el identificador al comienzo de cada registro.

Los siguientes tipos de `profiles` usan un identificador por registro. Los campos aparecen en orden después de ese identificador. Las referencias son identificadores positivos. El recurso responsable debe comprobar existencia y autorización antes de usarlas.

- `character` guarda cuenta, nombre, salud de 0 a 100 y nivel de 1 a 999.

- `item` representa una pila con personaje, código de artículo y cantidad de 1 a 1000000.

- `vehicle` guarda titular, matrícula, combustible de 0 a 100, integridad de 0 a 1000 y estado de garaje 0 o 1.

- `movement` relaciona personaje, operación previa (0 en origen), saldo inicial, cambio con signo y saldo final en céntimos. Cada operación guarda sus importes juntos. Se valida la suma y que la referencia sea anterior. El escritor asigna identificadores crecientes sin reutilizarlos y comprueba la continuidad de la cadena. La API de guardado admite sobrescrituras.

- `property` guarda titular, código de ubicación y cierre (0 abierto, 1 cerrado).

- `organization` guarda nombre y personaje responsable. `member` relaciona organización, personaje y rango de 1 a 10.

- `preferences` usa la cuenta como identificador. Guarda idioma, volumen de 0 a 100 y avisos 0 o 1.

- `world` reúne revisión, minuto del día (0 a 1439), clima y evento activo (0 o 1) en un solo valor. Los puntos de control del servidor mantienen las entidades seleccionadas por separado.

El [conjunto oficial de roleplay](../examples/roleplay/README.md) se instala en `examples/roleplay`. Usa una entrada y 17 dependencias. El flujo de conformidad SQL instala paquetes con los índices firmados de Ubuntu 24.04 para evitar que fuentes adicionales del ejecutor interrumpan la preparación.

## Compatibilidad entre distribuciones

Usa una distribución anterior de confianza extraída con sus carpetas bin y sdk. En PowerShell desde el repositorio, asigna a `$preview` la ruta de esa distribución.

~~~powershell
python -B tests/repository_smoke.py --tool build/windows-mingw/bin/vimp-resource.exe --reference $preview
python -B tests/migrated_resource_smoke.py --bin-dir build/windows-mingw/bin --config configs/server.json --reference-bin-dir "$preview/bin"
~~~

El primer ensayo crea claves efímeras y un catálogo temporal. Una compilación firma un recurso con dependencia y la otra lo instala. Se reconstruye la instalación sin descargas usando la caché y el archivo de bloqueo, se aplica un parche, se rechaza un bucle infinito y se vuelve al contenido y bloqueo iniciales byte a byte. Se intercambian los papeles.

El segundo ejecuta un servidor y un cliente distintos en loopback. En ambos sentidos se comprueban configuración, comandos, evento local, petición 21 y respuesta 42, precio replicado de 7 a 19 y lectura tras escritura SQLite. Se repite con permisos de servidor limitados a red y almacenamiento. Cada sesión usa su propia base. No se transfiere la memoria de la VM entre versiones.
