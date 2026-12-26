# Publicar y mantener el portal de VIMP

La [web oficial de VIMP](https://vimp-roclic.pages.dev/) se sirve en HTTPS desde el proyecto `vimp-roclic` de Cloudflare Pages. El equipo de ROCLIC publica directamente la carpeta `dist/cloudflare`. El despliegue es independiente de la publicación de código y de la web anterior.

## Qué contiene la web

- Las tres páginas originales de `website/` conservan las imágenes, fuentes, estilos, controles y rutas de inicio, puerto y avances. El generador adapta los enlaces y añade el sexto bloque.
- `scripts/portal/content.py` organiza descargas, servidores, creación de servidor, desarrolladores, tecnología, novedades, comunidad y presentación. El catálogo de archivos históricos procede de `docs/validation/S28-releases.json`. Cada enlace histórico se conserva en su versión original.
- `scripts/portal/build.py` genera la biblioteca desde los documentos públicos de la raíz y de `docs/`, el ejemplo de roleplay y las instrucciones del port. Excluye la lista del bloque pendiente. Las evidencias JSON, CSV y PNG se alojan en el portal. Los informes de texto y XML se consultan en el repositorio.
- La [Alpha 0.1.10](https://vimp-roclic.pages.dev/descargas/) incluye el launcher de Windows. Los cuatro archivos vigentes se sirven desde `/archivos/` tras comprobar sus SHA-256. Las guías de desarrollo cubren también cambios posteriores.

## Preparar el entorno

Desde la raíz del proyecto, usa Python 3.13, Node.js con npm y Chromium. Estos comandos preparan un entorno local en Windows.

```powershell
python -m venv build/portal-env
.\build\portal-env\Scripts\Activate.ps1
python -m pip install -r scripts/portal/requirements.txt playwright==1.59.0
python -m playwright install chromium
```

En Linux activa el entorno con `source build/portal-env/bin/activate`. Si ya tienes Chromium puedes definir `VIMP_BROWSER` con la ruta de su ejecutable. La descarga inicial de paquetes requiere acceso a las versiones públicas. Las siguientes compilaciones comprueban las copias de `build/portal-packages`.

## Revisar cambios antes de publicar

```powershell
python -B scripts/portal/build.py
python -B scripts/portal/verify.py
python -m http.server 8844 --bind 127.0.0.1 --directory dist/cloudflare
```

Abre `http://127.0.0.1:8844/` y finaliza el servidor con Ctrl+C. El verificador comprueba títulos, identificadores, metadatos, enlaces, destinos del buscador y sitemap. El servidor local sirve los archivos estáticos. Las redirecciones y las cabeceras se comprueban en Cloudflare.

Para añadir una guía, crea un Markdown público con título propio en `docs/`. Se integra automáticamente en «Más guías». Para elegir la categoría, añade su nombre de archivo sin extensión a `GROUPS`. Revisa los cambios antes de publicar y mantén cualquier material privado fuera de los directorios de entrada. El generador vuelve a calcular los índices y solo escribe los archivos modificados. Si detecta archivos sobrantes, conserva esa carpeta como copia y compila en una carpeta limpia.

Para una versión nueva, comprueba los artefactos publicados, actualiza la versión y sus cuatro hashes en `release.py`, conserva los registros históricos y revisa las referencias a la Alpha en plantillas, guías y páginas de descarga. No anuncies paquetes que todavía no se hayan publicado.

## Actualizar producción con una orden

Solo el responsable autorizado necesita entrar en Cloudflare. Si la sesión ha caducado, ejecuta la siguiente orden y aprueba el acceso en el navegador oficial.

```powershell
npx --yes wrangler@4.177.0 login --scopes account:read user:read pages:write
```

Una vez revisados los cambios, inicia la publicación desde la raíz.

```powershell
python -B scripts/portal/publish.py
```

La orden compila, comprueba los archivos, sube la carpeta al proyecto existente con la rama de producción `main` y ejecuta los controles públicos y de navegador. Con Wrangler instalado localmente se admite `--wrangler ruta/al/bin/wrangler.js`. Un fallo posterior a la subida exige revisar la versión activa. Para restaurar una copia anterior comprobada, vuelve a publicar su carpeta mediante [carga directa en Pages](https://developers.cloudflare.com/pages/get-started/direct-upload/). El ZIP debe contener `index.html` en su raíz, junto con `_headers` y `_redirects`. Nunca subas el repositorio completo, el entorno de Python ni la configuración de Wrangler.

Para repetir las comprobaciones de internet sin publicar, usa la carpeta que corresponda al despliegue actual.

```powershell
python -B scripts/portal/verify.py --live --browser
```

## Directorio y servicios

El [directorio de VIMP](DIRECTORY.md) requiere una instancia operativa con anuncios vigentes para ofrecer un listado común. El portal acepta una captura JSON local o una URL HTTPS de confianza terminada en `/v1/servers`, sin parámetros ni credenciales. El operador debe permitir el GET público desde el origen de VIMP mediante CORS. Se admiten hasta 500 entradas y 1 MiB por consulta. Los contadores corresponden a la respuesta del operador. El portal estático nunca debe contener claves del agente, sesiones de administración ni bases de datos de jugadores.

## Buscadores y dominio

El mapa público está en [sitemap.xml](https://vimp-roclic.pages.dev/sitemap.xml). La propiedad de prefijo de URL de VIMP se verificó en [Google Search Console](https://search.google.com/search-console/) mediante la etiqueta HTML de la portada el 26 de diciembre de 2026. Mantén la etiqueta al publicar. El generador conserva la de la plantilla anterior y el verificador comprueba que la etiqueta adicional aparezca una sola vez en la portada de producción. Consulta el informe Sitemaps para revisar el estado de lectura del mapa y la inspección de URLs para conocer la indexación de cada página. [Enviar un sitemap](https://developers.google.com/search/docs/crawling-indexing/sitemaps/build-sitemap) facilita el descubrimiento y no garantiza la indexación ni el orden de resultados.

Si se incorpora un [dominio personalizado](https://developers.cloudflare.com/pages/configuration/custom-domains/), vincúlalo al proyecto existente, comprueba el certificado y utiliza `--origin https://dominio` en `build.py` y `verify.py`. Actualiza el origen predeterminado de ambos scripts y los enlaces públicos antes de volver a usar la publicación automática. Revisa también el permiso CORS del directorio y la propiedad del buscador.
