# Interfaces de VIMP en desarrollo

El identificador de compilación sigue siendo 0.1.10 Alpha. Para reproducir este inventario usa la rama de desarrollo del bloque 6 y registra la revisión de Git junto a la versión. La descarga publicada tiene su propia [validación](VALIDATION.md). El estado de una familia se aplica a sus entradas salvo las restricciones de contexto, permisos o negociación indicadas en la referencia.

| Interfaz | Estado y comportamiento | Contrato verificable |
|---|---|---|
| Servidor y cliente | Implementados para Windows y Linux. Inician o reciben sesiones UDP. Entradas y temporizadores bajo control del servidor. | [Configuración y arranque](DEVELOPMENT.md#configuración-del-servidor), [prueba de procesos](../tests/cli_smoke.py) |
| Red v2 | 26 tipos de mensaje implementados. La negociación determina cuáles se pueden utilizar. La voz tiene tramas propias y requiere habilitación. | [Tamaños y dirección](PROTOCOL.md#mensajes), [voz](PROTOCOL.md#extensión-de-voz-de-vimp) |
| Integración C++ | Server, Client y EntityStore operativos en el hilo de aplicación. IGameAdapter se ejecuta con el mundo simulado. Recompilar con las cabeceras de la misma revisión. La integración con GTA VI queda pendiente. | [Propiedad y ciclo](ARCHITECTURE.md), [contrato de adaptación](ADAPTER.md), [operaciones](../adapters/interface/game_adapter.hpp) |
| Recursos y perfiles | Gestor de servidor y de cliente implementados. Selección, dependencias, permisos y fallos por rama. Cuotas adicionales del operador en el dedicado. | [Manifiesto](RESOURCES.md), [límites](SCRIPTING.md#presupuestos-de-recursos-del-dedicado) |
| Lua | 64 símbolos publicados por el binario de esta rama. Funciones implementadas según el contexto indicado en cada firma. El anfitrión puede denegar operaciones. | [Referencia generada con ejemplos](LUA_API.md), [validación](../tests/lua_reference.py) |
| Natives 1.x | Implementadas runtime_name 1.0, length_2d 1.1 y owned_exists 1.0. Esta última requiere servidor, permiso world y objeto propio. | [Llamada y errores](SDK.md#registro-de-funciones-nativas) |
| SDK y migración | Creación, comprobación, perfilado, análisis y conversión local disponibles. Compatibilidad parcial con convenciones de scripts externos. | [Herramientas](SDK.md), [casos de migración](SDK.md#matriz-de-viabilidad-de-migración) |
| NUI | Vista previa independiente y [canal del cliente local](SDK.md#interfaz-con-sesión-local) en navegador externo. Requiere un recurso autorizado y activación explícita del puente. | [API del puente](SDK.md#puente-local-de-prueba), [prueba](../tests/nui_bridge_smoke.py) |
| Persistencia | API asíncrona de recursos y SQLite de serie. PostgreSQL, MySQL y MariaDB requieren compilación específica. Las operaciones dependen de permiso, motor y cuota. | [Esquema, diagnósticos y restauración](RESOURCES.md#contrato-de-adaptadores-de-almacenamiento) |
| HTTP v1 | Directorio, jugadores y administración implementados. Credenciales independientes y mutaciones de administración sujetas a permisos. | [Listado y publicación](DIRECTORY.md#api-pública-v1), [jugador](DIRECTORY.md#sesiones-de-jugador-de-la-api-v1), [operador](PANEL.md#operaciones-http-del-panel-en-desarrollo) |
| Distribución y launcher | Herramientas de paquetes de recursos y conexión desde Windows implementadas. Actualización firmada y reversión ensayadas en canal de pruebas. | [Paquetes](SDK.md#distribución-independiente), [launcher](LAUNCHER.md) |

## Probar un cambio de contrato

Desde el repositorio con el preset compilado, ejecuta estos controles antes de actualizar las referencias. En Linux sustituye el preset y usa el ejecutable sin extensión. La comprobación del navegador requiere el entorno de [desarrollo](DEVELOPMENT.md).

```powershell
python -B scripts/lua_reference.py --tool build/windows-mingw/bin/vimp-resource.exe --check
ctest --preset windows-mingw -R '^vimp-(sdk-quickstart|sdk-reference|migrated-resource-smoke|resource-storage-smoke|nui-bridge-smoke|directory-contract|panel-browser)$' --output-on-failure
```

El primer comando compara el catálogo vivo y la documentación generada. Las pruebas crean un recurso, verifican su referencia, convierten scripts, comprueban persistencia y ejercitan el puente, el directorio y la administración. En el [ejemplo de migración](../tests/migrated_resource_smoke.py) la petición con valor 21 debe recibir 42. Los cambios de precio pasan de 7 a 19. Ante un informe de revisión inspecciona las declaraciones y permisos antes de ejecutar el recurso convertido.

Si cambia una familia, actualizar el contrato y el ejemplo enlazados, comprobar las pruebas de esa familia y repetir la suite completa. Diferenciar la revisión de desarrollo de la entrega que recibe el usuario.
