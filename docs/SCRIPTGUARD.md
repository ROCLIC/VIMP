# VIMP ScriptGuard

Puedes usar los paquetes oficiales, configurar servidores y crear y compartir recursos propios. La [licencia de VIMP](../LICENSE.md) reserva a ROCLIC los permisos sobre el código fuente del proyecto.

ScriptGuard protege el contenido de recursos Lua de VIMP en distribución y en reposo. El servidor y el cliente usan la misma ruta de ejecución que un recurso tradicional. El código de servidor se empaqueta aparte. Todo lo declarado como compartido y los archivos de `files` se distribuyen en ambos lados. Guarda los secretos y la lógica privada en el servidor.

## Laboratorio de principio a fin

Se necesita el binario `vimp-resource` de esta revisión y Python 3.13 con `python -m pip install --only-binary=:all: -r sdk/guard-requirements.txt`. Para el motor basta la compilación normal con OpenSSL. Ejecuta los ejemplos desde la raíz del proyecto usando PowerShell. Sustituye `$bin` por la carpeta de tus ejecutables. Usa directorios nuevos y privados fuera de Git y de cualquier carpeta compartida. Este ejemplo usa credenciales de prueba. En un despliegue separa las tres cuentas y entrega las claves públicas por un canal autenticado.

```powershell
$bin = (Resolve-Path build/windows-mingw/bin).Path
$tool = Join-Path $bin vimp-resource.exe
$sg = 'sdk/scriptguard.py'
$lab = Join-Path $HOME ('VIMP-lab-' + [guid]::NewGuid())
$author = Join-Path $lab author
$authority = Join-Path $lab authority
$device = Join-Path $lab server
$source = Join-Path $lab harbor
$package = Join-Path $lab harbor-server-1.0.0.vsgp
$origin = 'http://127.0.0.1:8765'
New-Item -ItemType Directory -Path $source | Out-Null
Set-Content -Encoding ascii "$source/resource.json" '{"name":"harbor","version":"1.0.0","script":"main.lua"}'
Set-Content -Encoding ascii "$source/main.lua" 'function on_start() console.info("Harbor ready") end'
python $sg --home $author init-author
python $sg --home $authority init-authority
python $sg --home $authority trust harbor "$author/author.pub" ROCLIC
python $sg --home $author protect $source server "$authority/vault.pub" $package --tool $tool
python $sg --home $author verify $package
python $sg --home $authority publish harbor $package
python $sg --home $authority catalog
$identity = python $sg --home $device init-device "$author/author.pub" "$authority/issuer.pub"
$license = python $sg --home $authority grant harbor server free 1.0.0 1.9.9 --grace 86400
python $sg --home $authority bind $license $identity
Write-Output $authority
```

En otra terminal, desde la misma raíz, usa `python sdk/scriptguard.py --home "<ruta de authority mostrada>" serve`. La autoridad solo escucha en 127.0.0.1. Continúa en la primera terminal.

```powershell
python $sg --home $device install $origin $license harbor 1.0.0 server --tool $tool
python $sg --home $device status
python $sg --home $device run --interval 300 $origin server "$bin/vimp-server.exe" -- --config configs/server.json --run-for-ms 5000
```

Comprueba `Harbor ready`. Puedes detener la autoridad y repetir el arranque dentro de la gracia. Para Linux usa los binarios sin `.exe` y rutas locales. Para validar el flujo completo sin crear credenciales permanentes ejecuta `python -B tests/scriptguard_integration.py --bin-dir build/linux/bin` o el directorio de Windows correspondiente. La integración continua ejecuta esta prueba además de CTest.

## Publicación y administración

