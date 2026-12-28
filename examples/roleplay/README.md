# VIMP Roleplay

Conjunto oficial de referencia para el dedicado de VIMP. El servidor escucha en el equipo local. Desde la raíz de la distribución con ejecutables en `bin`, o ajustando la ruta del ejecutable en el árbol de desarrollo, ejecuta en Windows

```powershell
.\bin\vimp-server.exe --config examples/roleplay/server.json --resources examples/roleplay/resources --resource-db profiles.sqlite --world empty --command rp:run --command-arg "identity 1 register Luz"
```

Espera a `rp stored Luz`, detén el dedicado con Ctrl+C y repite con `identity 1 get`. La salida debe terminar en `rp read Luz`. Registrar dos veces la misma cuenta devuelve `denied`. Puedes ejecutar el ejemplo oficial sin cambios y crear tus propios recursos. Para modificar o reutilizar su código fuente necesitas autorización escrita de ROCLIC según la [licencia de VIMP](../../LICENSE.md). Solo el anfitrión debe tener acceso al comando. Una etiqueta de cuenta no autentica al jugador.

## Personajes de cuentas verificadas

El directorio puede emitir una invitación de 30 segundos para un único dedicado privado. El operador crea las cuentas del directorio y aprueba la correspondencia con cada identificador de la base de roleplay. Guarda el archivo de vínculos fuera del directorio público con permisos del operador. Un ejemplo para dos cuentas existentes es `{"alice":20,"bob":21}`. Cada número debe pertenecer al titular correcto y ser único. No reutilices identificadores de jugadores anteriores. Conserva los vínculos junto con las copias de perfiles. El servicio lee este archivo al iniciar.

Desde la raíz del proyecto, con claves de laboratorio y los archivos de cuenta preparados, ejecuta estos comandos en terminales distintas. Usa una clave exclusiva para este dedicado.

```powershell
.\bin\vimp-server.exe --config examples/roleplay/server.json --resources examples/roleplay/resources --resource-db profiles.sqlite --world empty --join-key private/join.key --status-file private/status.json
python services/directory_server.py --database private/directory.sqlite serve --player-join-key private/join.key --player-status-file private/status.json --player-bindings private/bindings.json
```

En el launcher de desarrollo para Windows, inicia sesión en el directorio de 127.0.0.1, selecciona la misma dirección y el puerto UDP del dedicado, deja vacía la invitación y pulsa **Entrar con cuenta local**. El launcher solicita la invitación y la entrega al cliente automáticamente. El alias de un perfil no decide qué identidad usa el recurso.

