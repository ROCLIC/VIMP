# Matriz de compatibilidad de VIMP

A identifica la [Alpha 0.1.10 de Windows](https://github.com/ROCLIC/VIMP/releases/tag/v0.1.10-alpha), código e91b158 y etiqueta 579b94f. B identifica el desarrollo del bloque 6, instalado desde a3e0ba9. Ambos anuncian 0.1.10 Alpha. Los hashes de los artefactos y la revisión distinguen las compilaciones.

| Servidor | Cliente | Caso probado en Windows x64 |
|---|---|---|
| A | A | Sesión, movimiento, dos snapshots distintos, desconexión |
| A | B | Mismo recorrido, dos snapshots distintos |
| B | A | Mismo recorrido, dos snapshots distintos |
| B | B | Mismo recorrido, dos snapshots distintos |

[Primera matriz](validation/S27-compatibility.json) · [Repetición instalada](validation/S29-installed.json) · [Comprobador y condiciones](VERIFICATION_REPORT.md#s27-16). Para repetir usa una carpeta de referencia con BUILD-INFO.json y un directorio de binarios candidato. El ensayo negativo debe rechazar la versión falsa. No se deduce compatibilidad de otras funciones a partir del movimiento.

| Área | Versión o plataforma | Estado probado y límites |
|---|---|---|
| Transporte | Protocolo 2, 32 bits base y extensiones | [Negociación](PROTOCOL.md#negociación-de-capacidades) por sesión. Si se exige una capacidad no ofrecida se rechaza el saludo. |
| Recursos | Lua 5.5.1 de B | [Referencia](LUA_API.md) para cliente, servidor y código común. Los manifiestos externos admiten la [conversión documentada](SDK.md#matriz-de-viabilidad-de-migración). |
| Natives | 1.0 y 1.1 | [length_2d](SDK.md#llamadas-desde-lua) acepta 1.0 y 1.1. La autorización depende del contexto de cada entrada. |
| Datos | Recursos esquema 1, flota esquema 2 | [SQLite y motores opcionales](RESOURCES.md#contrato-de-adaptadores-de-almacenamiento). Los respaldos se restauran sobre una base nueva. Las tablas de flota son independientes. |
| Servicios | HTTP v1 en B | [Directorio](DIRECTORY.md) y [panel](PANEL.md) con autenticación y permisos distintos. |
| Distribución | Windows y Linux x64 | Núcleo, cliente, servidor y SDK multiplataforma. Launcher y actualizador nativo de Windows. La vista previa y el editor necesitan navegador. [Pruebas por plataforma](VERIFICATION_REPORT.md#s28-18). |
| Adaptador | Simulado en A y B | Contrato propio sin verificación con el juego. [Invariantes](ADAPTER.md). |
