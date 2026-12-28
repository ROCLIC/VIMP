# Capacidad de un archivo de compraventas

El recurso de referencia conserva los [dos últimos recibos en cada sentido](../examples/roleplay/README.md#recibos-de-mi-cuenta). El [ensayo de capacidad](../tests/receipt_capacity.py) evalúa una tabla adicional con datos sintéticos en una carpeta temporal. El dedicado de uso habitual no crea esa tabla. Los créditos del ejemplo carecen de valor monetario.

## Reproducción

Con los ejecutables de desarrollo ya compilados, ejecuta una de estas órdenes desde la raíz del repositorio. La salida directa contiene los tamaños, la huella de las filas y la versión de SQLite usada por Python.

~~~powershell
python -B tests/receipt_capacity.py --bin-dir build/windows-mingw/bin
ctest --preset windows-msvc -R "^vimp-receipt-capacity$" -V
ctest --preset linux -R "^vimp-receipt-capacity$" -V
~~~

El dedicado prepara dos carteras con el recurso de referencia. El ensayo abre esa base temporal con Python, establece el límite de 1024 páginas de VIMP y añade dos tablas de prueba. Una contiene cuotas y contadores por comunidad. La otra identifica cada operación por comunidad, vendedor y secuencia. Un índice cubre la consulta por comprador. Las filas usan dos nombres de comunidad de igual longitud, un solo par de cuentas y un artículo con precio fijo.

## Resultados locales

En el [ensayo de cc736e1](validation/receipt-capacity.json) en Windows x64 con SQLite 3.50.4 y páginas de 4096 bytes, el límite del archivo principal fue de 4 MiB. Las cifras incluyen las dos carteras, las tablas de prueba y sus índices. El punto de partida corresponde a la base antes de crear esas tablas.

| Recibos sintéticos | Páginas | Bytes del archivo principal |
|---:|---:|---:|
| 0 | 4 | 16 384 |
| 512 | 16 | 65 536 |
| 2 048 | 43 | 176 128 |
| 8 192 | 150 | 614 400 |
| 16 384 | 294 | 1 204 224 |
| 32 768 | 584 | 2 392 064 |

Al intentar pasar de 32 768 a 65 536 filas en una transacción se agotaron las páginas. La base conservó las 32 768 filas anteriores, repartidas a partes iguales entre las dos comunidades. El tamaño máximo exacto queda entre los lotes probados para este conjunto de datos. Puede variar con los identificadores, el índice, la fragmentación y los demás recursos. Esta medición excluye los archivos temporales de SQLite, el tiempo por operación y las conexiones de jugadores.

## Pruebas de integridad

- Una misma pareja de vendedor y secuencia se acepta en dos comunidades distintas. Si se repite en la misma comunidad, las dos escrituras de prueba sobre las carteras y el incremento del contador se revierten.
- Al agotar la cuota de una comunidad se rechaza la siguiente entrada. La otra comunidad conserva capacidad mientras queden páginas globales. Un ámbito sin configurar también falla.
- Las cuotas se amplían solo en la base temporal para medir el límite global. Cada lote comprueba el resultado de la transacción y al final se cotejan los contadores con las filas persistidas.
- El ensayo ejecuta las órdenes reales de copia y restauración de `scripts/resource_backup.py`. El dedicado vuelve a leer ambas carteras en la base restaurada. El ensayo compara sus bytes y la huella SHA-256 de las filas ordenadas, verifica los contadores y ejecuta `PRAGMA integrity_check`.

## Recuperación del lote experimental

El ensayo termina un proceso hijo después de la primera inserción y antes del commit. La conexión principal comprueba que filas y contadores vuelven a cero. Repite el lote de dos comunidades, rechaza la misma clave con otro precio y comprueba la reversión de una inserción previa del mismo lote. Tras restaurar la copia, vuelve a importar el lote y comprueba huella, contadores, carteras e integridad de SQLite. Solo se prueban filas sintéticas en el formato de la tabla experimental. Los registros breves de Lua no contienen todos esos campos y siguen intactos. No hay migración automática de datos reales.

## Decisión de diseño

Mantener los recibos breves del recurso actual. La confirmación usa las seis condiciones de `storage.commit_checked` y comparte una cuota de 128 claves por recurso. Crear una clave por venta agotaría ese espacio. Una tabla adicional en el mismo proveedor permite diseñar una escritura atómica con las carteras, pero el límite global observado exige reservar espacio para los demás datos.

Antes de activar un archivo de larga duración se necesita una migración versionada, autorización por comunidad, una operación de almacenamiento que incluya el recibo y ambas carteras, retención explícita, límites por comunidad y una reserva global. Si falta espacio, la operación debe comunicar el fallo sin dejar un cobro parcial. Se deben validar los contadores y las secuencias en la restauración. El verificador normal de copias aún no conoce las reglas de las tablas experimentales. Los formatos de exportación de PostgreSQL, MySQL y MariaDB y la recuperación con escritores concurrentes necesitan pruebas específicas.
