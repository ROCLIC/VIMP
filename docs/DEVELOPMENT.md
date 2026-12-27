# Desarrollo y configuración

Para compilar o modificar el código fuente de VIMP necesitas autorización previa y por escrito de ROCLIC. La comunidad puede usar las distribuciones oficiales sin compilar el proyecto. Consulta la [licencia de VIMP](../LICENSE.md).

La versión de los ejecutables se obtiene de `VERSION.txt`. CMake genera el header de versión
utilizado por el núcleo; la prueba de CLI lee el mismo archivo. El manifest de vcpkg mantiene
la versión del paquete como metadato y debe actualizarse al cambiar de versión del proyecto.

## Entorno de esta entrega

Se inspeccionó una carpeta sin archivos de proyecto en Windows 10 Pro x64. Estaban instalados
Git 2.56.1 y Python 3.13.17; no había compilador C++, CMake, Ninja ni vcpkg disponibles.
Se prepararon herramientas portables bajo `work/tooling/`, fuera del repositorio:

| Herramienta | Versión utilizada |
|---|---|
| LLVM-MinGW UCRT x64 | release 20261202, Clang 23.1.7 |
| CMake | 4.5.1 |
| Ninja | 1.13.2 |
| vcpkg registry | `0e54c56a29db185d784a3afeb864b8ca822c1866` |
| vcpkg tool | 2026-11-30 |
| Python | 3.13.17 |

El compilador y las dependencias se enlazaron estáticamente para los binarios MinGW entregados;
los componentes de sistema de Windows y UCRT siguen siendo requisitos del sistema operativo.
No se modificó el PATH global. `Build-VIMP.ps1`, junto al repositorio en este espacio de trabajo,
activa esas rutas solo durante su ejecución y restaura las variables del proceso al salir.

## Obtener vcpkg

Clonar fuera del proyecto y utilizar el commit fijado:

```powershell
git clone https://github.com/microsoft/vcpkg.git C:\dev\vcpkg
git -C C:\dev\vcpkg checkout 0e54c56a29db185d784a3afeb864b8ca822c1866
& C:\dev\vcpkg\bootstrap-vcpkg.bat -disableMetrics
$env:VCPKG_ROOT = 'C:\dev\vcpkg'
```

Linux:

```bash
git clone https://github.com/microsoft/vcpkg.git "$PWD/../vcpkg"
git -C ../vcpkg checkout 0e54c56a29db185d784a3afeb864b8ca822c1866
../vcpkg/bootstrap-vcpkg.sh -disableMetrics
export VCPKG_ROOT="$(cd ../vcpkg && pwd)"
```

CMake instala las dependencias del manifest automáticamente en `vcpkg_installed/`.
El baseline fija las recetas y versiones; las descargas de código fuente son comprobadas
por los hashes de los puertos. La primera compilación requiere Internet y puede tardar varios
minutos por OpenSSL y Protobuf. Las herramientas portables no se versionan con Git.

## Windows / MSVC

Instalar Visual Studio 2022 actualizado con Desktop development with C++, SDK de Windows,
Git, Python y CMake 3.28+. Abrir una terminal en la raíz del repositorio:

```powershell
$env:VCPKG_ROOT = 'C:\dev\vcpkg'
.\scripts\build.ps1 -Preset windows-msvc
.\build\windows-msvc\bin\vimp-server.exe --config configs/server.json
```

Preset: Visual Studio 17 2022, arquitectura x64, triplet `x64-windows-static`, runtime estático.

## Windows / LLVM-MinGW

Usar una distribución LLVM-MinGW UCRT x64 con C++23, CMake y Ninja en PATH. El nombre del
compilador esperado es `x86_64-w64-mingw32-g++` (wrapper de Clang en esa distribución).

```powershell
$env:PATH = 'C:\dev\llvm-mingw\bin;C:\dev\cmake\bin;C:\dev\ninja;' + $env:PATH
$env:VCPKG_ROOT = 'C:\dev\vcpkg'
.\scripts\build.ps1 -Preset windows-mingw
```

