# Aceptación del bloque 7

26 de diciembre de 2026 · [Lista de requisitos](BLOCK_07_CHECKLIST.md) · [Revisión funcional](https://github.com/ROCLIC/VIMP/commit/149d6b3336eac4ff6816a91d7c23f49254cbc111)

## Orden y reproducción

La [auditoría inicial y la corrección del foco](VERIFICATION_REPORT.md#entrada-del-bloque-07) cubren las fases 0 y 1. Las pruebas siguientes se ejecutaron en Windows Release con LLVM MinGW, Python 3.13 y Chromium. El [ejecutor](../tests/acceptance.py) asigna cada nombre de CTest a una sola fase. Se usaron los intervalos 2, 3–12, 13–15, 16, 17 y 18 con destinos nuevos. Los perfiles y controles adicionales se intercalaron después de la fase correspondiente. La comparación final es la fase 19. Se conservan [horas UTC y duración de cada caso](validation/S31-phases.json).

Para repetir toda la batería de Windows, configura primero [las herramientas de desarrollo](DEVELOPMENT.md), incluidas las pruebas de navegador. Desde la raíz y con una revisión limpia, usa un destino nuevo para cada salida.

```text
cmake --build build/windows-mingw --parallel 4
cmake --install build/windows-mingw --prefix build/block07/install
python -B tests/acceptance.py --build build/windows-mingw --out build/block07/replay
python -B tests/compatibility.py build/block07/install/bin --reference RUTA_ALPHA --out build/block07/replay-compat.json
```

La compilación incremental encontró todos los objetivos al día. El cambio funcional solo afecta a pruebas Python. La revisión remota compila por separado. Las pruebas de GoogleTest se agrupan por ejecutable. En particular, `vimp-tests` ejecuta juntos los contratos de las fases anteriores, voz y casos defensivos. La fase 11 completa el recorrido con invitaciones. No se deshabilitaron casos ni se cambió el registro CTest.

## Motor

| Fase | Código y pruebas | Condición comprobada |
|---|---|---|
| 2 | [Protocolo](../engine/protocol/protocol.cpp), [versiones y paquetes](../tests/protocol_tests.cpp), [compatibilidad](../tests/compatibility.py) | Negociación y rechazo de mensajes inválidos. En los [cuatro cruces](validation/S31-compat.json) de la instalación actual con 0.1.10 se reciben dos instantáneas por pareja. |
| 3 | [Ensamblado](../engine/synchronization/world_assembly.cpp), [propiedades](../tests/state_properties.cpp), [escenarios](../tests/scenario_smoke.py) | Reconstrucción de vistas tras cambios, validación de fragmentos y conservación del estado válido. Se contrastan predicción y réplica con resultados esperados. |
| 4 | [Entidades](../tests/entity_tests.cpp), [flota](../tests/vehicle_fleet_smoke.py), [asientos](../tests/vehicle_seating_smoke.py), [sesiones](../tests/network_tests.cpp) | Creación y retirada, identificadores reciclados, conductor y pasajeros, pérdida de conexión, reasignación, reclamaciones concurrentes y control de luces. |
| 5 | [Runtime](../engine/scripting/script_runtime.cpp), [scripts](../tests/script_tests.cpp), [perfiles](../tests/resource_profile_smoke.py) | VM de cliente y servidor, límites por recurso, fallo y recarga explícita. El watchdog interrumpe tareas fuera de presupuesto. |
| 6 | [Gestor](../engine/resources/resource_manager.cpp), [migración](../tests/migrated_resource_smoke.py) | El ejemplo migrado ejecuta comandos de ambos lados, evento local y de ida y vuelta, lectura y escritura y cambios de precio de 7 a 19. El alcance es el [subconjunto documentado](SDK.md#migración-local-de-recursos-lua). |
| 7 | [Registro](../engine/natives/registry.hpp), [contratos](../tests/native_tests.cpp), [SDK](../tests/sdk_quickstart.py) | Extensión versionada, control de contexto y permisos, plantillas, referencia y editor. |
| 8 | [Puente](../sdk/nui/bridge.js), [integración](../tests/nui_bridge_smoke.py), [demostración](../tests/nui_demo_smoke.py) | Vista previa, tipos, mensajes y ciclo de vida entre interfaz y recurso. |
| 9 | [Almacén](../engine/resources/resource_database.cpp), [persistencia](../tests/resource_storage_smoke.py), [flota](../tests/vehicle_position_store_tests.cpp) | Recuperación tras reinicio, aislamiento, migraciones y rechazo de filas corruptas. Los contratos de otros motores se verifican en CI. |
| 10 | [Mezcla](../engine/voice/mixer.hpp), [códec](../tests/voice_tests.cpp), [sesiones](../tests/network_tests.cpp) | Tramas sintéticas, proximidad, radio, canal privado, revocación, cuota, reanudación y reproducción. No se certifican dispositivos físicos. |
| 11 | [Invitaciones](../tests/invite_smoke.py), [red](../tests/network_tests.cpp), [seguridad](SECURITY.md) | Autorización de entrada, credenciales de reanudación repetidas o caducadas, paquetes malformados y control por asiento. Las defensas se miden en el servidor autoritativo simulado. |

## Operación y desarrollo

| Fase | Recorrido | Evidencia |
|---|---|---|
| 12 | Alta de instancia, actualización del directorio, búsqueda, cuenta, invitación, conexión y actualización | [Directorio](DIRECTORY.md), [launcher Windows](../launcher/windows_main.cpp), [conexión](../tests/launcher_connect.py) y [actualización](../tests/launcher_update.py). Las seis pruebas de Windows pasan, incluida la navegación por 18 controles. |
| 13 | Arranque, administración de instancias, recarga de Harbor, recepción de `received hello`, rechazo del lector y auditoría | [Navegador](../tests/panel_browser.py), [gestión de procesos](../tests/managed_smoke.py) y [operación](PANEL.md). Siete casos incluidos los de contención y concurrencia. |
| 14 | Arranque base, recurso alternativo y módulos con identidad, actividad, empleos, bienes, economía y moderación | [Contrato](../examples/roleplay/README.md) y [recorrido](../tests/roleplay_smoke.py). Se exige un evento de actividad por operación y se comprueba que una suspensión impida comprar y retirar dinero. |
| 15 | Publicar, resolver dependencias, verificar, instalar y actualizar | [Repositorio](../sdk/repository.py), [distribución](../sdk/distribute.py) y [prueba del ciclo](../tests/repository_smoke.py). Incluye los rechazos de contenido alterado y el control de procedencia de la instalación. |

### Entrega pública

El archivo `VIMP-0.1.10-windows-x64.zip` tiene SHA-256 `d5f2df0d70fe5955ab9552f6c1ba422d39c531dab924c390b320cdb91a1d24b6`. Se extrajo en un destino nuevo. Con `LOCALAPPDATA` temporal y las pruebas `launcher_smoke.py` y `load_smoke.py` de `e91b158`, se ejecutó `python -B launcher_smoke.py --bin-dir ALPHA/bin --config ALPHA/configs/server.json --services ALPHA/services`. El launcher seleccionó la entrada del directorio y conectó al cliente incluido mediante invitación. Se verificó el recorrido local distribuido. No se modificó la publicación.

### Recurso desde cero

Se usó el `vimp-resource.exe` de la instalación de esta revisión. Se creó `piloto` con `quickstart recursos piloto paired`. El primer intento de firma reveló que la plantilla local carece de versión. Tras declarar `1.0.0` se comprobaron servidor y cliente y se firmó con una semilla efímera de 32 bytes. El paquete midió 724 bytes. La instalación desde fuentes necesitó `--tool` porque el ejecutable estaba en otro prefijo. Con la ruta explícita, `sdk/bundle.py` verificó e instaló el paquete. También pasó `python -B tests/repository_smoke.py --tool RUTA_INSTALADA`. La [guía actualizada](SDK.md#paquetes-portables) recoge ambos pasos. Las advertencias por dependencias abiertas y permisos combinados corresponden a casos deliberados del laboratorio.

## Escala

Fase 16. Se usó `python -B tests/scale.py --tool build/windows-mingw/bin/vimp-load-bots.exe --stages 100 500 1024 5000 --duration 8 --out build/block07/scale.json`. Carga local con clientes y servidor en el proceso de cada instancia, Lua activo y arranque sincronizado. Los percentiles agrupan las muestras individuales. La frecuencia es la media entre instancias. [Datos y series](validation/S31-scale.json) · [Criterios de aceptación](../tests/scale.py).

| Bots | Instancias | Hz | Trabajo p95 en ms | RTT p95 en ms | Error medio en movimiento en mm | Ticks tardíos |
|---:|---:|---:|---:|---:|---:|---:|
| 100 | 1 | 29,99 | 1,22 | 33,83 | 115,18 | 0 |
| 500 | 1 | 29,99 | 7,62 | 38,37 | 109,38 | 0 |
| 1024 | 1 | 29,99 | 20,70 | 76,25 | 105,29 | 0 |
| 5000 | 5 × 1000 | 29,97 | 26,38 | 87,71 | 118,38 | 9 |

Cada bot registró al menos 25 movimientos. El error máximo muestreado fue de 250 mm durante la actividad y de 0 mm tras estabilizarse. En el último escalón se observaron 2 560 000 posiciones en movimiento y 8005 ms de solapamiento. Todos los clientes cerraron. La concurrencia de cinco mundos no estima la capacidad de un único mundo de 5000 ni garantiza rendimiento sostenido en internet.

## Optimización

Fase 17. Se ejecutaron sin argumentos `vimp-wire-bench.exe` y `vimp-interest-bench.exe` de Release, además de las cinco pruebas de la fase.

- [Red](validation/S31-wire.csv). El [banco](../tests/wire_bench.cpp) compara 30 000 envíos por combinación y exige igualdad del paquete decodificado. Con coordenadas cero se pasó de 5 970 000 a 2 279 862 bytes y de 11,9 a 8,6 µs p95. Con datos densos se pasó de 5 970 000 a 5 909 862 bytes, con un coste de 8,0 a 8,3 µs p95. La reducción depende del contenido.
- [Selección de entidades](validation/S31-interest.csv). El [banco de interés](../tests/interest_bench.cpp) usa 500 observadores y nueve repeticiones. En la escena densa de 1024 entidades el barrido tarda 14,22 µs por consulta y el índice 8,79 µs. Reconstruir el índice cuesta 11 µs aparte. La escena dispersa requiere 147 µs de reconstrucción.
- [Tick completo](validation/S31-tick.json). Repetición con los dos binarios de [S26](validation/S26-extended.json) tras cotejar sus SHA-256 y los objetos Git de `interest.cpp`. La revisión funcional conserva el objeto `1f471b6ad6a2bfce599065932c78b2f58961f9b7` de `1921588`. Se aislaron las dos variantes históricas. El ensayo anterior de escala usa el ejecutable actual.

Para repetir, sigue el [método de S26](BENCHMARK_RESULTS.md#selección-de-vistas-y-perfil-de-tick-del-bloque-6) con tres pasadas por variante. Orden `af0f168 / 1921588 / 1921588 / af0f168 / af0f168 / 1921588`. Cada ejecución de `tests/scale.py` recibe `--tool RUTA --stages 500 1024 --duration 8 --out SALIDA.json`. Agrupa las tres salidas por variante con `python -B tests/tick_profile.py --revision SHA --out INFORME.json SALIDA1.json SALIDA2.json SALIDA3.json`.

| Bots | Mediana de p95 del tick antes → después en ms | Trabajo acumulado por ejecución en ms | Mediana de RTT p95 en ms | Pico en MiB |
|---:|---:|---:|---:|---:|
| 500 | 9,93 → 7,73 | 372,15 → 306,20 | 36,67 → 38,05 | 57,82 → 57,91 |
| 1024 | 27,54 → 21,62 | 1037,70 → 824,61 | 72,32 → 75,23 | 115,82 → 116,44 |

El tick requiere menos trabajo en ambas cargas. El RTT y la memoria aumentaron en estas medianas. Tres repeticiones cortas no permiten atribuir al índice la causa del cambio de RTT. Se conserva la optimización del motor y se mantienen separadas las métricas.

## Innovaciones

Fase 18. El [inspector](../tests/inspector.py) conecta la reconstrucción de una réplica con la vista del destinatario. El [recorrido en navegador](../tests/inspector_browser.py) exige diferencias visibles entre instantáneas, marcadores fuera de vista, métricas de tráfico y cambios de pérdida y latencia. Se complementa con las pruebas de [cuotas y recuperación](VERIFICATION_REPORT.md#s27-05). Fase 19 en la [matriz técnica](COMPETITIVE_MATRIX.md).

## Controles y procedencia

Desde `e90060e`, [la comparación de código](https://github.com/ROCLIC/VIMP/compare/e90060e...149d6b3) conserva ejecutables, contratos públicos, dependencias y suites de CTest. Se añadió `launcher_desktop` para cambiar temporalmente el escritorio del hilo y `isolated` para asociar solo los procesos de prueba a ese escritorio. Se comprueban las salidas y se cierran los identificadores de proceso, hilo y escritorio. La automatización sigue recorriendo los 18 controles y verificando nombres únicos. El [ejecutor de aceptación](../tests/acceptance.py) contrasta inventario, rangos, XML y revisión. Diez controles negativos rechazaron seis XML inválidos y cuatro inventarios incompletos, repetidos o ampliados. Los once casos de `block_gate_test.py` pasaron.

La prueba de foco y el ejecutor son código propio con biblioteca estándar y API del sistema. No hay importaciones de código de las referencias, licencias nuevas ni sustitución de módulos. Se conservan [procedencias](../THIRD_PARTY.md) y [avisos](../THIRD_PARTY_NOTICES.md). Las claves temporales del laboratorio, los binarios de referencia, las bitácoras de cuentas y las capturas originales quedan fuera de la entrega. Solo se incluyen los resultados seleccionados. Las [limitaciones de operación](SECURITY.md) y el [alcance del adaptador](ADAPTER.md) siguen vigentes.

Para instalar y operar, consulta [desarrollo](DEVELOPMENT.md), [launcher](LAUNCHER.md), [directorio](DIRECTORY.md) y [panel](PANEL.md). Para extender el motor, consulta [arquitectura](ARCHITECTURE.md), [interfaces](INTERFACES.md), [recursos](RESOURCES.md) y [SDK](SDK.md). La [revisión de CI](VERIFICATION_REPORT.md#matriz-final-del-bloque-07) identifica resultados por plataforma.
