# Matriz de compatibilidad de VIMP

En Windows se probaron las cuatro combinaciones de cliente y servidor de 0.1.10 y 0.1.11 con el recorrido de movimiento de tests/compatibility.py. Cada sesión recibió dos instantáneas distintas y cerró la conexión correctamente. El ensayo no cubre el intercambio de funciones exclusivas de 0.1.11.

## Evidencia reproducible por tipo de cruce

En una compilación Release con historial completo y dependencias de vcpkg ya instaladas, usa el mismo preset en los dos argumentos. Ejemplo para Windows con LLVM-MinGW.

```powershell
python -B tests/compatibility.py build/windows-mingw/bin --rebuild-reference windows-mingw --out build/windows-mingw/pairing.json
```

La opción extrae `e91b158c0b8d02afa7b14f9bc4c880f4646dc701` en un directorio temporal, compila servidor y cliente con las dependencias de la revisión candidata y verifica la versión 0.1.10. El trabajo de CI aplica el mismo cruce en `windows-msvc` y `linux` y conserva `compatibility.json`. Se comprueba que ambos ejecutables difieren de los candidatos. La prueba reconstruye una revisión histórica. Para comprobar el binario distribuido, usa `--reference RUTA` con una copia de confianza que contenga `BUILD-INFO.json` y `bin/`. Usa una ruta nueva para cada informe.

| Campo scope | Prueba |
|---|---|
| candidate-only | CTest ordinario. Una sesión de la compilación actual, sin evidencia histórica |
| cross-version | Versiones declaradas diferentes. Cuatro combinaciones, incluidas ambas direcciones |
| cross-build | Igual versión declarada con binarios distintos. Cuatro combinaciones |

El campo `reference_source` identifica una referencia compilada para el ensayo (`rebuilt`) o indicada por el operador (`external`). `--require-extensions` exige referencia y negociación observada con compresión permitida donde interviene el candidato. Úsalo para dos compilaciones con soporte de extensiones. Una observación ausente en binarios antiguos se registra como dato desconocido. La prueba valida snapshots distintos y cierre normal. No certifica cada capacidad ni autentica la procedencia de un ejecutable externo.

## Referencia histórica