El triplet de proyecto `x64-mingw-release` compila únicamente Release para evitar instalar
dos variantes durante la preparación local. Todas las dependencias, incluido el compilador
host de Protobuf, usan ese mismo triplet.

La receta local documentada en `cmake/vcpkg-ports/README.md` ajusta el enlace estático de
Protobuf en GNS. `vcpkg-configuration.json` la activa automáticamente tanto con CMake como
al ejecutar vcpkg directamente desde el manifest; no hay que editar la instalación de vcpkg.

## Linux x64

En Ubuntu 24.04, instalar herramientas de compilación y un compilador con biblioteca estándar
que admita `std::expected`:

```bash
sudo apt-get update
sudo apt-get install -y build-essential g++-14 ninja-build python3 python3-pip \
  curl zip unzip tar pkg-config autoconf automake libtool perl
# Instalar CMake >= 3.28 si no está disponible en la distribución.
export CC=gcc-14 CXX=g++-14
export VCPKG_ROOT=/ruta/a/vcpkg
bash scripts/build.sh
./build/linux/bin/vimp-server --config configs/server.json
```

Linux y MSVC tienen CI declarada en `.github/workflows/build.yml`. La validación local de esta
entrega utiliza LLVM-MinGW en Windows. Los resultados de MSVC y Linux/GCC y sus informes
están en [VALIDATION](VALIDATION.md).

## Comandos CMake equivalentes

```powershell
cmake --preset windows-mingw
cmake --build --preset windows-mingw --parallel 4
ctest --preset windows-mingw
cmake --install build/windows-mingw --prefix dist/windows-x64
```

