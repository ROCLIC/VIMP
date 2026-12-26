# Plan de implementación de VIMP

[Estado de los bloques y cierres anteriores](BLOCK_STATUS.md) · [Próxima acción](NEXT_ACTIONS.md)

## Bloque 7

La [secuencia de aceptación](BLOCK_07_EVIDENCE.md) conserva las veinte fases de la sección 31. Primero se fijan las revisiones y se corrigen las regresiones. Se verifica el motor antes de comprobar los recorridos de usuario y después se mide el rendimiento. La [matriz](COMPETITIVE_MATRIX.md) delimita las comparaciones. El [control de cierre](BLOCK_STATUS.md) exige las secciones 31 a 35 y una revisión independiente del código.

## Historial del bloque 6

Los bloques 1 a 5 fijan la base funcional. Su última revisión archivada es af0f168. Los resultados históricos conservan los binarios y el alcance que se midieron. El plan actual trabaja sobre las interfaces existentes del dedicado, cliente, panel y SDK.

| Orden dentro del bloque 6 | Entrada | Criterio de salida |
|---|---|---|
| Revisión inicial | Cierre 05 y directiva S26–S30 | [Desglose de requisitos y dependencias](VERIFICATION_REPORT.md#entrada-del-bloque-06) |
| S26 | Perfil de ticks y vistas, ensayos comparables | Justificar qué técnicas adoptar. Validar el cambio de interés con equivalencia de resultados y repetición alternada. |
| S27 | SDK y gestor, sesiones y métricas del motor | Reproducir casos de error, imponer cuotas, detectar diferencias y verificar sesiones reales y recuperación. |
| S28 | Binarios e instrumentos anteriores | Ejecutar pruebas, diagnósticos y compilaciones. Revisar versiones y conservar los fallos y el seguimiento. |
| S29 | Comportamiento observado | [Referencias por interfaz](INTERFACES.md), ejemplos ejecutados y recorrido instalado. |
| S30 | Evidencia de los pasos anteriores | Decisiones, deuda, versiones y reanudación probada en otra lectura del árbol Git. |
| Cierre | [104 requisitos y 12 controles](BLOCK_06_CHECKLIST.md) | Compilaciones y regresiones en verde, revisión independiente de la revisión candidata, acta y comprobador de cierre. |

Al detectar una discrepancia se vuelve a la tarea afectada. Registra la reproducción, corrige el origen y repite las comprobaciones dependientes. Si se modifica código tras la auditoría, hace falta verificar y revisar el nuevo SHA. Al finalizar se mantiene el bloque 6 como activo hasta recibir otra instrucción.
