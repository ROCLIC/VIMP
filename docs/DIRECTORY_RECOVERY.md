# Recuperar el directorio de VIMP

Guía para operadores de la rama de desarrollo. Usa Python 3.10 o posterior desde la raíz del proyecto y una cuenta de servicio con una carpeta privada. Las rutas de ejemplo funcionan en PowerShell. Sustituye los identificadores y la revisión por los de tu instalación.

## Supervisar el servicio

| Consulta HTTP | Resultado | Acción |
| --- | --- | --- |
| `GET /v1/live` | 200 y `live` si responde el proceso | Comprueba la conexión si falla. |
| `GET /v1/ready` | 200 y `ready` si SQLite admite una transacción de escritura y el esquema básico responde | Con 503 espera al menos un segundo, retira temporalmente el tráfico y revisa los bloqueos si se repite. |
| `GET /v1/health` | Catálogo y métricas agregadas | Úsalo para diagnóstico. |

La comprobación de escritura espera hasta 75 ms por el bloqueo de SQLite y revierte la transacción. No cambia los registros. No mide el espacio libre ni garantiza que una escritura futura se complete. Las tres rutas comparten el límite de lecturas. Ante 429 respeta `Retry-After`. Un intervalo de diez segundos es suficiente para empezar.

## Crear y comprobar una copia

La base de origen debe existir. Elige nombres nuevos en un sistema de archivos local con enlaces físicos, por ejemplo NTFS o ext4. La herramienta trabaja en la carpeta de destino y rechaza archivos existentes y archivos auxiliares de SQLite. Mientras el servicio está activo, la lectura conserva una vista de los cambios confirmados. Vigila el espacio disponible para el WAL durante copias largas.

```powershell
$report = python services/directory_backup.py backup directory.sqlite respaldo.vimp
if ($LASTEXITCODE) { throw "Falló la copia" }
$hash = ($report | ConvertFrom-Json).sha256
python services/directory_backup.py verify respaldo.vimp --sha256 $hash
if ($LASTEXITCODE) { throw "Copia inválida" }
```

Guarda la huella en un registro de confianza separado. SHA-256 permite detectar cambios respecto a esa referencia. Si alguien puede sustituir ambos archivos, la huella pierde su valor. La copia contiene nombres, direcciones, reglas, eventos y auditorías. Cífrala antes de trasladarla, restringe el acceso y aplica la política de retención de tu comunidad.

La imagen conserva los servidores, sus metadatos, las cuentas, perfiles, roles, permisos individuales, umbrales, listas y suspensiones. Se omiten contraseñas derivadas, sesiones, códigos de recuperación, claves de acceso, credenciales de presencia y contadores temporales. Las bases del mundo, vehículos y recursos, certificados, archivos de configuración y claves externas se respaldan por separado.

## Restaurar y validar antes del cambio

Trabaja en una instancia aislada. Utiliza la huella guardada por separado y un destino nuevo. Conserva la instalación original para poder volver atrás.

```powershell
python services/directory_backup.py restore respaldo.vimp recuperado.sqlite --sha256 $hash
if ($LASTEXITCODE) { throw "Falló la restauración" }
python services/directory_server.py --database recuperado.sqlite overview
```

1. Compara los recuentos del informe de verificación con el inventario. Los servidores restaurados deben estar desconectados. El historial incluye una operación `restore`.
2. Comprueba la identidad de cada titular antes de restablecer su acceso. Para un operador existente usa `operator NOMBRE` sin `--role` para conservar sus permisos. Para jugadores usa `player NOMBRE` o `player-grant recover NOMBRE ARCHIVO` y entrega el código por un canal privado.
3. Para cada agente usa el identificador y el valor `revision` de `overview`. El comando `rotate` exige una ruta nueva y escribe el token en un archivo privado. Si devuelve error, revisa la revisión actual y descarta cualquier salida incompleta. Para accesos privados vuelve a emitir la invitación mediante el panel o `access ID` en una terminal privada.
4. Inicia el directorio recuperado en un puerto aislado. Comprueba la disponibilidad, el inicio de sesión, la moderación y el primer anuncio. Solo después cambia la configuración del servicio y los agentes. Mantén una sola instancia escritora para evitar cambios divergentes.

```powershell
python services/directory_server.py --database recuperado.sqlite operator operador
python services/directory_server.py --database recuperado.sqlite rotate puerto 0 puerto.token
if ($LASTEXITCODE) { throw "No uses el archivo de salida" }
$env:VIMP_DIRECTORY_TOKEN = Get-Content -Raw puerto.token
python services/directory_server.py --database recuperado.sqlite serve --port 30202
```

En otra terminal ejecuta `Invoke-RestMethod http://127.0.0.1:30202/v1/ready`. Sigue la [guía del directorio](DIRECTORY.md) para configurar el agente en su propia terminal con el token nuevo. Si falla la comprobación, mantén aislada la instancia recuperada. Antes de volver a la anterior, reconcilia los cambios y revisa las credenciales que siguen activas allí.

## Traslado entre sistemas

El [ensayo de traslado](PRODUCTION_OPERATIONS.md#recuperar-un-directorio) comprueba la recuperación entre máquinas Windows y Linux independientes con 64 registros sintéticos. Los datos de operadores reales y la recuperación de sus perfiles de Windows quedan fuera del ensayo.

## Límites de la prueba

El contrato automatizado usa un directorio temporal, una transacción concurrente y procesos CLI locales. Para definir la frecuencia de respaldo, mide cuánto tarda una recuperación completa en otro equipo y cuántas operaciones puedes permitirte perder entre copias.
