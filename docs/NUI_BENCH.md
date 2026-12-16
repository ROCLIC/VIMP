# VIMP · Comparación NUI en Windows

Se hicieron seis rondas por motor, con perfiles nuevos, orden alternado y un piloto excluido. Equipo Windows 10 Pro x64, Ryzen 5 3600. Los dos controles WinForms ocultos abrieron los mismos bytes locales en un área de 960 × 540. Siete paneles de doce filas, treinta actualizaciones de calentamiento y veinte lotes de veinticinco actualizaciones. Se verifican el ancho calculado y el último texto. [Resultados individuales y huella de la carga](validation/s14-windows.json).

| Mediana | CEF 158.0.7 vía CefSharp 158.0.70 | WebView2 159.0.4402.55 |
| --- | ---: | ---: |
| Proceso hasta primera disposición, ms | 3870,45 | 5094,94 |
| JavaScript y disposición forzada de 500 actualizaciones, ms | 279,5 | 214,5 |
| Tramo completo tras la primera disposición, ms | 513,77 | 442,065 |
| Memoria privada por ejecución, MiB | 403,72 | 265,85 |
| Máximo observado por ejecución, MiB | 426,24 | 286,84 |

La memoria suma los bytes privados del proceso y sus descendientes. Se informa la mediana de las medianas y la mediana de los máximos. El muestreo durante la carga fue de 11 a 12 lecturas por proceso raíz. La cifra puede omitir picos, memoria compartida y memoria gráfica. Se midió la disposición del DOM sin composición visible ni videojuego. La versión del motor, el perfil nuevo y el anfitrión influyen en los resultados. WebView2 es el candidato inicial para un cliente Windows por su memoria y tiempo de actualización en esta carga. CEF ofrece menor tiempo de inicio en este ensayo. La decisión de distribución queda abierta.

## Reproducción

Con Windows x64, .NET Framework 4.8, WebView2 instalado y Python 3.11 o superior con psutil 7.2.2, usa una carpeta de pruebas privada fuera del repositorio.

```powershell
python tests/nui_bench/prepare.py ..\vimp-bench
python tests/nui_bench/measure.py ..\vimp-bench --rounds 6
```

El preparador verifica los SHA-256 de cuatro paquetes NuGet y compila el anfitrión. Conserva los perfiles en la carpeta de pruebas. La última línea del medidor es el JSON. El control WebView2 usa el runtime instalado y puede variar de versión.

## Compatibilidad y distribución

En ambos motores se detectaron CSS Grid, AudioContext, WebSocket, fetch, Worker, foco, MessageChannel y Canvas 2D. Se ejecutaron cambios de DOM, cálculo de diseño y fetch. La presencia de una API no certifica todos sus usos. [CEF](https://github.com/chromiumembedded/cef/blob/master/CMakeLists.txt.in) permite otros anfitriones en Linux y macOS. El [control WebView2](https://learn.microsoft.com/en-us/microsoft-edge/webview2/) evaluado se orienta a Windows. Solo se probó Windows x64.

- Los archivos LICENSE de [CEF](https://github.com/chromiumembedded/cef/blob/master/LICENSE.txt) y [CefSharp](https://github.com/cefsharp/CefSharp/blob/master/LICENSE) establecen condiciones BSD de tres cláusulas. Conservar avisos, condiciones y exclusiones de responsabilidad en código y materiales de redistribución binaria. No atribuir respaldo a los autores. Antes de empaquetar, reunir también los avisos aplicables de Chromium y componentes incluidos.
- Se inspeccionó LICENSE.txt del [SDK WebView2 1.0.4402.50](https://www.nuget.org/packages/Microsoft.Web.WebView2/1.0.4402.50/License). Exige conservar avisos, condiciones y exclusiones. El runtime se rige por sus propios términos. Consultar la [distribución oficial](https://learn.microsoft.com/en-us/microsoft-edge/webview2/concepts/distribution). Para Evergreen, detectar la instalación y usar el instalador oficial si falta. Con la versión fija, empaquetar el runtime conforme a sus términos y mantener las actualizaciones.
- VIMP publica el código de la prueba y las mediciones. Los paquetes, runtimes, perfiles y binarios de prueba permanecen fuera del repositorio.
