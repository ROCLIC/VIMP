# Reanudación de VIMP

**Bloque activo** 1. [Lista vigente](BLOCK_01_CHECKLIST.md) · [Control de finalización](BLOCK_STATUS.md#control-de-finalización).

1. Completar la tarea empezada de inventario `S04-19`. Desglosar cada módulo de las
   revisiones fijadas con fuente, arquitectura, dependencias, protocolo, red, algoritmos,
   pruebas, mediciones, compilación, historial, documentación, hoja de ruta, configuración
   y experimentos. Registrar la procedencia y el alcance de cada evidencia en el informe
   interno y mantener el resumen de VIMP en el repositorio.
2. Aplicar las siete clases funcionales de `S04-20` y los mismos criterios a VIMP en
   `S04-21`. Volcar las brechas comprobables en la matriz `S04-23` y vincular las mejoras
   propias y las mediciones a esas brechas.
3. Completar las fichas de candidatos `S05-01` a `S05-11` con análisis de calidad y
   seguridad, revisión por archivo y dependencia, alternativa propia, test y medición.
   La declaración de licencia general de VIMP es una dependencia para `S05-04` al
   evaluar incorporaciones directas. Las fichas y las implementaciones propias de
   conceptos generales pueden avanzar en paralelo dentro del bloque 1.
4. Mantener la [ficha de benchmarks](VERIFICATION_REPORT.md#auditoría-de-benchmarks)
   de `S04-11` al ampliar el catálogo. La ejecución sostenida y los resultados
   comparativos se verifican en los requisitos posteriores `S25`, `S32` y `S34`.
5. Repetir compilaciones y pruebas aplicables sobre la revisión de cierre, actualizar
   el informe y pasar la segunda auditoría. Ejecutar `python scripts/check_blocks.py --close 1`
   antes de cambiar el bloque activo.

Los avances de asientos y recuperación de red se conservan en el historial. El siguiente
cambio funcional de arquitectura queda vinculado a los criterios del bloque 2 cuando
corresponda su revisión de entrada. [Historial de VIMP](DEVELOPMENT_PROGRESS.md).
