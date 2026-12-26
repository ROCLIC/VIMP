# ROCLIC
"""Public guide collections and editorial copy for the Spanish portal."""
import json
from html import escape

GROUPS = {
    "Primeros pasos": "README ALPHA LAUNCHER DIRECTORY INVITATIONS PANEL ROLEPLAY",
    "Crear y programar": "DEVELOPMENT SDK INTERFACES LUA_API SCRIPTING RESOURCES NUI_BENCH",
    "Motor y red": "ARCHITECTURE ADAPTER PROTOCOL SECURITY SCENARIOS SCALABILITY BENCHMARK_RESULTS",
    "Versiones y decisiones": "CHANGELOG ROADMAP COMPATIBILITY_MATRIX TECHNICAL_DEBT ARCHITECTURE_DECISIONS TECHNICAL-AUDIT COMPETITIVE_MATRIX IMPLEMENTATION_PLAN",
    "Pruebas y seguimiento": "VALIDATION VERIFICATION_REPORT BLOCK_STATUS BLOCK_01_CATALOG BLOCK_01_CHECKLIST BLOCK_02_CHECKLIST BLOCK_03_CHECKLIST BLOCK_04_CHECKLIST BLOCK_05_CHECKLIST BLOCK_06_CHECKLIST DEVELOPMENT_PROGRESS NEXT_ACTIONS",
    "Contribuir": "AGENTS THIRD_PARTY THIRD_PARTY_NOTICES PORT",
}

MENU = {
    "descargas": "Descargas", "servidores": "Servidores", "crear-servidor": "Crear servidor",
    "desarrolladores": "Desarrolladores", "documentacion": "Documentación",
    "tecnologia": "Tecnología", "novedades": "Novedades", "comunidad": "Comunidad y soporte",
    "acerca": "Acerca de VIMP",
}


def links(items):
    return '<div class="guides">' + "".join(
        f'<a href="/{path}/">{escape(label)} →</a>' for path, label in items.items()) + '</div>'


def versions(root):
    rows = []
    for item in json.loads((root / "docs/validation/S28-releases.json").read_text()):
        tag = item["tag"]
        choices = []
        for name in item["assets"]:
            label = next((text for key, text in (("windows", "Windows"), ("linux", "Linux"),
                ("SHA256", "SHA-256"), ("source", "Código")) if key in name), name)
            choices.append(f'<a class="more" href="https://github.com/ROCLIC/VIMP/releases/download/{tag}/{name}">{label}</a>')
        rows.append(f'<li><strong>{item["version"]} Alpha</strong><div class="links">{"".join(choices)}</div></li>')
    return '<ol class="versions">' + "".join(rows) + '</ol>'


