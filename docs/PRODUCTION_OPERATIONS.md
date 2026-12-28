# Operar VIMP antes de abrir un servidor

Esta guía corresponde a la rama de desarrollo. Las pruebas usan el mundo simulado. Los ejecutables publicados de la Alpha 0.1.10 conservan sus funciones originales.

## Límites del almacenamiento de compraventas

El recurso mantiene dos recibos recientes de cada tipo por cuenta. El [ensayo de capacidad y recuperación](RECEIPT_CAPACITY.md) usa una base temporal, dos comunidades y cuotas de prueba. Las tablas del ensayo no forman parte de una instalación de producción. Mantén copias coordinadas de los recursos y sus vínculos de cuenta.

## Recuperar un directorio

El [procedimiento de recuperación](DIRECTORY_RECOVERY.md) crea una imagen independiente. Protege esa imagen y conserva su huella en un lugar de confianza separado. No abras el tráfico hasta comprobar los permisos y restablecer las credenciales bajo control de cada titular.

El [ensayo entre equipos](../tests/directory_handoff.py) crea una base sintética temporal, con servidores públicos y privados, una edición pendiente, un operador, un jugador y reglas de moderación. No necesita la base real de una comunidad. En la primera máquina ejecuta lo siguiente desde la raíz de VIMP.

```powershell
python -B tests/directory_handoff.py create ensayo.vimp
```

Traslada solo la imagen de prueba al segundo equipo. Conserva por separado el valor de 64 caracteres que sigue a `digest=`. En el destino, ejecuta el comprobador con ese valor.

```powershell
$huella = Read-Host "Huella de la copia sintética"
python -B tests/directory_handoff.py recover ensayo.vimp --sha256 $huella
```

La prueba requiere que los 64 servidores se recuperen desconectados, que se conserve la visibilidad de cada entrada y que los permisos y las credenciales se puedan comprobar. Reactiva una sola entrada y cierra el entorno temporal. El flujo automatizado repite el ensayo en ambos sentidos mediante imágenes distintas. Los tiempos de recuperación incluyen las verificaciones locales. El traslado, la espera en cola y la recuperación humana de cuentas quedan fuera de esos tiempos.

Antes de abrir al público, acuerda con los administradores cuántos cambios se pueden perder entre copias y cuánto puede durar una interrupción. Ensaya la restauración de todos los elementos de la instalación, incluidos certificados, datos de recursos, vehículos y configuración. La recuperación del directorio por sí sola no cubre esos elementos.

## Custodiar una clave de prueba en Windows