Si has [preparado la ventana del SDK](../../docs/SDK.md#roleplay-local-en-el-launcher), elige **Observar** y pulsa **Roleplay local** para usar la interfaz con esa cuenta. El botón contiguo **Entrar con cuenta** inicia la consola.

El cliente autenticado llama a `POST /v1/player/invite` con JSON `{}` y la sesión Bearer de `/v1/player/login`. Solo se admite el entorno local o TLS. La respuesta proporciona `name` y `ticket`. Utiliza el nombre devuelto y entrega la invitación al proceso hijo mediante `VIMP_JOIN_TICKET`. No registres la sesión ni la invitación. Una sesión cerrada no permite emitir nuevas invitaciones. Las emitidas siguen siendo válidas hasta su consumo, vencimiento o reinicio del dedicado. Cerrar la sesión web no expulsa automáticamente del juego.

Usa `--resources examples/roleplay/client --command rp:character --command-arg "get"` en el cliente. También admite `create 1 Luna`, `rename 1 Sol`, `select 1`, `profile 1` y `style 1 hair 3`. La identidad procede de la sesión validada por el dedicado. Un invitado sin vínculo recibe `unbound`. La consola del anfitrión conserva el acceso administrativo. No expongas su orden `rp:run` en la red.

## Custodia de los vínculos por servidor

Usa una clave de invitaciones distinta por dedicado. En una carpeta privada del operador, conserva archivos normales sin enlaces. Para crear la primera copia revisa con cada titular la correspondencia entre cuenta e identificador. Verifica que las cuentas existan en el directorio. Con las escrituras detenidas, ejecuta desde la raíz del proyecto en PowerShell.

~~~powershell
$tag = python services/directory_server.py --database private/directory.sqlite bindings-backup --key private/join.key private/bindings.json private/bindings.backup.json
if ($LASTEXITCODE -ne 0) { throw "Falló la copia de vínculos" }
$tag
~~~

Guarda el valor de 64 caracteres en la configuración protegida del operador. Al iniciar el directorio con los parámetros anteriores, añade la opción `--player-bindings-tag $tag`. El servicio valida la correspondencia mediante HMAC-SHA256 con la clave de ese dedicado. El orden y la sangría del JSON son irrelevantes. Sin la opción se mantiene la validación de cuentas y números únicos del formato anterior. Protege también el archivo de estado y las carpetas de trabajo. La copia contiene nombres e identificadores sin cifrar. Mantén la clave en custodia separada.

Para probar la recuperación con el valor guardado, usa un destino nuevo. En posteriores copias puedes exigir el mismo valor con la opción `--tag $tag`.

~~~powershell
$tag = Read-Host "Etiqueta aprobada del dedicado"
python services/directory_server.py --database private/directory.sqlite bindings-restore --key private/join.key private/bindings.backup.json private/bindings.restored.json --tag $tag
if ($LASTEXITCODE -ne 0) { throw "Falló la restauración de vínculos" }
~~~

Comprueba la restauración antes de usar el archivo recuperado con `--player-bindings` y la etiqueta aprobada. Ambos comandos rechazan sobrescribir un destino. Las copias del directorio y de los recursos se hacen por separado. La etiqueta cubre solo el mapa de vínculos. La recuperación exige la clave original y las cuentas correspondientes. Para rotar la clave o modificar un vínculo, aprueba nuevamente el mapa y actualiza el valor protegido. Recuperar juntos un mapa y una etiqueta antiguos puede reactivar permisos anteriores.

## Interfaz local

También puedes [abrir la interfaz del cliente](../../docs/SDK.md#interfaz-con-sesión-local) para seleccionar personajes y consultar la cartera. La pantalla de comercio muestra los términos antes de confirmar. Cambiar un campo invalida la confirmación pendiente. Cada cuenta utiliza su propio cliente y una dirección local distinta.

## Venta entre dos jugadores

Arranca dos clientes con sus propias invitaciones y con `--resources examples/roleplay/client --resource-console 1`. El cliente muestra su número de sesión al conectar. Cada persona debe conocer el número de sesión de la otra. La consola de recursos admite comandos locales del cliente y `/quit`. No la combines con el modo de movimiento interactivo. El ejemplo usa dos cuentas autorizadas con artículos y saldo disponibles. Los créditos del ejemplo no tienen valor monetario.

Si las sesiones son 7 y 9 y el vendedor no tiene operaciones anteriores, sigue esta secuencia.

| Participante | Orden | Efecto |
|---|---|---|
| Vendedor 7 | `rp:trade status` | Consulta la última secuencia consumida y su estado. |
| Vendedor 7 | `rp:trade offer 9 1 water 175` | Propone una unidad por 175 al comprador 9 con la secuencia 1. |
| Comprador 9 | `rp:trade balance` | Consulta su propia cartera. |
| Comprador 9 | `rp:trade accept 7 1 water 175` | Confirma vendedor, secuencia, artículo y precio exactos. |
| Ambos | `rp:trade balance` | Verifican el cambio en efectivo e inventario. |

El vendedor puede cancelar una oferta pendiente con `rp:trade cancel 1`. Cada nueva oferta usa la secuencia anterior más uno, incluso tras cancelar o caducar. Se admiten `water`, `kit` y `radio`. Solo hay una oferta vigente por vendedor. Se requieren las sesiones originales y una oferta en memoria durante 30 segundos de simulación. Si una sesión se retira o se reinicia el recurso, la fila pendiente ya no permite cobrar. La confirmación revalida ambos permisos, saldos e inventarios, y compara las dos carteras, las dos autorizaciones y el registro de venta dentro de la misma transacción. Al repetir la última aceptación confirmada se devuelve `already_paid` sin cobrar de nuevo. La última secuencia del vendedor se conserva aunque la oferta caduque. Las ofertas y las cancelaciones mantienen los recibos confirmados. Un conflicto exige volver a consultar los datos. La orden de anfitrión `inventory … sell` sigue siendo una operación administrativa local.

## Recibos de mi cuenta

En **Mi sesión**, usa **Ventas** o **Compras** para consultar hasta dos recibos recientes de cada tipo. En consola escribe `rp:trade sales` o `rp:trade purchases`. Las dos consultas usan la cuenta de tu sesión y requieren los mismos permisos que la cartera. La suspensión de la cuenta impide consultar ambos historiales. El resultado empieza por el recibo más reciente e incluye la secuencia del vendedor, el artículo y los créditos por unidad. La secuencia identifica una operación dentro de las ventas de una cuenta. Distintos vendedores pueden usar el mismo número. Los recibos no incluyen el identificador de la otra persona.

La confirmación guarda ambas carteras y los dos historiales en la misma transacción que comprueba los permisos. El comprador necesita una clave adicional de almacenamiento al completar su primera compra. Si se agota la cuota, ambas carteras y ambos historiales conservan los valores anteriores. Comprueba el estado antes de decidir si haces otra confirmación.

Una fila de venta antigua con estado `paid` permite recuperar la última venta. Las compras empiezan a registrarse al actualizar el recurso. Restaura la base junto con la versión del recurso correspondiente, ya que una versión antigua puede sobrescribir el historial al guardar una nueva oferta. Los recibos son un resumen del comercio entre jugadores. Las operaciones administrativas y las compras en tiendas quedan fuera de este registro.

## Contrato

El comando recibe módulo, identificador entero positivo, acción y hasta tres argumentos separados por espacios. `rp` serializa una operación por vez y devuelve `busy` si hay otra en curso. El módulo de reglas recibe por el export `apply` un registro con el comando y el estado previo o texto vacío. Responde con el nuevo registro o con falso para rechazar la acción. `get` consulta sin escribir. El coordinador solo confirma después de recibir `stored`. Los módulos de reglas no tienen acceso al mundo, red, archivos ni base de datos.

Usa un único dedicado por base. El ejemplo admite hasta 128 claves en el coordinador y registros de 128 bytes, incluido el espacio que necesita el comando al comunicarse con las reglas. Comprueba el estado antes de reintentar una operación sin confirmación. Este ejemplo local utiliza cuentas de prueba y comandos del anfitrión.

Ejecuta `python tests/roleplay_smoke.py --bin-dir build/windows-mingw/bin` para probar la distribución en un directorio temporal.

## Sustitución por la comunidad

Para iniciar solo el núcleo usa una configuración sin `startResources` ni `--resources`. Para sustituir todo el conjunto, indica la carpeta de tus recursos mediante `--resources` y sus nombres de entrada en `startResources`. [La prueba de sustitución](https://github.com/ROCLIC/VIMP/blob/main/tests/roleplay_smoke.py) crea un recurso independiente que atiende `community:run join` sin permisos adicionales.

## Comandos del anfitrión

- `characters 1 create 2 Rio` crea un personaje de la cuenta 1 en la ranura 2. Usa `rename 2 Sol`, `select 2` o `get`. La salida indica la ranura activa (0 sin selección) y los tres nombres. Un guion indica ranura vacía. Los nombres ocupan hasta 16 bytes.
- `characters 1 profile 2` devuelve identificador, nombre, versión de apariencia, cara, pelo y atuendo. `characters 1 style 2 hair 17` cambia un atributo de la ranura 2. Los campos `face`, `hair` y `outfit` aceptan enteros del 0 al 255. Los valores son datos locales para el simulador. El identificador estable en esta base es (cuenta − 1) × 3 + ranura. La apariencia se guarda por separado en `look_ID`. Los personajes anteriores comienzan con los tres atributos a cero y conservan sus registros originales. El operador sigue siendo responsable de autenticar la cuenta.

- `inventory 20 sell 21 water 175` intercambia una unidad de agua por 175 céntimos entre el vendedor 20 y el comprador 21. El operador debe verificar el consentimiento y la identidad de ambos antes de ejecutar la orden local. Se comprueban las dos suspensiones, saldo, stock y capacidad. El recurso rp procesa una orden cada vez y guarda las dos carteras juntas. Comprueba las dos con `inventory ID get` ante un error de confirmación. Esta prueba presupone un único escritor.
- `inventory 1 add water 4` añade cuatro unidades al personaje 1. Acepta `remove`, `get` y artículos `water`, `kit` y `radio`, hasta 999 por tipo. La salida del registro compartido muestra efectivo, banco, agua, botiquines, radios, número de operación monetaria y último cambio de efectivo. Los importes son céntimos.

- `economy 1 credit 5000` y `economy 1 debit 100` modifican el efectivo. Usa `get` para revisar el resultado. El límite de saldo es 1000000000 céntimos. El contador y el último cambio permiten cotejar la operación más reciente.

- `bank 1 deposit 2000`, `bank 1 withdraw 500` y `bank 1 get` ingresan, retiran y consultan fondos. Efectivo y banco se actualizan en una sola escritura.

- `jobs 1 assign police` asigna un empleo. Admite `police`, `medic`, `courier` y `none`. Usa `start`, `work`, `finish` y `get`. El cambio de empleo requiere haber finalizado el turno.

- `police 3 hold 1 theft` registra la retención del personaje 3 por el agente 1 y su motivo. `police 3 get 1` consulta y `police 3 release 1` libera. Se requiere policía de turno con identificador distinto al objetivo. El anfitrión identifica al agente.

- `medical 3 admit 2`, `medical 3 treat 2` y `medical 3 discharge 2` registran admisión, atención y alta. `medical 3 get 2` consulta. Solo un sanitario de turno puede actuar y quien admita al paciente debe completar su atención.

- `organizations 5 create 1 Port` crea la organización 5 con responsable 1. `invite 1 2`, `transfer 1 2` y `remove 2 1` incorporan, traspasan dirección y retiran miembros. `get 2` consulta como miembro. Hay tres plazas más la dirección.

- `gangs 5 create 3 South` crea una banda independiente. Admite las operaciones de organizaciones y `leave 2` para la salida voluntaria de un miembro. La dirección debe transferirse antes de salir.

- `properties 8 register 1` asigna la propiedad 8 al titular 1. Usa `unlock 1`, `lock 1`, `get 1` y `transfer 1 2`. Un traspaso cierra la propiedad.

- `garage 9 register 1 PORT9` registra el vehículo 9 con titular 1, matrícula PORT9 y depósito lleno. `retrieve 1`, `park 1` y `get 1` cambian y consultan la ficha persistente. La ficha no crea una entidad gráfica.

- `vehicles 9 fuel 1 65` actualiza el combustible y `vehicles 9 transfer 1 2` cede el vehículo estacionado. Consulta con `vehicles 9 get 2`.

- `shops 1 buy radio 1` compra una radio con efectivo. El catálogo del servidor fija agua a 100, botiquín a 500 y radio a 2500 céntimos. La cantidad y el efectivo se confirman juntos.

- `admin 4 suspend 900 policy`, `admin 4 get 900` y `admin 4 restore 900` gestionan la suspensión. El valor de ejemplo 900 está en `resourceSettings.admin.operator`. Solo el anfitrión puede invocar el comando. El número identifica al operador local y no sirve como secreto ni como autenticación de red.

- `permissions` comprueba el estado del actor antes de ejecutar reglas. Los módulos de titularidad, grupos y servicios usan el actor del cuarto argumento. En cuentas, trabajos y operaciones de cartera se comprueba el identificador del segundo argumento. Administración usa su propio control para poder levantar suspensiones.

- `activity` escribe en el registro del dedicado módulo, identificador objetivo, acción y resultado. Se omiten argumentos adicionales como nombres y motivos. Si falla el registro se informa mediante `activity unavailable`. Conserva la salida del servidor según las necesidades del operador.
