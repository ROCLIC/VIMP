# Progreso de ingeniería de VIMP

Base revisada `6c49a27`. La auditoría de referencia contrastó código, revisiones fijadas,
pruebas y evidencia de ejecución. El diagnóstico público describe VIMP y sus límites.
[Auditoría técnica](TECHNICAL-AUDIT.md) · [Hoja de ruta](ROADMAP.md).

| Bloque | Implementación | Verificación |
|---|---|---|
| Recepción de red | Lectura de hasta 32 mensajes por llamada con un máximo de 256 por ciclo. Los mensajes de cada lote quedan bajo RAII antes de procesarse | Pruebas de red y métricas del laboratorio |
| Sincronización | Cuadrícula de relevancia horizontal, prioridad de la entidad controlada, margen de salida y compatibilidad con dos formatos del protocolo. El panel puede iniciar un dedicado con capacidad de 1024 entidades | Dos zonas, un mundo denso de 1024 entidades con límite de vista, supervisión y medición de bytes sobre el mismo mundo |
| SDK | Análisis de manifiestos Lua locales que identifica entradas trasladables, dependencias y elementos a revisar | Casos positivos, entradas dinámicas y límites de lectura en el SDK |
| Escalabilidad | Banco en loopback para 1000 sesiones con mediciones de RTT, tiempo de ciclo, CPU y memoria | Resultados con las condiciones exactas del ensayo |
| Movimiento en carga | Cuatro grupos activos, comprobación de visibilidad en cada cliente y reutilización de fragmentos codificados para vistas idénticas | Prueba de CI con 16 personajes, pruebas locales de mayor escala y contadores de serialización |

La fase de simulación mide por separado las sesiones y la replicación de entidades.
[Método y resultados de carga](BENCHMARK_RESULTS.md).

La base de estos cambios pasó los trabajos de Windows y Ubuntu, incluidos los
sanitizadores de direcciones y comportamiento indefinido en Linux. [Ejecución de CI](https://github.com/ROCLIC/VIMP/actions/runs/49157762119).

La siguiente medición requiere dos máquinas y tráfico en cuatro zonas durante al menos
30 segundos. Conviene registrar la tasa de pérdida y cuánto tarda un observador en
recuperar la vista tras una interrupción. La persistencia de entidades completas, las
interfaces de juego y la voz siguen abiertas.