- `protect` valida el manifiesto y la sintaxis con el SDK nativo. Se exige una versión numérica de tres componentes, nombres de scripts distintos y un script para el lado solicitado. `verify` comprueba la firma exterior. `publish` valida además el cifrado y la autorización del autor. Una combinación de nombre, versión y lado es inmutable.
- Para actualizar, aumenta `version`, usa otro archivo de salida y repite `protect`, `publish` e `install` con la nueva versión. La licencia debe incluirla. Detén la instancia durante el cambio de versión. El SDK verifica la descarga y llama a `guard-validate` antes de sustituir el archivo de forma atómica. El cambio de versión o de dependencias requiere cargar nuevamente el conjunto. Instala todas las dependencias antes de arrancar. Se impide bajar de versión sobre una instalación existente.
- Para el cliente usa `clientScript` y el lado `client` desde el empaquetado hasta la licencia. Crea otra instalación y otra vinculación. Usa `run --interval 300 ORIGEN client EJECUTABLE` o `run --interval 300 ORIGEN launcher EJECUTABLE`. El launcher de Windows pasa al cliente la ruta local autorizada. Mantén el supervisor activo para renovar. El servidor nunca envía su clave privada. El cliente necesita su propio paquete y autorización. El launcher no incluye una tienda ni un formulario de compra.
- `init-device` imprime SHA-256 de la clave pública de instalación. `bind LICENCIA HUELLA` ocupa una plaza. Para liberar solo esa instalación, el administrador de la autoridad puede usar `unbind LICENCIA HUELLA`. La operación se registra en el historial, deja intactas las otras plazas y permite volver a vincular la instalación. Una segunda desvinculación falla sin registrar un éxito adicional. La instalación afectada recibe una denegación firmada al sincronizar y conserva su paquete cifrado. Sin conexión sigue vigente la autorización local hasta el vencimiento firmado. Para reactivar usa `bind` y después `install`. `transfer LICENCIA HUELLA_ANTERIOR HUELLA_NUEVA` transfiere una plaza en una transacción. `--seats` admite de 1 a 10000. `grant NOMBRE LADO PLAN MIN MAX` admite `free`, `once`, `subscription`, `community` y `custom`. Los límites son inclusivos. `--expires` es una fecha Unix en segundos, obligatoria para suscripciones. `renew LICENCIA --expires SEGUNDOS` amplía la vigencia de una licencia temporal. Las perpetuas conservan su duración y no admiten renovación. `revoke LICENCIA` es definitivo. `retire NOMBRE VERSION LADO` retira una publicación.
- `licenses`, `history`, `catalog`, `report NOMBRE VERSION "detalle"` y `reports` son operaciones locales sobre SQLite. `reports` muestra hasta 500 casos recientes con su número y estado. Usa `reports --before NUMERO` para leer los anteriores. `resolve-report NUMERO confirmed "motivo"` confirma un caso y `dismissed` lo descarta. La decisión es única, se registra con la hora y mantiene el motivo fuera del historial general. Revisa el contenido de forma privada y no incluyas secretos. Confirmar una denuncia no retira automáticamente el recurso. Usa `retire` solo tras decidirlo por separado. Los planes comerciales son permisos concedidos explícitamente por el operador. `PaymentProvider` define el contrato futuro. No se cobran ventas ni se confirma un pago mediante esta herramienta.
- `status` identifica recursos válidos, vencidos, denegados o inválidos. `sync ORIGEN LADO` actualiza las autorizaciones. `run` lo automatiza al iniciar y periódicamente. Escoge un intervalo menor que la gracia y deja margen para errores y latencia. El valor predeterminado es 300 segundos. La gracia predeterminada es un día y el máximo son siete. Nunca se supera el vencimiento de la licencia.
- Una denegación firmada para la misma instalación sustituye la autorización y conserva el paquete cifrado. Tras resolver una incidencia usa `install` para reactivar. Una caída no elimina los datos. Sin red una licencia revocada puede seguir ejecutándose hasta el límite firmado. Ninguna autoridad ausente puede comunicar instantáneamente una revocación.
- `VIMP_SCRIPTGUARD_HOME` debe ser absoluto si se usa el binario sin supervisor. Con esta variable el directorio `resources` de la instalación queda reservado para paquetes protegidos. Las raíces tradicionales siguen admitiendo recursos abiertos. El binario directo no realiza renovaciones. Para diagnóstico se puede ejecutar `vimp-resource check RAIZ` o `check-client RAIZ` con la variable configurada.

## Formato, confianza y límites