Presets disponibles: `windows-msvc`, `windows-mingw`, `linux`. El cliente de prueba también
se compila en Linux para ejecutar las pruebas de integración del servidor.
Para compilar sin pruebas: `-DVIMP_BUILD_TESTS=OFF -DVCPKG_MANIFEST_NO_DEFAULT_FEATURES=ON`.
La instalación incluye la licencia de VIMP en la raíz, el registro de procedencia, los avisos y los archivos de la receta
de compilación con su licencia. La prueba `vimp-install-provenance-smoke` compara esos
archivos con el árbol fuente y comprueba los enlaces locales de los avisos.
En Linux se puede activar `-DVIMP_SANITIZERS=ON` para AddressSanitizer y UndefinedBehaviorSanitizer.
El [flujo de compilación](../.github/workflows/build.yml) ejecuta además esta variante sobre las pruebas nativas y el generador de estados. Para una instalación local completa de pruebas de navegador, instalar Playwright 1.59.0 en Python 3.13, ejecutar `python -m playwright install chromium --only-shell` y configurar el preset con `-DVIMP_PANEL_BROWSER_TEST=ON`. Las vistas previas NUI usan un navegador local detectado por CMake y la [variante TypeScript](SDK.md#ejemplos-nui-en-typescript) requiere también las dependencias indicadas en el SDK. Consultar los casos registrados con `ctest --preset windows-mingw -N` o el preset elegido.

## Configuración del servidor

Todos los campos son opcionales. [ServerConfig](../engine/core/config.hpp) fija los valores predeterminados y [validate](../engine/core/config.cpp) comprueba los rangos. El [ejemplo mínimo](../configs/server.json) deja algunas opciones implícitas.
Las claves desconocidas o repetidas fallan y el proceso termina con código 1. El archivo
se lee antes de inicializar la red y no admite recarga dinámica.

| Parámetro | Predeterminado | Rango y significado |
|---|---|---|
| `serverName` | VIMP Development Server | 1..64 bytes ASCII imprimibles; nombre para logs |
| `host` | 127.0.0.1 | IPv4 canónica para bind; 0.0.0.0 escucha en todas las interfaces IPv4 |
| `port` | 30120 | Entero 1..65535; puerto UDP |
| `maxPlayers` | 32 | Entero 1..1024; conexiones aceptadas, incluidas pendientes |
| `tickRate` | 30 | Entero 10..240; ticks por segundo |
| `idleTickRate` | 0 | `0` usa una cadencia fija. Para activar el reposo, elige una frecuencia de al menos 10 Hz y `snapshotRateHz`, por debajo de `tickRate` |
| `snapshotRateHz` | 10 | Entero 1..20 y hasta `tickRate`. Frecuencia máxima de envío de posiciones |
| `interestRadius` | 0 | 0 mantiene la vista común. De 1 a 5000 unidades de mundo activa [relevancia en XY](PROTOCOL.md#relevancia-por-observador). |
| `logLevel` | debug | trace, debug, info, warn, error, critical u off |
| `heartbeatIntervalMs` | 1000 | Entero 100..10000; frecuencia de PING |
| `clientTimeoutMs` | 10000 | Entero >= 3 × heartbeat y <= 60000; inactividad válida |
| `handshakeTimeoutMs` | 5000 | Entero 100..30000; plazo para CLIENT_HELLO tras aceptar transporte |
| `maxMessagesPerSecond` | 60 | Entero 4..1000; cuota por conexión y ventana fija de 1 s |
| `maxBytesPerSecond` | 16384 | Entero 256..1048576; bytes VIMP por conexión y ventana fija de 1 s |
| `abandonedVehicleMs` | 0 | 0 conserva la flota. De 1 a 86400000 ms retira la instancia tras quedar vacía. Se excluyen vehículos sin estrenar y asientos reservados. Volver a ocupar cancela el contador. La plaza configurada vuelve a estar disponible al reiniciar |
| `worldBytesPerSecond` | 0 | `0` desactiva la cuota de réplica. Valores de 2.048 a 1.048.576 reservan bytes VIMP por conexión y ventana de 1 s. Una vista indivisible mayor que la cuota puede acumular saldo y enviarse en una ráfaga [según el protocolo](PROTOCOL.md#presupuesto-de-réplica-por-conexión) |
| `resourceProfileIntervalMs` | 0 | 0 desactiva el informe periódico. De 1000 a 60000 ms habilita el perfil del gestor. |
| `startResources` | ausente | Con --resources descubre las carpetas. Una lista vacía inicia sin paquetes y una selección admite hasta ocho nombres distintos. [Dependencias](RESOURCES.md#elegir-los-recursos-de-un-servidor) |
| `resourceSettings` | objeto vacío | Hasta ocho recursos con 16 opciones cada uno. Nombres válidos de recurso y valores booleanos, números finitos o cadenas de hasta 128 bytes. |
| `resourceBudgets` | objeto vacío | Hasta ocho scripts de servidor, cada uno con al menos una [cuota de VM](SCRIPTING.md#presupuestos-de-recursos-del-dedicado). La selección se verifica al cargar el gestor. |

En los campos enteros sin signo se rechazan booleanos, flotantes, cadenas y números negativos. El servidor rechaza archivos mayores de 16 KiB y puertos fuera de rango antes de convertir
al tipo de 16 bits. No se aceptan nombres DNS, IPv6 ni direcciones IPv4 con ceros iniciales.

Las rutas de `--config` se resuelven desde el directorio de ejecución. Para usar otra carpeta,
pasar una ruta absoluta. Al ejecutar el paquete, situarse en `dist/windows-x64/`.

## Pruebas y diagnóstico

GoogleTest comprueba núcleo, configuración, protocolo, adaptador y conexiones reales por
loopback. `cli_smoke.py` ejecuta un servidor y dos clientes como procesos independientes,
comprueba solapamiento, sesiones distintas, RTT, desconexión y cierre. Usa un puerto UDP libre
de prueba en vez de ocupar el puerto de desarrollo.

Las pruebas de 0.0.2 incluyen capacidades opcionales/requeridas, reconexión del mismo cliente,
PONG retrasados y duplicados, ventana llena y caducidad. Dos casos usan los controles de
simulación de GNS: 80 ms de demora por envío y pérdida del 100 % tras el handshake. Un objeto
RAII restaura esos ajustes al terminar cada caso. No son resultados calculados sin transporte.

En 0.0.3 la prueba de procesos comprueba dos posiciones distintas de la misma entidad por
cliente. Las pruebas de integración comprueban que ambos reciben las posiciones del servidor,
que el siguiente snapshot recupera el estado tras una pérdida y que el servidor rechaza
publicaciones de posiciones desde un cliente.

- `build/<preset>/test-results.xml`: casos individuales de GoogleTest.
- `build/<preset>/protocol-test-results.xml`: protocolo, posiciones y ensamblado
  en un ejecutable independiente del transporte. Puede construirse con
  `cmake --build --preset windows-mingw --target vimp-protocol-tests` y ejecutarse
  con `ctest --preset windows-mingw -R '^vimp-protocol-tests$'`.
- `build/<preset>/storage-test-results.xml`: concurrencia, orden, cuotas y reapertura
  de SQLite en un ejecutable de prueba independiente del transporte.

### Estadísticas de red del cliente

Usa `--network-stats-ms 1000` para ver una muestra por segundo mientras la
sesión está activa. El intervalo admite 100 a 60.000 ms y `0` desactiva la
publicación. Cada línea `[NET-STATS]` incluye la sesión, las respuestas PONG
aceptadas, la última secuencia de mundo, el RTT de VIMP y el del transporte,
las tasas de datos y los bytes pendientes en cada clase de entrega.

El RTT de VIMP aparece tras la primera respuesta aceptada. Las tasas de
transporte se actualizan al completar su ventana de medición.

### Perfil del tick del dedicado

Ejecuta el dedicado con `--tick-profile 1` para obtener una línea JSON con el prefijo
`VIMP_TICK_PROFILE` al terminar normalmente. El modo predeterminado es `0`.
La toma conserva hasta los primeros 8192 ticks y registra el total de ticks por separado.
Los percentiles p50, p95 y p99 usan rango más próximo dentro de la muestra.

Con `idleTickRate` activado, el dedicado entra en reposo al arrancar sin clientes
y 250 ms después de la última detección de una conexión o sesión reservada. Vuelve
a `tickRate` al procesar la primera conexión entrante. En ambos modos sigue atendiendo el
transporte, la simulación y Lua. Cada tick de Lua recibe el tiempo transcurrido
desde el anterior, que aumenta durante el reposo.

- `work_ns` mide desde el comienzo de la iteración hasta completar el trabajo.
  Abarca la comprobación de cierre, el mundo, Lua, la red y el mantenimiento de estado
  que se ejecute en ese tick.
- `start_delay_ns` mide cuánto tardó en arrancar la iteración respecto del plazo programado.
  `finish_delay_ns` mide cuánto rebasó el fin del intervalo. Ambos valen cero cuando el
  suceso ocurre a tiempo. El plazo se compara antes de que el planificador reajuste la cadencia.
- `deadline_misses` cuenta los ticks muestreados que terminaron tarde. `work_overruns`
  cuenta aquellos cuyo propio trabajo superó el periodo aplicable a ese tick.
- `idle_tick_rate_hz`, `idle_ticks` y `rate_changes` registran la configuración de reposo,
  sus muestras y los cambios de frecuencia. `first_rate_hz` y `last_rate_hz` indican
  la cadencia en los extremos de la muestra. Los intervalos reales medios se registran
  en `mean_idle_interval_ns` y `mean_active_interval_ns`.
- `simulation_ns` mide el escenario simulado dedicado y vale cero con `--world empty`.
  `lua_ns` incluye el script independiente, si existe, y el administrador de recursos Lua.
- `receive_ns` abarca callbacks, recepción y despacho de mensajes. `sessions_ns` mide
  heartbeats, vencimientos, movimiento y posiciones de ocupantes. `replication_ns`
  mide la captura y publicación de instantáneas. Los percentiles se calculan para
  cada tramo por separado. El total también incluye mantenimiento y comprobación de cierre.
- `status_write_ns` describe los intentos periódicos completados en el hilo de
  publicación y recogidos durante la muestra. `status_writes` cuenta esos
  intentos. La duración puede superar el tiempo del tick porque se mide fuera
  del bucle central. El sueño y las publicaciones de arranque y cierre quedan
  fuera del perfil.

El [banco del dedicado](BENCHMARK_RESULTS.md#tick-completo-del-dedicado) recoge el mismo
reporte con `--tick-profile` y permite alternar `--publish-status` y `--world` manteniendo la carga.
- `build/<preset>/cli-smoke.json`: salida real de los tres procesos y sesiones observadas.
- `build/<preset>/Testing/Temporary/LastTest.log`: salida de CTest.

Si falla `CreateListenSocketIP`, comprobar dirección, puerto ocupado y políticas locales.
Si CMake no encuentra Ninja o un compilador, revisar PATH en la terminal actual. Si cambia
el compilador, utilizar un árbol de build distinto para no mezclar ABI. Si vcpkg falla,
consultar sus logs bajo `buildtrees/` antes de modificar versiones o reemplazar el transporte.

Ctrl+C solicita cierre; finalizar un proceso a la fuerza desde el sistema no ofrece la misma
garantía. Los timestamps de logs usan la hora local del sistema que ejecuta el proceso.

### Comprobación de memoria de NUI

La compilación Linux con sanitizadores de CI añade `-DVCPKG_OVERLAY_TRIPLETS="$PWD/cmake/triplets/asan"` al configurar. Activa UBSan también en la variante Debug del transporte para conservar la información de tipos necesaria en las llamadas virtuales. El trabajo detiene las pruebas ante un diagnóstico de comportamiento indefinido. La carga de archivos de interfaz usa almacenamiento propiedad del contexto de Lua. La regresión `DeliversUiOnlyToItsClientOwner` verifica la lectura al iniciar y el cierre de dos recursos.

## Repetir una compilación y actualizar dependencias

Desde la misma revisión, con las herramientas de la tabla, Ninja en PATH y dos directorios de salida nuevos, ejecutar en PowerShell desde la raíz. Guardar los hashes de ambos pares y contrastar por nombre.

```powershell
$env:SOURCE_DATE_EPOCH = git show -s --format=%ct HEAD
foreach ($dir in 'build/repro-a','build/repro-b') {
    cmake --preset windows-mingw -B $dir -DVIMP_BUILD_TESTS=OFF "-DCMAKE_EXE_LINKER_FLAGS=-Wl,--no-insert-timestamp"
    if ($LASTEXITCODE) { throw 'configure' }
    cmake --build $dir --parallel 3 --target vimp-server vimp-client
    if ($LASTEXITCODE) { throw 'build' }
    Get-FileHash "$dir/bin/vimp-*.exe"
    python -B tests/compatibility.py "$dir/bin"
    if ($LASTEXITCODE) { throw 'session' }
}
```

El enlazador omite la marca temporal PE. El directorio de dependencias se comparte por preset. La comparación cubre código compilado desde cero con la misma raíz y bibliotecas instaladas. Cambiar la ruta de origen, los símbolos, la plataforma o la cadena de herramientas requiere otra medición. La suite completa usa el preset normal con pruebas habilitadas.

Para cambiar una dependencia, registrar versión, procedencia, licencia y motivo, revisar las transitivas y actualizar el baseline de [vcpkg](../vcpkg.json) y el checkout de [CI](../.github/workflows/build.yml) juntos. Comparar las recetas locales con el nuevo puerto y conservar sus avisos. Configurar en una copia limpia, comprobar por tripleta los campos Package, Version y Port-Version de `vcpkg_installed/vcpkg/status` frente a [los avisos](../THIRD_PARTY_NOTICES.md), revisar las licencias incluidas al instalar y repetir CTest y el contrato de compatibilidad. Conservar por separado las versiones de herramientas y de los clientes SQL opcionales que resuelve el sistema.

## Arranque comprobable desde una instalación nueva

En una copia de desarrollo compilada con el preset Windows, elige una carpeta de destino nueva. En Linux usa build/linux, omite .exe y sustituye el prefijo de ejecutables por ./bin/. En MSVC añade --config Release a cmake --install. Para copiar el árbol a otro equipo usa el empaquetado con sus bibliotecas y avisos.

```powershell
cmake --install build/windows-mingw --prefix "dist/VIMP local"
Push-Location -LiteralPath "dist/VIMP local"
try {
    .\bin\vimp-resource.exe quickstart recursos piloto paired
    .\bin\vimp-resource.exe native-json "[2,1,1,3,4]"
    .\bin\vimp-server.exe --config configs/server.json --resources recursos --run-for-ms 3000
} finally {
    Pop-Location
}
```

Se esperan dos verificaciones de piloto, un valor 5 y el arranque del dedicado en 127.0.0.1 por tres segundos con el puerto UDP 30120 libre. Para probar otra vez el mismo recurso, usa check y check-client sobre recursos. quickstart exige un nombre libre. Para comprobar dos conexiones con un puerto temporal, desde la raíz del repositorio ejecuta el siguiente recorrido sobre esa instalación.

```powershell
python -B tests/cli_smoke.py --bin-dir "dist/VIMP local/bin" --config "dist/VIMP local/configs/server.json" --resources "dist/VIMP local/examples/resources" --interactive
```

El recorrido exige dos sesiones simultáneas, movimiento, ciclo de entidades, latido y desconexión limpia. Para comprobar el puerto con sus scripts y el evento de respuesta usa `python -B tests/resource_profile_smoke.py --bin-dir "dist/VIMP local/bin" --scenario "dist/VIMP local/examples/scenarios/harbor"`.

## Reproducing production checks

Use a fresh checkout of the [functional revision](BLOCK_08_EVIDENCE.md), the pinned dependency baseline and a configured Release preset. Enable browser tests and run the matching browser installation step from [CI](../.github/workflows/build.yml). Keep the preset name and output directory consistent with the platform.

```powershell
cmake --build build/windows-mingw --parallel 4
ctest --test-dir build/windows-mingw -j 1 --output-on-failure --output-junit verification.xml
cmake --install build/windows-mingw --prefix build/verification/install
python -B scripts/check_source_marks.py
python -B scripts/check_blocks.py
python -B -m unittest discover -s tests -p block_gate_test.py
```

For Windows MSVC and Linux use the matching build and CTest presets from the workflow. The platform inventories differ. Check all registered names and statuses in the XML. The native protocol cases are included in two executables, so adding the executable totals double counts those cases. The [load harness](SCALABILITY.md#paired-tick-rates) runs separately after correctness checks. Use a new output path for each series.

## Installed package smoke test

Use an empty output directory. The example checks a fresh template and both sides of the packaged harbor scenario. The compatibility harness needs a previously published, extracted release with build information.

```powershell
$root = 'build/verification/install'
$tool = "$root/bin/vimp-resource.exe"
& $tool init 'build/verification/new resources' vimp_demo
& $tool check 'build/verification/new resources'
& $tool check "$root/examples/scenarios/harbor/resources"
& $tool check-client "$root/examples/scenarios/harbor/resources"
python -B scripts/lua_reference.py --tool $tool --check
python -B tests/compatibility.py "$root/bin" --reference $env:VIMP_REFERENCE_RELEASE --out build/verification/matrix.json
```