La [herramienta de firma](../sdk/release_sign.cpp) admite DPAPI de Windows para guardar la clave Ed25519 cifrada bajo el perfil del operador. La [documentación de Microsoft](https://learn.microsoft.com/en-us/windows/win32/api/dpapi/nf-dpapi-cryptprotectdata) describe las condiciones de acceso al perfil. Un proceso que se ejecute con la misma identidad podría utilizar la clave. Esta opción carece de aislamiento físico y de firma con aprobación múltiple.

Para ensayar, usa una cuenta de pruebas, una carpeta privada nueva fuera del proyecto y los ejecutables de la misma compilación. El siguiente ejemplo de PowerShell crea una identidad **de laboratorio**. Elige rutas nuevas en cada ensayo. Los comandos rechazan sobrescrituras.

```powershell
$bin = (Resolve-Path build/windows-mingw/bin).Path
$tool = Join-Path $bin vimp-release.exe
$lab = Join-Path $env:LOCALAPPDATA ("VIMP-Lab-" + [guid]::NewGuid())
New-Item -ItemType Directory -Path $lab -ErrorAction Stop | Out-Null
$key = Join-Path $lab claves
$pin = Join-Path $lab confianza.pub
$channel = Join-Path $lab canal
& $tool --init-protected $key
if ($LASTEXITCODE) { throw "Falló la creación de la clave" }
Copy-Item -LiteralPath (Join-Path $key update.pub) -Destination $pin -ErrorAction Stop
& $tool --sign-protected 1 $bin $key $channel
if ($LASTEXITCODE) { throw "Firma incompleta" }
& $tool --verify 1 $channel $pin
if ($LASTEXITCODE) { throw "Canal inválido" }
```

- `release.dpapi` permanece en la carpeta privada. Nunca se envía al portal ni al servidor de descargas. Tampoco se envía el perfil de Windows.
- `update.pub` identifica la clave pública. En una distribución real, el responsable de la verificación conserva por separado una copia autenticada antes de recibir el canal. Aceptar una copia entregada por el propio canal anularía la comprobación de procedencia.
- `--verify` necesita la serie exacta esperada. Verifica la firma, los tamaños y las huellas de los dos ejecutables, la clave del canal y el inventario. Un error obliga a detener la publicación. Un directorio parcial puede permanecer en disco.
- La serie debe superar la última distribuida. El launcher conserva el máximo aceptado y controla retrocesos. El firmador por sí solo no mantiene un registro mundial de series.
- El formato cubre el cliente y el launcher de Windows. No proporciona Authenticode ni firma los paquetes completos de Linux o el archivo ZIP de desarrollo.

Antes de emitir una identidad definitiva, selecciona un equipo de firma restringido, separa los responsables de firma y verificación, prepara un método de recuperación del perfil y prueba la rotación. Si se pierde el perfil o se sospecha una exposición, congela el canal y distribuye una nueva raíz de confianza por una vía independiente y verificada. La sustitución de la clave depende de quienes controlan la instalación base. Consulta el [canal de actualización](LAUNCHER.md#canal-de-actualización-para-windows-x64).

## Probar la red sin publicar un servicio

En Windows, desde la raíz del proyecto, ejecuta los ensayos por separado para reducir las interferencias de otras cargas.

```powershell
python -B tests/transport_conditions.py build/windows-mingw/bin --lag-ms 35 --loss 5
python -B tests/profile_udp.py --bin-dir build/windows-mingw/bin --sustained-seconds 600
```

En el perfil sostenido, `first_after_ms` registra por cliente y sentido el primer datagrama recibido por el intermediario después de cada interrupción. Se mide desde el final programado del corte y se exige que todos vuelvan a producir tráfico. Este dato incluye la cadencia de envío. No acredita que la aplicación haya procesado una respuesta ni mide una reconexión. Las tasas se calculan sobre la ventana de muestreo antes de aplicar las pérdidas. La CPU del proceso dedicado es tiempo acumulado del sistema y usuario. Las dos lecturas de memoria residente no capturan picos ni demuestran ausencia de fugas. Si `cpu_time_advanced` es falso, la diferencia de tiempo de CPU no es concluyente a la precisión del informe. Windows añade `windows_cycles` cuando dispone de ambas lecturas de QueryProcessCycleTime. No conviertas los ciclos en segundos ni compares sus valores entre equipos. El banco de tandas acumula estos contadores desde la primera muestra tras confirmar que el servidor acepta conexiones. Se excluye el arranque previo.

El primer ensayo introduce una pérdida determinista y retardo en una cola local. El segundo usa cuatro procesos de cliente en movimiento, un dedicado a 30 Hz, 35 ms añadidos por sentido y un corte bidireccional de 150 ms por minuto. El corte empieza con el primer paquete de subida a partir del segundo 2,75 de cada minuto con margen suficiente. El informe registra el momento efectivo y los descartes por sentido de cada corte. Para repetirlo con los cuatro clientes quietos añade `--stationary`. La ventana de conteo comienza 1,25 segundos después del arranque y termina un segundo antes del final. Se cuentan los datagramas observados y los que descarta la cola en esa ventana. Un corte afecta a una cantidad variable de paquetes.

En Linux, la prueba `bash tests/isolated_udp.sh build/linux/bin` necesita un entorno desechable con permisos de administración de red. Conecta dos espacios de nombres por un enlace virtual privado. El dedicado y los clientes se ejecutan sin privilegios. No se abre una ruta externa.

Para analizar una sesión futura, inicia el cliente con `--network-stats-ms 1000` y guarda un registro por conexión. Usa `python -B tests/session_metrics.py cliente.log --minimum 24`. El analizador exige una conexión con cierre limpio y avance en respuestas y actualizaciones del mundo. Un registro con varias conexiones debe separarse por sesión. Los resúmenes omiten nombres y direcciones. Conserva los registros originales en privado.

## Detectar crecimiento de memoria

```powershell
python -B tests/dedicated_soak.py --bin build/windows-mingw/bin --bots 128 --waves 6 --seconds 150 --out build/puerto-memoria.json
```

El servidor del puerto permanece activo durante todas las rondas. El generador de clientes se inicia en un proceso nuevo en cada ronda. El ensayo mide la memoria residente del dedicado aproximadamente cada medio segundo, registra el consumo acumulado de CPU y vuelve a medir la memoria tres segundos después de cada salida. Verifica los cierres solicitados y el estado final. Los percentiles y las fases cubren los primeros 8.192 ticks como máximo. El objeto `lifetime` dentro de `initial_tick_window` registra los totales del proceso con el perfil activado. Compara `observed_ticks` con `total_ticks`, `deadline_misses` con los cierres de tick fuera de plazo y `work_overruns` con los trabajos que consumieron más de su periodo activo o de reposo. `max_work_ns` y `max_finish_delay_ns` son los máximos de trabajo y de retraso al terminar. La medición externa de memoria continúa durante todas las rondas.

Los informes anteriores pueden carecer de `lifetime`. En ese caso solo se conoce la ventana inicial. Usa `--require-lifetime` con `tests/load_dedicated.py` para exigir cobertura completa. Los contadores mantienen memoria constante y no cambian los percentiles ya registrados.

Compara la memoria tras la primera ronda y tras la última, revisa la tendencia intermedia y repite con recursos de la comunidad antes de fijar un umbral operativo. La memoria residente puede crecer por cachés y asignaciones retenidas. Una serie breve no permite atribuir ese crecimiento a una fuga. Repite en equipos representativos, con cargas prolongadas y varias mezclas de jugadores. Consulta los [resultados y límites](VERIFICATION_REPORT.md).