El paquete `.vsgp` lleva firma Ed25519 de 64 bytes sobre `VIMP-SG-P1`, salto de línea y JSON canónico del SDK. El contenido usa AES-256-GCM con clave aleatoria por empaquetado, nonce de 12 bytes, etiqueta de 16 bytes y nombre, versión y lado separados por saltos de línea como datos autenticados. La clave de contenido se sella para la autoridad con RSA-3072 OAEP, SHA-256 y MGF1 SHA-256. No hay archivos de Lua descifrados en la instalación. Los originales del autor permanecen en su carpeta.

En `POST /v1/activate` la instalación firma con RSA-PSS SHA-256 una solicitud con identificador de licencia, versión, lado, nombre, hora, clave pública y nonce de 128 bits. La autoridad exige una vinculación previa, comprueba una ventana de 60 segundos y registra los nonces en SQLite. El ID por sí solo no autoriza. El límite inicial es de 120 peticiones por dirección en los últimos 60 segundos, con cuerpos de hasta 4096 bytes. El contador usa un reloj monotónico y se reinicia al reiniciar el proceso. Se cuentan los intentos admitidos, incluso con datos inválidos. Un rechazo por cuota devuelve HTTP 429 y no prolonga el bloqueo. La instancia guarda hasta 4096 direcciones y 65 536 intentos en la ventana. Al alcanzar el límite de direcciones se rechazan direcciones nuevas y al alcanzar el de intentos se rechazan todas las solicitudes hasta liberar espacio. Para operar fuera de la máquina se necesita un proxy HTTPS con certificado válido, límites de conexión, tiempos de lectura y controles de acceso. El cliente rechaza HTTP fuera de 127.0.0.1 y no sigue redirecciones. El servicio local es de una sola instancia. No se ha validado su capacidad pública.

`scriptguard.vsg` contiene cuatro bytes de longitud en orden de red, un permiso Ed25519 `VIMP-SG-L1` o una denegación `VIMP-SG-D1` y el paquete cifrado. El permiso vincula SHA-256 del paquete, instalación, versión, rol, tiempos, licencia y clave de contenido sellada para esa instalación. El motor verifica el paquete antes de ejecutar Lua, comprueba el permiso local periódicamente y utiliza reloj de sistema y plazo monotónico durante la ejecución. La pérdida de autorización pasa por el manejo de fallos de recursos y dependencias. Mantén sincronizados los relojes.

### Custodia y rotación

Guarda los `.der`, las bases y las copias de seguridad en almacenamiento privado y cifrado. Los archivos de claves se crean con acceso de propietario en Windows o modo 0600 en Linux. No se incorporan a los paquetes. Solo comparte `author.pub`, `issuer.pub`, `vault.pub` y las huellas requeridas. Verifica sus huellas por una vía independiente. `pin-author NOMBRE ARCHIVO_PUBLICO` establece en el dispositivo una clave específica para un segundo autor antes de instalar su producto.

Para cambiar al autor genera un par nuevo en otra carpeta y repite `trust` con la nueva pública. Se retiran las versiones anteriores de ese autor para el nombre indicado. Publica una versión superior con una clave de contenido nueva. Detén el proceso y verifica la huella de la nueva clave por un canal independiente. En el dispositivo usa `pin-author NOMBRE ARCHIVO_PUBLICO --replace` para sustituir la clave específica ya fijada, o usa el comando sin `--replace` si antes se utilizaba la clave predeterminada. Ejecuta `install` para la nueva versión con la misma identidad y una licencia que la cubra. Para cambiar la firma de licencias usa `rotate-issuer` con el servicio en mantenimiento, distribuye la nueva `issuer.pub` y aprovisiona instalaciones en carpetas nuevas mediante `init-device`, `transfer` e `install`. Las instalaciones antiguas siguen confiando en su clave fijada hasta retirarlas. Ante compromiso de la clave de bóveda, crea una autoridad limpia y publica versiones nuevas desde los originales. Resguarda o retira las claves antiguas conforme a la política del operador. No hay borrado automático ni recuperación de una clave perdida.

El sistema requiere confianza en el equipo que ejecuta el código. Un administrador con control del proceso puede inspeccionar memoria, copiar la identidad privada, restaurar una caché antigua o alterar el reloj y el binario. Esta versión no incluye atestación de hardware, almacén de claves no exportables, facturación, servicio público, redundancia o auditoría criptográfica externa. No incluyas secretos en archivos compartidos, mensajes de Lua ni registros.