# ROCLIC
def sections(root):
    return {
        "descargas": ("Descarga <em>VIMP</em>", "Alpha 0.1.10 para Windows y Ubuntu. Prueba el puerto simulado en tu equipo, sin instalar GTA VI.", r'''
<div class="actions"><a class="btn main" href="/archivos/VIMP-0.1.10-windows-x64.zip">Windows x64 · ZIP</a><a class="btn" href="/archivos/VIMP-0.1.10-linux-x64.tar.gz">Ubuntu 24.04 x64 · TAR.GZ</a></div>
<div class="links"><a href="/archivos/VIMP-0.1.10-SHA256SUMS.txt">Sumas SHA-256</a><a href="/archivos/VIMP-0.1.10-source.zip">Código de la Alpha</a><a href="#historial">Todas las versiones</a></div>
<section><h2>Antes de abrir el puerto</h2><p>El ZIP de Windows incluye el launcher en <code>bin\vimp-launcher.exe</code>. Extrae la carpeta completa. En Ubuntu usa el servidor y el cliente de terminal. Para una sesión local basta un equipo x64 con el puerto UDP 30120 disponible. Los servicios opcionales de directorio y administración requieren Python 3.10 o posterior.</p>
<p>Descarga también las sumas y compara el resultado del paquete elegido. Si los valores difieren, descarta esa copia. En PowerShell utiliza</p>
<pre><code>Get-FileHash .\VIMP-0.1.10-windows-x64.zip -Algorithm SHA256</code></pre>
<p>En Ubuntu ejecuta desde la carpeta que contiene el archivo y la lista de sumas</p>
<pre><code>sha256sum --ignore-missing -c VIMP-0.1.10-SHA256SUMS.txt</code></pre>
<p>Para actualizar, conserva una copia de configuración, recursos y bases de datos. Prueba la nueva versión en otra carpeta antes de cambiar tu instalación.</p>
<div class="guides"><a href="/puerto/">Instalar y conectar →</a><a href="/puerto/#ayuda">Resolver problemas →</a><a href="/documentacion/changelog/">Cambios por versión →</a></div></section>
<section id="historial"><h2>Archivo de versiones</h2><p>Los paquetes históricos conservan sus archivos y requisitos originales. El primer registro del historial, 0.0.1, carece de descarga pública.</p>''' + versions(root) + '</section>'),
        "servidores": ("Buscar <em>servidores</em>", "Consulta un directorio VIMP de tu comunidad o abre el launcher para conectar por IPv4 y puerto.", '''
<section id="directorio"><h2>Directorio de VIMP</h2><p>El portal todavía no tiene un directorio público central conectado. Puedes consultar una dirección HTTPS de confianza que permita consultas desde esta web, o abrir una respuesta JSON de <code>/v1/servers</code> guardada en tu equipo.</p>
<form id="directory"><label>URL pública del directorio<input name="endpoint" type="url" placeholder="https://…/v1/servers" required></label><button class="btn main">Consultar</button></form>
<label class="file">Importar listado local <input type="file" id="import" accept=".json,application/json"></label>
<div class="filters"><label>Nombre o dirección<input id="query" type="search" placeholder="Buscar servidor"></label>
<label>Idioma<select id="language"><option value="">Todos</option></select></label>
<label>Categoría<select id="category"><option value="">Todas</option></select></label>
<label>Plazas<select id="slots"><option value="">Todas</option><option value="open">Con plazas</option><option value="busy">Con jugadores</option></select></label></div>
<p id="directory-status" role="status">Sin fuente seleccionada. Los archivos importados son capturas y pueden estar desactualizados.</p>
<div id="listings"></div><noscript>Activa JavaScript para consultar el listado o usa el launcher.</noscript></section>
<section><h2>Conectar o anunciar</h2><p>En el launcher escribe tu nombre, la IPv4 y el puerto del servidor. Elige Observar o Caminar y pulsa Conectar. Para el puerto local usa 127.0.0.1 y 30120.</p><p>Para anunciar tu servidor, da de alta su dirección en el directorio y configura el agente de presencia. Mantén la credencial del agente fuera de esta página.</p>''' + links({"documentacion/directory":"Publicar un servidor","documentacion/launcher":"Conectar y guardar favoritos","documentacion/invitations":"Acceso por invitación"})+'</section>'),
        "crear-servidor": ("Crea tu <em>servidor</em>", "Arranca el puerto en tu PC y comprueba la conexión antes de invitar a tu comunidad.", r'''
<section><h2>Primera sesión</h2><ol class="steps"><li>Descarga la <a class="more" href="/descargas/">Alpha para tu sistema</a>. En Windows extrae el ZIP y abre <code>Start-Puerto.cmd</code>. En Ubuntu descomprime el paquete y entra en su carpeta.</li>
<li>En Ubuntu arranca el mundo del puerto con los recursos incluidos.<pre><code>./bin/vimp-server --world empty --config examples/scenarios/harbor/server.json --resources examples/scenarios/harbor/resources</code></pre></li>
<li>Con la consola abierta, sigue la <a class="more" href="/puerto/#windows">guía de Windows</a> o la <a class="more" href="/puerto/#ubuntu">guía de Ubuntu</a>. Conecta dos clientes con nombres distintos y observa la baliza.</li></ol></section>
<section><h2>Red y administración</h2><p>Usa la dirección local hasta validar el funcionamiento. El servidor lee la configuración al arrancar. Si no responde, compara el puerto del cliente con el del JSON activo y revisa la consola y las reglas UDP. El directorio y el panel son servicios separados. Protege las claves y restringe los accesos antes de abrir una instancia a otros equipos.</p>''' + links({"documentacion/development":"Configuración del dedicado","documentacion/panel":"Panel y permisos","documentacion/resources":"Recursos y persistencia","documentacion/security":"Seguridad","documentacion/directory":"Agente de presencia","puerto/#ayuda":"Resolver fallos"}).replace('#ayuda/','#ayuda')+'</section>'),
        "desarrolladores": ("Desarrolla <em>con Lua</em>", "Crea un recurso, separa el cliente del servidor y añade una interfaz web. Estos ejemplos usan el SDK de la rama de desarrollo.", r'''
<section><h2>Tu primer recurso</h2><p>Tras <a class="more" href="/documentacion/development/">compilar e instalar la rama de desarrollo</a>, abre PowerShell en la carpeta de instalación. Elige un nombre nuevo.</p>
<pre><code>.\bin\vimp-resource.exe quickstart recursos piloto paired
.\bin\vimp-resource.exe check recursos
.\bin\vimp-resource.exe check-client recursos</code></pre>
<p>El SDK crea <code>recursos/piloto</code> con el manifiesto <code>resource.json</code> y scripts para ambos contextos. La comprobación inicial ejecuta diez ticks por lado. Conserva las decisiones de juego y el acceso a datos privados en el servidor.</p>
<h3>Prueba una llamada nativa</h3><p>En un script Lua, solicita la versión 1.1 de la función de longitud. El resultado esperado es 5.</p>
<pre><code>local length, err = native.call(2, 1, 1, 3, 4)
-- length = 5</code></pre></section>
<section><h2>De un evento a una interfaz</h2><p>Declara los permisos mínimos, registra los temas de red y valida cada mensaje en el dedicado. Para una interfaz NUI combina HTML, CSS y JavaScript en el recurso y comprueba el intercambio con el cliente Lua en la vista previa.</p>''' + links({"documentacion/sdk":"SDK y ejemplos NUI","documentacion/lua-api":"API Lua","documentacion/scripting":"Eventos, comandos y exports","documentacion/resources":"Manifiestos y dependencias","documentacion/interfaces":"Contratos disponibles","documentacion/roleplay":"Ejemplo de roleplay"})+'</section>'),
        "tecnologia": ("Dentro <em>de VIMP</em>", "El servidor decide qué acciones acepta. Cada cliente recibe la parte del mundo simulado que necesita para su sesión.", '''
<section><h2>El recorrido de un movimiento</h2><ol class="steps"><li>El cliente y el servidor negocian capacidades del protocolo 2 sobre UDP. La sesión vincula al jugador con su entidad.</li><li>El servidor valida la secuencia, el asiento y los permisos. Los recursos Lua disponen de cuotas y permisos propios.</li><li>La sincronización selecciona las entidades por observador y envía el estado. El cliente interpola el entorno y corrige su predicción con los mensajes del servidor.</li></ol></section>
<section><h2>Mediciones con bots</h2><p>Con 500 clientes locales, la mediana del p95 del tick pasó de 9,93 a 8,05 ms en las series de ocho segundos. Con 1.024, el control aislado de veinte segundos bajó de 24,63 a 19,24 ms. La latencia de ida y vuelta varió en ambas direcciones. Estos ensayos no certifican aforo en internet.</p>''' + links({"documentacion/architecture":"Módulos y procesos","documentacion/protocol":"Protocolo y voz","documentacion/scenarios":"Inspector de sesiones","documentacion/benchmark-results":"Mediciones reproducibles","documentacion/security":"Permisos y controles","documentacion/adapter":"Integración futura"})+'</section>'),
        "novedades": ("Novedades <em>de VIMP</em>", "Sigue las entregas públicas y los cambios que todavía se prueban en la rama de desarrollo.", '''
<section><p class="eyebrow">25 de diciembre de 2026 · Desarrollo</p><h2>Seis bloques verificados</h2><p>El sexto bloque reúne 104 requisitos. Incluye un inspector gráfico de sesiones, presupuestos de Lua por recurso y mejoras de selección de entidades. Se corrigieron la instalación de avisos de licencia y la sincronización de la prueba del panel.</p><a class="more" href="/desarrollo/">Explorar los seis bloques →</a></section>
<section><p class="eyebrow">13 de diciembre de 2026 · Descarga pública</p><h2>Alpha 0.1.10</h2><p>El puerto reacciona a la entrada y salida de jugadores. Los recursos envían mensajes tipados a sus dependencias directas. La descarga de Windows incluye el launcher.</p>''' + links({"descargas":"Paquetes y versiones","documentacion/changelog":"Historial de cambios","documentacion/roadmap":"Hoja de ruta","documentacion/compatibility-matrix":"Compatibilidad comprobada"})+'</section>'),
        "comunidad": ("Comunidad <em>y soporte</em>", "Comparte tu proyecto de roleplay, pide ayuda o informa de un problema reproducible.", '''
<div class="actions"><a class="btn main" href="https://github.com/ROCLIC/VIMP/discussions">Comunidad de VIMP ↗</a><a class="btn" href="https://github.com/ROCLIC/VIMP/issues/new">Reportar un fallo ↗</a></div>
<section><h2>Preguntas frecuentes</h2><div class="faq"><details open><summary>¿Necesito instalar GTA VI?</summary><p>La Alpha funciona con un mundo simulado independiente. La integración con GTA VI en PC es un objetivo futuro.</p></details><details><summary>¿Por qué no aparece mi servidor?</summary><p>La conexión directa no requiere publicación. Para figurar en un directorio hace falta un registro público y una señal de presencia vigente.</p></details><details><summary>¿Por qué falta una función del SDK?</summary><p>Confirma la versión y la revisión. La rama de desarrollo contiene cambios posteriores a la Alpha publicada.</p></details></div></section>
<section><h2>Cómo pedir ayuda</h2><p>Indica sistema operativo, versión, revisión si la conoces, pasos mínimos, resultado esperado y mensaje exacto. Oculta contraseñas, invitaciones, tokens y datos personales antes de compartir capturas.</p>''' + links({"puerto":"Ayuda de instalación","servidores":"Buscar servidores","documentacion/compatibility-matrix":"Consultar compatibilidad"})+'</section>'),
        "acerca": ("Acerca <em>de VIMP</em>", "VIMP es un proyecto independiente de ROCLIC para crear servidores y comunidades de roleplay con un objetivo futuro de integración en GTA VI para PC.", '''
<section><h2>Del primer cliente al puerto</h2><p>Las primeras versiones probaron sesiones, posiciones y vehículos en un mundo simulado. Después llegaron los recursos Lua, las herramientas para administradores y un escenario compartido en el puerto. La Alpha permite observar cómo responden los objetos cuando se conecta otra persona.</p>
<p>La rama de desarrollo amplía esa base con herramientas de diagnóstico, persistencia y pruebas entre versiones. El adaptador mantiene la lógica del servidor separada de cualquier integración futura con el juego.</p></section>
<section><h2>Cómo trabajamos</h2><p>Publicamos resultados con sus condiciones de ensayo, documentamos las decisiones y distinguimos las funciones disponibles de los objetivos pendientes.</p>''' + links({"novedades":"Historia de las versiones","documentacion/architecture-decisions":"Decisiones técnicas","documentacion/technical-debt":"Límites actuales","comunidad":"Participar"})+'</section>'),
    }
# ROCLIC
