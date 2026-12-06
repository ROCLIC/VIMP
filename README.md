# VIMP — VI Multiplayer Platform

Prototipo **0.0.2 Alpha** de una plataforma multijugador independiente, escrito en C++23.
Incluye servidor dedicado, cliente de consola, transporte UDP real con GameNetworkingSockets,
protocolo binario versionado y adaptador de videojuego simulado.

Esta versión establece la infraestructura. La sincronización de posiciones, el ECS, scripting,
recursos, SDK, launcher y panel administrativo están planificados en [ROADMAP](docs/ROADMAP.md).
El proyecto no incluye integración con GTA V/GTA 6 ni archivos de Rockstar.

## Probar los ejecutables ya compilados

Descarga el paquete Windows x64 desde [VIMP 0.0.2 Alpha](https://github.com/ROCLIC/VIMP/releases/tag/v0.0.2-alpha),
extráelo y abre dos terminales en la carpeta extraída. El release también incluye el código
fuente y los hashes SHA-256 de los ZIP.

En este espacio de trabajo se entrega un paquete Windows x64 en `dist/windows-x64/`.
Desde esa carpeta, abre dos terminales PowerShell:

```powershell
# Terminal 1: servidor local. Ctrl+C solicita el cierre ordenado.
.\bin\vimp-server.exe --config .\configs\server.json
```

```powershell
# Terminal 2: cliente. Ctrl+C solicita la desconexión.
.\bin\vimp-client.exe --host 127.0.0.1 --port 30120 --name PlayerOne
```

Puedes ejecutar el cliente en una tercera terminal con `--name PlayerTwo`.
Cada conexión que completa el handshake recibe un identificador diferente.
El cliente registra el RTT medido mediante PING/PONG. Es un tiempo de ida y vuelta observado
por la aplicación e incluye la espera del ciclo de ejecución.

Para una sesión automática:

```powershell
.\bin\vimp-client.exe --name PlayerOne --run-for-ms 5000
```

`--run-for-ms 0` mantiene el proceso activo hasta Ctrl+C. En el cliente, la duración empieza
cuando termina el handshake; en el servidor, cuando empieza su ciclo de ejecución.

## Compilar y ejecutar las pruebas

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
En este espacio de trabajo, `../Build-VIMP.ps1` utiliza las herramientas portables preparadas
en `work/tooling/`. Las instrucciones de instalación, versiones y diagnóstico están en
[DEVELOPMENT](docs/DEVELOPMENT.md).

## Alcance implementado

- Núcleo con inicialización, logging, reloj monotónico, ciclo de ticks y cierre RAII.
- Configuración JSON acotada y validada; valor predeterminado `127.0.0.1:30120`.
- Servidor con conexiones pendientes limitadas, handshake, sesiones, heartbeat y timeouts.
- Límites por conexión de tamaño de paquete, colas de transporte y tráfico de aplicación.
- Mensajes CLIENT_HELLO, SERVER_WELCOME, CLIENT_DISCONNECT, PING, PONG y ERROR.
- Protocolo 2 con negociación de heartbeat y desconexión reconocida; requisitos incompatibles se rechazan.
- Reconexión del mismo objeto cliente con una sesión nueva y métricas reiniciadas.
- Ventana fija de 64 PING pendientes para respuestas retrasadas, reordenadas o perdidas.
- Cliente sin GUI con sesión, RTT y desconexión reconocida por el servidor.
- IGameAdapter y MockGameAdapter con consulta y actualización real de una entidad simulada.
- Pruebas unitarias, de integración y de ejecutables en procesos separados.

Las sesiones de esta versión identifican conexiones dentro de una instancia de servidor;
todavía no son cuentas de usuario ni credenciales de autenticación. El prototipo usa conexiones
IP sin una autoridad de identidad. [SECURITY](docs/SECURITY.md) detalla las garantías y límites.

## Documentación

- [Arquitectura y dependencias](docs/ARCHITECTURE.md)
- [Protocolo binario y estados](docs/PROTOCOL.md)
- [Configuración y desarrollo](docs/DEVELOPMENT.md)
- [Seguridad](docs/SECURITY.md)
- [Hoja de ruta](docs/ROADMAP.md)
- [Evidencia de validación de esta entrega](docs/VALIDATION.md)

La configuración de CI está preparada para Windows/MSVC y Linux/GCC. Consulta el informe
de validación para distinguir las plataformas ejecutadas de las pendientes.

La versión 0.0.2 tiene **43 casos y una prueba de dos clientes verificados** en Windows con
LLVM-MinGW, Windows/MSVC y Linux/GCC. Los informes por plataforma se conservan en
`docs/validation/` y la [ejecución de referencia](https://github.com/ROCLIC/VIMP/actions/runs/47650505359)
corresponde al commit de código `a697ca7`.

La versión 0.0.2 utiliza el protocolo binario 2. Cliente y servidor 0.0.1 deben actualizarse
juntos: los paquetes del protocolo 1 se rechazan explícitamente.
