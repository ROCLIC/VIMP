# Dependencias de terceros

VIMP utiliza bibliotecas con sus propios titulares y licencias. Las dependencias se obtienen
mediante vcpkg; no se incluyen sus fuentes en el repositorio. Los paquetes binarios conservan
los textos de licencia correspondientes en `licenses/`.
[Registro de procedencia de archivos incorporados](THIRD_PARTY.md).

| Componente | Versión del baseline | Licencia declarada por vcpkg |
|---|---|---|
| GameNetworkingSockets | 1.6.1, revisión local de receta 1 | BSD-3-Clause |
| spdlog | 1.17.0#1 | MIT |
| nlohmann-json | 3.12.0#2 | MIT |
| EnTT | 4.0.0 | MIT |
| Lua | 5.5.1 | MIT |
| sol2 | 3.5.0#1 | MIT |
| SQLite | 3.54.1 | blessing |
| miniaudio | 0.11.26 | Unlicense OR MIT-0 |
| Opus | 1.6.1 | BSD-3-Clause |
| GoogleTest (pruebas) | 1.18.0 | BSD-3-Clause |
| OpenSSL | 3.5.10 | Apache-2.0 |
| Protobuf | 7.36.2#1 | BSD-3-Clause |
| Abseil | 20260107.1#4 | Apache-2.0 |
| fmt | 12.2.1 | MIT |
| utf8-range | 7.36.2 | MIT |

Los binarios LLVM-MinGW también utilizan runtimes LLVM/libc++ y mingw-w64. Sus avisos se
conservan junto al paquete. Los textos completos y sus excepciones tienen precedencia sobre
esta tabla descriptiva.

## Procedencia del incremento en desarrollo

El filtro de relevancia, la recepción por lotes y el analizador de manifiestos se
implementan en VIMP. Las bibliotecas utilizadas siguen identificadas en la tabla
y en el baseline de vcpkg.

La receta de compilación de GNS procede de microsoft/vcpkg (MIT), con un ajuste de
`Protobuf_USE_STATIC_LIBS`. Su aviso de licencia se conserva en `cmake/vcpkg-ports/LICENSE.txt`.