A identifica la [Alpha 0.1.10 de Windows](https://github.com/ROCLIC/VIMP/releases/tag/v0.1.10-alpha), código e91b158 y etiqueta 579b94f. B identifica el desarrollo del bloque 6, instalado desde a3e0ba9. Ambos anuncian 0.1.10 Alpha. Los hashes de los artefactos y la revisión distinguen las compilaciones.

| Servidor | Cliente | Caso probado en Windows x64 |
|---|---|---|
| A | A | Sesión, movimiento solicitado al este, dos snapshots distintos, desconexión |
| A | B | Mismo recorrido, dos snapshots distintos |
| B | A | Mismo recorrido, dos snapshots distintos |
| B | B | Mismo recorrido, dos snapshots distintos |

[Primera matriz](validation/S27-compatibility.json) · [Repetición instalada](validation/S29-installed.json) · [Comprobador y condiciones](VERIFICATION_REPORT.md#s27-16). Para repetir usa una carpeta de referencia con BUILD-INFO.json y un directorio de binarios candidato. El ensayo negativo debe rechazar la versión falsa. No se deduce compatibilidad de otras funciones a partir del movimiento.

## Cruce de dos versiones públicas con desarrollo

La [Alpha 0.1.9](https://github.com/ROCLIC/VIMP/releases/tag/v0.1.9-alpha) se identifica por código df3b201 y el SHA-256 del ZIP de Windows x64 `e8f376505d5e94e532fd3a86da1a2bcb2158eb7dee840352295354fb1259845a`. Se verificó contra el digest de publicación antes de extraer los binarios y BUILD-INFO.json. El [cruce automático](validation/S30-compatibility-019.json) se reproduce con `python -B tests/compatibility.py build/windows-mingw/bin --reference VIMP-0.1.9-windows-x64 --out cruce-019.json`.

En un segundo ensayo se llamó a pair del mismo módulo para cada combinación de los tres directorios bin y se registró la salida del cliente. Cada celda indica la primera y la última coordenada X publicada por la consola para el ID que anunció Controlling entity, durante 1400 ms de movimiento hacia el este.

| Servidor y cliente | Alpha 0.1.9 | Alpha 0.1.10 | Desarrollo |
|---|---|---|---|
| Alpha 0.1.9 | 0,25 → 5,00 | 0,25 → 5,00 | 0,25 → 5,00 |
| Alpha 0.1.10 | 0,25 → 5,25 | 0,25 → 5,00 | 0,25 → 5,00 |
| Desarrollo | 0,25 → 5,00 | 0,25 → 5,00 | 0,25 → 5,00 |

[Los nueve registros](validation/S30-movement.json) muestran dos secuencias, X creciente e ID 3. Se verificó además que Y y Z permanecieran a cero y el cierre fuera limpio. El tiempo de entrega modifica el número de pasos observados. La posición mostrada puede incluir predicción local. La convergencia de las réplicas se verifica por separado en [el escenario](VERIFICATION_REPORT.md#s27-07).

## Interfaces por versión

| Área | Versión o plataforma | Estado probado y límites |
|---|---|---|
| Transporte | Protocolo 2, 32 bits base y extensiones | [Negociación](PROTOCOL.md#negociación-de-capacidades) por sesión. Si se exige una capacidad no ofrecida se rechaza el saludo. |
| Recursos | Lua 5.5.1 de B | [Referencia](LUA_API.md) para cliente, servidor y código común. Los manifiestos externos admiten la [conversión documentada](SDK.md#matriz-de-viabilidad-de-migración). |
| Natives | 1.0 y 1.1 | [length_2d](SDK.md#llamadas-desde-lua) acepta 1.0 y 1.1. La autorización depende del contexto de cada entrada. |
| Datos | Recursos esquema 1, flota esquema 2 | [SQLite y motores opcionales](RESOURCES.md#contrato-de-adaptadores-de-almacenamiento). Los respaldos se restauran sobre una base nueva. Las tablas de flota son independientes. |
| Servicios | HTTP v1 en B | [Directorio](DIRECTORY.md) y [panel](PANEL.md) con autenticación y permisos distintos. |
| Distribución | Windows y Linux x64 | Núcleo, cliente, servidor y SDK multiplataforma. Launcher y actualizador nativo de Windows. La vista previa y el editor necesitan navegador. [Pruebas por plataforma](VERIFICATION_REPORT.md#s28-18). |
| Adaptador | Simulado en A y B | Contrato propio sin verificación con el juego. [Invariantes](ADAPTER.md). |

## Contadores de fragmentos

[Resultados Windows x64 Release](validation/fragment-traffic.json). El campo compression indica negociación. Los campos queued y received describen fragmentos puestos en cola y decodificados respectivamente. Un extremo anterior sin contador aparece como null. No se presupone entrega por haber aceptado el transporte un mensaje.

Con 0.1.10 se observaron 14 fragmentos sin comprimir en la cola del servidor candidato y, en la sesión inversa, 13 recibidos sin comprimir por el cliente candidato. Con la vista previa 0.1.11 f6d5885 se observaron 13 comprimidos en la cola y 12 comprimidos recibidos en la sesión inversa. Son sesiones diferentes. Cada una mostró dos instantáneas distintas y terminó limpiamente. Las dos compilaciones que admiten compresión comparten versión declarada.

~~~powershell
python -B tests/compatibility.py build/windows-mingw/bin --reference $release010
python -B tests/compatibility.py build/windows-mingw/bin --reference $preview011 --require-extensions
~~~

Cada referencia apunta a la carpeta que contiene BUILD-INFO.json y bin. Con --require-extensions también se exige observar al menos un fragmento comprimido por extremo candidato. El cruce con 0.1.10 exige cero fragmentos comprimidos.
