# VIMP — VI Multiplayer Platform

[Sitio de VIMP](https://vimp-roclic.pages.dev/) · [Comunidad de VIMP](https://github.com/ROCLIC/VIMP/discussions)

> **VIMP para la comunidad · © 2026 ROCLIC.** Puedes jugar, montar servidores con los paquetes oficiales, configurar VIMP y crear y compartir tus propios recursos. Modificar, reutilizar, compilar o redistribuir el código fuente de VIMP requiere autorización previa y por escrito de ROCLIC. [Licencia y excepciones](LICENSE.md) · [Solicitar permiso](https://vimp-roclic.pages.dev/comunidad/#contacto).

[Ensayo de almacenamiento](docs/RECEIPT_CAPACITY.md) · [Recibos de compraventa](examples/roleplay/README.md#recibos-de-mi-cuenta) · [Acceso local con cuenta](docs/LAUNCHER.md#entrar-con-cuenta-local) · [Interfaz de sesión local](docs/SDK.md#interfaz-con-sesión-local) · [Personajes con cuenta verificada](examples/roleplay/README.md#personajes-de-cuentas-verificadas) · [Protocolo de invitaciones](docs/PROTOCOL.md)

[Calidad de los 15 sistemas](docs/QUALITY_SCORECARD.md) · [Resultados por fase](docs/DEVELOPMENT_PROGRESS.md#segunda-revisión-de-los-quince-sistemas) · [Plan de ingeniería](docs/ROADMAP.md#evolución-de-los-quince-sistemas) · [Validación](docs/VALIDATION.md#evolución-de-ingeniería)

**Launcher de Windows en desarrollo** · [Interfaz, servidor y consola F8](docs/LAUNCHER.md#interfaz-en-desarrollo) · [Directorio y panel de operador](docs/DIRECTORY.md). El ZIP 0.1.11 mantiene su interfaz original. El instalador de la [web oficial](https://vimp-roclic.pages.dev/descargas/) ofrece la vista previa c51638a, aún sin firma de producción.

Prototipo **0.1.11 Alpha** de una plataforma multijugador independiente, escrito en C++23.
Incluye servidor dedicado, cliente de consola, transporte UDP real con GameNetworkingSockets,
protocolo binario versionado y adaptador de videojuego simulado.

VIMP desarrolla servidores dedicados personalizados, recursos y herramientas para
comunidades de roleplay de GTA VI en PC. El mundo simulado permite construir y verificar
la infraestructura mientras se define una vía autorizada de integración con el juego.
Las etapas de la plataforma y del futuro adaptador están en la [hoja de ruta](docs/ROADMAP.md).

En la Alpha 0.1.11 puedes [probar límites Lua del servidor](docs/SDK.md), recargar interfaces NUI, [abrir la interfaz de roleplay desde el launcher de Windows](docs/SDK.md#roleplay-local-en-el-launcher), [gestionar salas de voz](docs/API.md) y [buscar operaciones del panel](docs/PANEL.md). El [ejemplo de roleplay](examples/roleplay/README.md) añade apariencia por personaje y ventas con oferta y aceptación entre jugadores autenticados que actualizan dos inventarios en una transacción. Los paquetes Alpha históricos conservan su contenido.

[ScriptGuard](docs/SCRIPTGUARD.md) protege recursos Lua con paquetes separados para servidor y cliente, licencias vinculadas a la instalación y permisos temporales firmados para trabajar sin conexión. Incluye herramientas locales para autores y administradores. El procesamiento de pagos y el servicio público quedan pendientes.

## Estado del desarrollo

Los siete primeros bloques reúnen **785 requisitos verificados**. El siguiente registro tiene 27 de 28 requisitos verificados. La integración con GTA VI para PC queda pendiente de una vía autorizada. La comunidad puede probar el mundo simulado de VIMP. [Estado y límites](docs/BLOCK_STATUS.md) · [Resultados medidos](docs/BENCHMARK_RESULTS.md).

| Quiero | Dónde empezar |
| --- | --- |
| Montar un servidor y verlo en el launcher | [Directorio](docs/DIRECTORY.md) y [panel](docs/PANEL.md) |
| Comprobar el servicio y recuperar cuentas, roles y moderación | [Guía de copias y restauración](docs/DIRECTORY_RECOVERY.md) |
| Crear un recurso para cliente y servidor | [SDK](docs/SDK.md) y [sistema de recursos](docs/RESOURCE_SYSTEM.md) |
| Evaluar la plataforma antes de abrirla al público | [Evidencias, pruebas pendientes y límites](docs/BLOCK_08_EVIDENCE.md#production-assessment) |

La **Alpha 0.1.11** permite [conectar un directorio al portal](docs/DIRECTORY.md#consultar-desde-el-portal) mediante `--catalog-origin`. También incorpora copias en caliente del directorio y las rutas de supervisión `/v1/live` y `/v1/ready`. La restauración crea una base nueva, mantiene los servidores desconectados y exige renovar las credenciales. Los paquetes **0.1.10 Alpha** corresponden a una versión anterior.


### Preparación para producción

La [guía de operación](docs/PRODUCTION_OPERATIONS.md) incluye los comandos para reproducir la recuperación, ensayar la firma y medir sesiones. Las pruebas con claves de laboratorio y redes aisladas no acreditan una identidad de producción ni capacidad por internet.

- **Recuperación entre equipos.** La [prueba de traslado](tests/directory_handoff.py) comprueba una copia sintética en Windows y Linux, con renovación de accesos antes de reactivar un servidor.
- **Distribución de Windows.** El [firmador](sdk/release_sign.cpp) admite una clave local protegida mediante DPAPI y compara los ejecutables y el manifiesto con una clave pública de confianza. La identidad de producción sigue bajo responsabilidad del operador.
- **Red.** [El analizador](tests/session_metrics.py) resume los registros de un cliente real sin incluir nombres, direcciones ni identificadores de sesión. Se distinguen las pruebas aisladas de las sesiones por internet.
- **Estabilidad.** El [ensayo del puerto](tests/dedicated_soak.py) mantiene vivo un único servidor dedicado durante varias rondas y mide su memoria residente por separado de los clientes.

Consulta el [informe de verificación](docs/VERIFICATION_REPORT.md) antes de planificar una apertura al público. El despliegue definitivo requiere comprobar los accesos, la recuperación y la carga en la infraestructura de cada comunidad.

## Probar los ejecutables ya compilados

**[Descargas oficiales para Windows x64](https://vimp-roclic.pages.dev/descargas/)** · [SHA-256 de la vista previa](https://vimp-roclic.pages.dev/archivos/VIMP-Preview-Setup-SHA256.txt)

El instalador de vista previa se llama VIMP-Preview-Setup.exe. La Alpha aún no tiene firma de producción. Verifica el archivo antes de ejecutarlo. No uses el instalador retirado. [Guía del instalador](docs/LAUNCHER.md#instalar-en-windows-x64).

Si prefieres la opción portátil, descarga el [ZIP de Windows x64](https://vimp-roclic.pages.dev/descargas/) y extráelo completo en una carpeta nueva. Abre `bin/vimp-launcher.exe` y pulsa **Probar Roleplay** en modo **Observar**. Se inicia una partida local temporal, sin registro ni compilación. El ZIP incluye el intérprete y el anfitrión de la ventana. Se necesitan .NET Framework 4.8 y WebView2 Runtime. [Requisitos y límites](docs/LAUNCHER.md).

La publicación
también incluye el paquete para Ubuntu 24.04 x64, el código fuente y las sumas SHA-256.
[VIMP 0.1.11 Alpha](https://github.com/ROCLIC/VIMP/releases/tag/v0.1.11-alpha).

Para probar el escenario del puerto en Windows, abre `Start-Puerto.cmd` en la carpeta
extraída. Después abre `bin/vimp-launcher.exe`, conecta a `127.0.0.1:30120` y elige
Observar o Caminar. [Guía del puerto para Windows y Ubuntu](https://vimp-roclic.pages.dev/puerto/).

La baliza se activa cuando hay visitantes y levanta el marcador de atraque mediante un
mensaje entre recursos Lua. Puedes ajustar su altura, velocidad y retardo en
`examples/scenarios/harbor/server.json`. El dedicado registra la entrada y salida de cada
sesión. [API Lua](docs/SCRIPTING.md).

Después de iniciar el servidor, puedes abrir `bin/vimp-launcher.exe` para conectarte
desde Windows. Introduce la dirección, el puerto y tu nombre, selecciona un modo
de juego y pulsa **Conectar**. [Launcher de Windows](docs/LAUNCHER.md).

El launcher puede consultar un [directorio de servidores](docs/DIRECTORY.md), filtrar por
nombre o dirección y copiar la entrada elegida a los campos de conexión.
El [panel web](docs/PANEL.md) permite gestionar el directorio y supervisar el proceso
del servidor dedicado local. En Linux x64, extrae el paquete de la misma publicación
y ejecuta `./bin/vimp-server --config ./configs/server.json` en Ubuntu 24.04.
Un servidor privado puede exigir [invitaciones de un solo uso](docs/INVITATIONS.md).

Desde la carpeta extraída del paquete Windows x64, abre dos terminales PowerShell.

```powershell
# Terminal 1: servidor local. Ctrl+C solicita el cierre ordenado.
.\bin\vimp-server.exe --config .\configs\server.json
```

```powershell
# Terminal 2: cliente. Ctrl+C solicita la desconexión.
.\bin\vimp-client.exe --host 127.0.0.1 --port 30120 --name PlayerOne
```

Puedes ejecutar el cliente en una tercera terminal con `--name PlayerTwo`.
Usa `--world empty` en el servidor para iniciar un mundo sin los objetos de demostración.
Añade `--world-capacity 64` para usar hasta 64 entidades con clientes 0.1.6 o posteriores.
En la rama principal, `interestRadius` activa vistas por cercanía y permite simular
hasta 1024 entidades con `--world-capacity`. [Configuración y compatibilidad](docs/PROTOCOL.md#relevancia-por-observador).
Con la frecuencia predeterminada de 10 Hz, los clientes 0.1.7 reciben menos actualizaciones
cuando el mundo está quieto y vuelven a la cadencia configurada cuando cambia.
Cada conexión que completa el handshake recibe un identificador diferente.
El cliente registra el RTT medido mediante PING/PONG. Es un tiempo de ida y vuelta observado
por la aplicación e incluye la espera del ciclo de ejecución.
Las líneas `[WORLD]` muestran el movimiento calculado por el servidor. Ambos clientes verán
la misma entidad aunque su consola la muestre en instantes distintos.
Un marcador aparece y desaparece cada dos segundos para mostrar el ciclo de vida de una entidad.
Usa `--move east`, `north`, `south` o `west` para mover a un personaje simulado en
esa dirección durante la sesión. Los observadores interpolan el movimiento confirmado por
el servidor, mientras el jugador ve una predicción local.
Usa `--drive east` para conducir un vehículo de la demo. El servidor concede el control de
cada vehículo a una sesión a la vez y conserva su última posición al desconectarse.
En la rama principal, `--demo-vehicles 2` inicia dos vehículos. Cada conductor recibe
un asiento disponible de la flota simulada. `--vehicle-db flota.sqlite` recupera las
posiciones de esa flota entre reinicios. [Flota de prueba](docs/ADAPTER.md#flota-de-prueba-y-recuperación).
Con `--interactive walk`, pulsa **E** cerca de un coche para conducir, **P** para
entrar como pasajero y **F** para salir sin cerrar la sesión. Cada coche admite tres
pasajeros además del conductor.
Para cargar los recursos de demostración, añade `--resources examples/resources` al comando
del servidor. El recurso de ejemplo mueve un objeto alrededor del origen y ambos clientes
reciben su posición. Para ejecutar un archivo suelto usa `--script examples/scripts/orbit.lua`.

Usa `--interactive walk` para moverte con el teclado o `--interactive drive` para
conducir. Pulsa `w`, `a`, `s`, `d` para cambiar de rumbo, `x` para parar y `q` para salir.
Consulta la [partida de prueba](docs/ALPHA.md) para ejecutar ambos modos en paralelo.

Para una sesión automática:

```powershell
.\bin\vimp-client.exe --name PlayerOne --run-for-ms 5000
```

`--run-for-ms 0` mantiene el proceso activo hasta Ctrl+C. En el cliente, la duración empieza
cuando termina el handshake; en el servidor, cuando empieza su ciclo de ejecución.

## Compilar y ejecutar las pruebas

Esta sección se dirige a personas con autorización escrita de ROCLIC para compilar el código fuente. Para jugar o montar un servidor basta con los paquetes oficiales.

Requisitos: Git, CMake 3.28+, Python 3.10+, vcpkg y un compilador x64 con C++23 y
`std::expected`. Hay presets para MSVC 2022 actualizado, LLVM-MinGW y Linux con GCC 14+.

Windows con Visual Studio 2022 y la carga **Desktop development with C++**:

```powershell
$env:VCPKG_ROOT = 'C:\ruta\a\vcpkg'
.\scripts\build.ps1 -Preset windows-msvc
```

Linux con GCC 14+, Ninja y vcpkg:

```bash
export VCPKG_ROOT=/ruta/a/vcpkg
export CC=gcc-14 CXX=g++-14
bash scripts/build.sh
```

El script configura, compila y ejecuta CTest. Los binarios quedan en `build/<preset>/bin/`.
Las instrucciones de instalación, versiones y diagnóstico están en
[DEVELOPMENT](docs/DEVELOPMENT.md).

## Alcance implementado

- Núcleo con inicialización, logging, reloj monotónico, ciclo de ticks y cierre RAII.
- Configuración JSON acotada y validada; valor predeterminado `127.0.0.1:30120`.
- Servidor con conexiones pendientes limitadas, handshake, sesiones, heartbeat y timeouts.
- Límites por conexión de tamaño de paquete, colas de transporte y tráfico de aplicación.
- [Transporte y sincronización](docs/NETWORKING.md) con vistas por observador, compresión, fragmentos y deltas negociados.
- Vistas autoritativas de hasta 64 entidades por observador y hasta 11 en el formato anterior.
  El mundo simulado admite hasta 1024 con relevancia espacial. La frecuencia predeterminada de publicación es 10 Hz.
- Protocolo 2 con negociación de heartbeat y desconexión reconocida; requisitos incompatibles se rechazan.
- Reconexión con sesión nueva y [reanudación negociada](docs/PROTOCOL.md#reanudación-de-una-sesión) con reserva temporal.
- Ventana fija de 64 PING pendientes para respuestas retrasadas, reordenadas o perdidas.
- Cliente sin GUI con sesión, RTT y desconexión reconocida por el servidor.
- [Adaptadores](docs/ADAPTER.md) de servidor y cliente con simulación, eventos, entrada y transformaciones.
- Registro EnTT con creación, eliminación y referencias generacionales de entidades.
- Pruebas unitarias, de integración y de ejecutables en procesos separados.

Las sesiones identifican conexiones dentro de una instancia. El modo privado exige comprobar
el nombre del jugador y su invitación antes de asignar una sesión. La conexión IP directa
emplea la configuración de transporte descrita en [Seguridad](docs/SECURITY.md).

## Novedades de la rama principal

La Alpha 0.1.11 incorpora estas mejoras. Los servicios y el SDK conservan sus requisitos propios.

- El [launcher](docs/LAUNCHER.md) admite alta y recuperación asistidas por el administrador y filtros por región.
- El [panel](docs/PANEL.md) muestra CPU y RAM por proceso y permite gestionar la lista de acceso de cada servidor privado.
- El [agente de presencia](docs/DIRECTORY.md#dos-directorios-independientes) puede anunciar el servidor en dos directorios independientes.
- En la simulación, los objetos pueden [seguir a otra entidad](docs/ADAPTER.md#server-owned-attachments). El cliente recibe el vínculo cuando ambas entidades son visibles y se negocia la extensión.

## Documentación

- [API de VIMP](docs/API.md)
- [Recursos y contrato de ejecución](docs/RESOURCE_SYSTEM.md)
- [Auditoría de entrada](docs/MASTER_AUDIT.md) y [estado de la nueva directiva](docs/BLOCK_08_CHECKLIST.md)

- [Arquitectura y dependencias](docs/ARCHITECTURE.md)
- [Protocolo binario y estados](docs/PROTOCOL.md)
- [Scripting Lua](docs/SCRIPTING.md)
- [Recursos y manifiestos](docs/RESOURCES.md)
- [SDK de recursos](docs/SDK.md)
- [Configuración y desarrollo](docs/DEVELOPMENT.md)
- [Seguridad](docs/SECURITY.md)
- [Hoja de ruta](docs/ROADMAP.md)
- [Evidencia de validación de esta entrega](docs/VALIDATION.md)

Las pruebas de cada compilación se pueden consultar en [GitHub Actions](https://github.com/ROCLIC/VIMP/actions).

Las versiones 0.0.2 a 0.0.7 comparten el protocolo 2. El cliente y el servidor acuerdan qué
capacidades usar al conectarse.
