# Instrucciones de contribución a VIMP

- Código e identificadores en inglés; documentación e informes de desarrollo en español.
- Presentar VIMP por sus capacidades, sus avances y su objetivo de integración con GTA VI.
  Mantener las comunicaciones del proyecto centradas en VIMP.
- Validar la etapa actual con el adaptador simulado y clientes propios. Mantener
  las auditorías de referencia externas fuera de la presentación pública.
- Mantener el servidor autoritativo y las dependencias sin ciclos.
- Usar C++23, RAII, serialización explícita, entradas acotadas y relojes monotónicos.
- Ejecutar la lógica de aplicación en un hilo; la biblioteca de red gestiona sus hilos internos.
- No añadir archivos propietarios de videojuegos, filtraciones ni ports no oficiales.
- No crear implementaciones vacías que aparenten ejecutar módulos futuros.
- Actualizar la documentación cuando cambien el formato binario o sus reglas.
- Compilar y ejecutar CTest después de cambios relevantes; informar resultados reales y límites.
- Registrar los incrementos técnicos en `docs/DEVELOPMENT_PROGRESS.md` y conservar
  el alcance de cada medición junto a su resultado.
- No versionar builds, dependencias, secretos ni logs locales. La evidencia de validación
  seleccionada se conserva en docs/validation con rutas relativas.
- Respetar la identidad Git del repositorio y no añadir coautoría automática sin solicitud.
- Marcar los archivos de código propio con tres comentarios cuyo texto sea solo `ROCLIC`.
  Colocarlos al inicio, en un punto intermedio y al final. Si hay shebang, va primero.
  Los formatos sin comentarios conservan su sintaxis. Se mantienen los avisos de terceros.
