# Recursos del servidor

Un recurso es una carpeta con un manifiesto `resource.json` y un punto de entrada Lua.
El servidor carga las carpetas hijas de la ruta indicada con `--resources`. Para probar
el ejemplo incluido, ejecuta desde la raíz del paquete:

```powershell
.\bin\vimp-server.exe --config .\configs\server.json --resources .\examples\resources
```

```text
resources/
  orbit/
    resource.json
    main.lua
```

```json
{
  "name": "orbit",
  "script": "main.lua",
  "dependencies": []
}
```

El nombre debe coincidir con la carpeta. Empieza con una letra minúscula y admite hasta
32 caracteres ASCII, entre letras minúsculas, dígitos, guion y guion bajo. El punto de
entrada usa una base de 1 a 60 letras ASCII, dígitos, guiones o guiones bajos con extensión
`.lua`. Debe ser un archivo dentro de la carpeta del recurso. Cada manifiesto admite
hasta 4 KiB y se pueden cargar hasta ocho recursos. `dependencies` es opcional.

El cargador valida el conjunto antes de arrancar los scripts y rechaza dependencias
faltantes o circulares. Las dependencias se cargan antes de sus dependientes. Cada recurso
tiene su propia máquina virtual y accede a sus propios objetos mediante la
[API de scripting](SCRIPTING.md). La dependencia define el orden de arranque y el ciclo
de vida. Cada script conserva sus propias variables Lua.

Si falla el arranque, el servidor revierte lo que ya cargó y devuelve un error. Si falla
un recurso durante un tick, se desactivan ese recurso y sus dependientes, se liberan sus
objetos y el servidor continúa con los independientes. El cierre normal descarga los
recursos en orden inverso al de inicio.

El servidor rota los callbacks activos. Deja de empezar callbacks al alcanzar el
presupuesto aproximado de 5 ms del conjunto, aunque el último callback puede terminar
después del límite. Un recurso diferido acumula hasta 250 ms de tiempo simulado. Las
cuotas de Lua se aplican también a cada callback individual.
