# Procedencia de código y dependencias de VIMP

La tabla registra material de terceros incorporado directamente al repositorio. Los
paquetes que se obtienen durante la compilación se enumeran en los
[avisos de dependencias](THIRD_PARTY_NOTICES.md) con sus licencias de distribución.

| Material incorporado | Origen y revisión de referencia | Licencia | Archivos en VIMP y cambios |
|---|---|---|---|
| Receta de compilación de GameNetworkingSockets | [`microsoft/vcpkg` en `0e54c56a29db185d784a3afeb864b8ca822c1866`](https://github.com/microsoft/vcpkg/tree/0e54c56a29db185d784a3afeb864b8ca822c1866/ports/gamenetworkingsockets) | [MIT](cmake/vcpkg-ports/LICENSE.txt) | [`cmake/vcpkg-ports/gamenetworkingsockets/`](cmake/vcpkg-ports/gamenetworkingsockets), revisión local de receta 1. Ajusta `Protobuf_USE_STATIC_LIBS` según el tipo de enlace. [Detalle](cmake/vcpkg-ports/README.md) |
| Barlow Condensed | The Barlow Project Authors, @fontsource/barlow-condensed 5.3.1 | [OFL 1.1](licenses/fonts/barlow-condensed-LICENSE.txt) | Aviso de licencia preservado para distribuciones anteriores |
| Inter | The Inter Project Authors, @fontsource-variable/inter 5.3.2 | [OFL 1.1](licenses/fonts/inter-LICENSE.txt) | Aviso de licencia preservado para distribuciones anteriores |

La [ventana opcional del SDK](docs/SDK.md#ventana-nativa-del-sdk-en-windows) utiliza Microsoft.Web.WebView2 1.0.4402.50. El preparador local comprueba el paquete y conserva su [licencia](https://www.nuget.org/packages/Microsoft.Web.WebView2/1.0.4402.50/License) junto a las bibliotecas. La instalación estándar incluye el código del anfitrión y el preparador. El operador proporciona el paquete y el runtime.

El inventario del bloque 1 y su corrección del cierre en Windows se escribieron en
VIMP con las dependencias que ya usa el proyecto. Las [condiciones de ROCLIC](LICENSE.md) se aplican al código propio de VIMP.
El material de terceros conserva las licencias de sus titulares.
Cada incorporación de código de terceros requiere
revisar la licencia aplicable al archivo, la versión y sus dependencias y conservar
los avisos correspondientes.

## Paquete portátil de Windows

La Alpha 0.1.11 incluye el anfitrión compilado, las bibliotecas redistribuibles de WebView2 y su licencia en sdk/nui/windows-x64. Requiere un runtime WebView2 instalado. Incluye un subconjunto del [paquete integrable de CPython 3.13.17 x64](https://www.python.org/downloads/release/python-31317/) para el launcher, con el aviso original en runtime/LICENSE.txt. La receta scripts/package_windows.py comprueba el SHA-256 de la descarga antes de extraer los componentes. El intérprete privado no sustituye la instalación de desarrollo.
