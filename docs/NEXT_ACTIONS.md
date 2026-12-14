# Reanudación de VIMP

**Bloque 1 cerrado** con 60 requisitos y 12 controles verificados.
[Acta de cierre](VERIFICATION_REPORT.md) · [Control de finalización](BLOCK_STATUS.md#control-de-finalización).

**Reanudación** revisar la [lista de entrada del bloque 2](BLOCK_02_CHECKLIST.md),
registrar los controles de esa etapa y referenciar el commit documental donde se cerró
el bloque 1 como cierre archivado antes de activar el siguiente. La revisión técnica
aprobada y comprobada en CI para el bloque 1 es `427b39a765d7e38fdf8383f74e0fcf1a1347e2fa`.

## Secuencia de la auditoría

1. Inventario `S04-19`, registrado en el [cruce de módulos](VERIFICATION_REPORT.md#cruce-de-módulos-y-evidencia). Desglosa cada módulo de las
   revisiones fijadas con fuente, arquitectura, dependencias, protocolo, red, algoritmos,
   pruebas, mediciones, compilación, historial, documentación, hoja de ruta, configuración
   y experimentos. Registrar la procedencia y el alcance de cada evidencia en el informe
   interno y mantener el resumen de VIMP en el repositorio.
2. Las siete clases funcionales de `S04-20` y los mismos criterios a VIMP en
   `S04-21` se registran en el [catálogo](BLOCK_01_CATALOG.md). La matriz `S04-23`
   vincula las [brechas de VIMP](VERIFICATION_REPORT.md#brechas-priorizadas-de-vimp)
   con criterios de prueba, mejoras propias y mediciones.
3. Las fichas de candidatos `S05-01` a `S05-11` documentan el análisis de calidad y
   seguridad, revisión por archivo y dependencia, alternativa propia, test y medición.
   Las decisiones de `S05-04` registran por separado la receta ya incorporada con su
   aviso y las implementaciones propias de conceptos generales.
4. Mantener la [ficha de benchmarks](VERIFICATION_REPORT.md#auditoría-de-benchmarks)
   de `S04-11` al ampliar el catálogo. La ejecución sostenida y los resultados
   comparativos se verifican en los requisitos posteriores `S25`, `S32` y `S34`.
5. Repetir compilaciones y pruebas aplicables sobre la revisión de cierre, actualizar
   el informe y pasar la segunda auditoría. Ejecutar `python scripts/check_blocks.py --close 1`
   antes de cambiar el bloque activo.

Los avances de asientos y recuperación de red se conservan en el historial. El siguiente
cambio funcional de arquitectura queda vinculado a los criterios del bloque 2 cuando
corresponda su revisión de entrada. [Historial de VIMP](DEVELOPMENT_PROGRESS.md).
