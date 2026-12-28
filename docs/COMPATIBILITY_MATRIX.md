# Matriz de compatibilidad de VIMP

En Windows se probaron las cuatro combinaciones de cliente y servidor de 0.1.10 y 0.1.11 con el recorrido de movimiento de tests/compatibility.py. Cada sesión recibió dos instantáneas distintas y cerró la conexión correctamente. El ensayo no cubre el intercambio de funciones exclusivas de 0.1.11.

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
