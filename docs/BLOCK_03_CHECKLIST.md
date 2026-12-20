# VIMP · Lista de comprobación del bloque 03

Secciones 11 a 15 de la directiva por bloques. La [revisión de entrada](VERIFICATION_REPORT.md#entrada-del-bloque-03) fija la base y el orden de verificación.

## 11. Compatibilidad progresiva con recursos Lua

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S11-01 | Inventariar herramientas y contratos observables de recursos Lua de dos ecosistemas de referencia y su correspondencia con VIMP. | VERIFIED | [Inventario de contratos Lua](VERIFICATION_REPORT.md#s11-01) |
| S11-02 | Demostrar la migración de recursos Lua independientes del videojuego mediante una capa de compatibilidad de VIMP. | VERIFIED | [Conversión de recursos Lua](VERIFICATION_REPORT.md#s11-02) |
| S11-03 | Interpretar fxmanifest.lua y emitir diagnósticos en las declaraciones fuera del alcance admitido. | VERIFIED | [Diagnóstico de manifiestos literales](VERIFICATION_REPORT.md#s11-03) |
| S11-04 | Leer y validar el manifiesto nativo de VIMP. | VERIFIED | [Validación nativa en ambos contextos](VERIFICATION_REPORT.md#s11-04) |
| S11-05 | Resolver server_script y ejecutar los scripts en el contexto del servidor. | VERIFIED | [Entradas de servidor en orden](VERIFICATION_REPORT.md#s11-05) |
| S11-06 | Resolver client_script y ejecutar los scripts en el contexto del cliente. | VERIFIED | [Entradas de cliente aisladas](VERIFICATION_REPORT.md#s11-06) |
| S11-07 | Resolver shared_script y garantizar que se carga en ambos contextos. | VERIFIED | [Módulos compartidos antes de cada lado](VERIFICATION_REPORT.md#s11-07) |
| S11-08 | Interpretar dependencies y verificar el orden de las dependencias declaradas. | VERIFIED | [Dependencias en el destino](VERIFICATION_REPORT.md#s11-08) |
| S11-09 | Importar exports y comprobar que se publican en el contexto previsto. | VERIFIED | [Exports declarados de cliente](VERIFICATION_REPORT.md#s11-09) |
| S11-10 | Importar server_exports y comprobar su exposición en el servidor. | VERIFIED | [Exports declarados de servidor](VERIFICATION_REPORT.md#s11-10) |
| S11-11 | Validar files y comprobar que los archivos declarados quedan disponibles para el recurso. | VERIFIED | [Archivos declarados de recursos](VERIFICATION_REPORT.md#s11-11) |
| S11-12 | Resolver ui_page y comprobar la carga de su interfaz en el entorno aislado. | VERIFIED | [Carga aislada de ui_page](VERIFICATION_REPORT.md#s11-12) |
| S11-13 | Migrar la configuración de recursos y conservar sus valores y tipos compatibles. | VERIFIED | [Configuración Lua y valores predeterminados](VERIFICATION_REPORT.md#s11-13) |
| S11-14 | Migrar eventos y comprobar los ámbitos y la entrega esperada. | VERIFIED | [Eventos migrados en cliente y servidor](VERIFICATION_REPORT.md#s11-14) |
| S11-15 | Migrar callbacks y comprobar la semántica de respuesta y error. | VERIFIED | [Callbacks migrados por dependencia](VERIFICATION_REPORT.md#s11-15) |
| S11-16 | Migrar comandos y verificar su ejecución en el contexto correcto. | VERIFIED | [Comandos migrados por contexto](VERIFICATION_REPORT.md#s11-16) |
| S11-17 | Migrar State Bags y verificar operaciones y replicación esperadas. | VERIFIED | [Estado de recursos migrados](VERIFICATION_REPORT.md#s11-17) |
| S11-18 | Hacer que el analizador identifique funciones compatibles en recursos existentes. | VERIFIED | [Inventario de llamadas compatibles](VERIFICATION_REPORT.md#s11-18) |
| S11-19 | Hacer que el analizador identifique funciones parcialmente compatibles y precise el alcance disponible. | VERIFIED | [Diferencias de compatibilidad por llamada](VERIFICATION_REPORT.md#s11-19) |
| S11-20 | Hacer que el analizador señale natives dependientes del videojuego de origen. | VERIFIED | [Funciones dependientes del adaptador](VERIFICATION_REPORT.md#s11-20) |
| S11-21 | Hacer que el analizador informe dependencias ausentes con su recurso de origen. | VERIFIED | [Origen de dependencias ausentes](VERIFICATION_REPORT.md#s11-21) |
| S11-22 | Hacer que el analizador enumere cambios necesarios para migrar cada recurso. | VERIFIED | [Cambios necesarios por recurso](VERIFICATION_REPORT.md#s11-22) |
| S11-23 | Hacer que el analizador identifique problemas de seguridad en permisos, archivos y funciones de recursos. | VERIFIED | [Revisión de permisos y archivos](VERIFICATION_REPORT.md#s11-23) |
| S11-24 | Hacer que el analizador identifique incompatibilidades funcionales, distintas de los casos parciales. | VERIFIED | [Incompatibilidades funcionales](VERIFICATION_REPORT.md#s11-24) |
| S11-25 | Evaluar la viabilidad de migrar el primer framework de roleplay de referencia de la directiva con recursos Lua representativos. | VERIFIED | [Caso 1 de migración · consulta de roles](VERIFICATION_REPORT.md#s11-25) |
| S11-26 | Evaluar por separado la viabilidad de migrar el segundo framework de roleplay de referencia de la directiva. | VERIFIED | [Caso 2 de migración · registro de respuestas](VERIFICATION_REPORT.md#s11-26) |
| S11-27 | Evaluar la viabilidad de migrar la biblioteca de utilidades Lua de referencia y su API utilizada por otros recursos. | VERIFIED | [Caso 3 de migración · utilidades para consumidores](VERIFICATION_REPORT.md#s11-27) |
| S11-28 | Evaluar la viabilidad de migrar la biblioteca de inventario de referencia y sus contratos con recursos consumidores. | VERIFIED | [Caso 4 de migración · consumo de inventario](VERIFICATION_REPORT.md#s11-28) |
| S11-29 | Evaluar la viabilidad de migrar la biblioteca de acceso SQL de referencia y sus dependencias. | VERIFIED | [Caso 5 de migración · acceso a datos](VERIFICATION_REPORT.md#s11-29) |
| S11-30 | Exigir pruebas reales por caso antes de declarar que un framework o una biblioteca migrados funciona completamente. | VERIFIED | [Criterio de compatibilidad por caso](VERIFICATION_REPORT.md#s11-30) |
| S11-31 | Medir el esfuerzo de migración de recursos representativos de comunidades de roleplay y verificar una reducción significativa frente al proceso manual. | VERIFIED | [Medición de esfuerzo de migración](VERIFICATION_REPORT.md#s11-31) |

## 12. Gestor profesional de recursos

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S12-01 | Descubrir automáticamente los recursos válidos en una raíz configurada. | VERIFIED | [Descubrimiento automático](VERIFICATION_REPORT.md#s12-01) |
| S12-02 | Cargar y comprobar los manifiestos de los recursos descubiertos. | VERIFIED | [Validación antes del inicio](VERIFICATION_REPORT.md#s12-02) |
| S12-03 | Construir el grafo de dependencias y detectar referencias ausentes o circulares. | VERIFIED | [Resolución del grafo de recursos](VERIFICATION_REPORT.md#s12-03) |
| S12-04 | Resolver versiones de recursos y diagnosticar restricciones incompatibles. | VERIFIED | [Restricciones de versión](VERIFICATION_REPORT.md#s12-04) |
| S12-05 | Ejecutar la carga en un orden que satisfaga las dependencias. | VERIFIED | [Inicio ordenado](VERIFICATION_REPORT.md#s12-05) |
| S12-06 | Iniciar un recurso y comprobar su activación y sus registros asociados. | VERIFIED | [Activación y registros](VERIFICATION_REPORT.md#s12-06) |
| S12-07 | Detener un recurso y liberar sus manejadores, tareas y presupuesto. | VERIFIED | [Parada individual](VERIFICATION_REPORT.md#s12-07) |
| S12-08 | Reiniciar un recurso y comprobar el ciclo de detención e inicio y la disponibilidad posterior. | VERIFIED | [Reinicio individual](VERIFICATION_REPORT.md#s12-08) |
| S12-09 | Recargar el recurso actualizado y comprobar la transición de código y referencias activas. | VERIFIED | [Recarga de una rama](VERIFICATION_REPORT.md#s12-09) |
| S12-10 | Instalar un recurso validado y verificar su disponibilidad en el gestor. | VERIFIED | [Instalación en carpeta nueva](VERIFICATION_REPORT.md#s12-10) |
| S12-11 | Actualizar un recurso y comprobar la versión activa y las dependencias resultantes. | VERIFIED | [Actualización y versión activa](VERIFICATION_REPORT.md#s12-11) |
| S12-12 | Desinstalar un recurso y comprobar el estado de sus dependientes y los archivos gestionados. | VERIFIED | [Desinstalación sin pérdida de archivos](VERIFICATION_REPORT.md#s12-12) |
| S12-13 | Validar el contenido de un recurso antes de habilitar su ejecución. | VERIFIED | [Validación de contenido antes de iniciar](VERIFICATION_REPORT.md#s12-13) |
| S12-14 | Aislar el estado y la ejecución de recursos distintos. | VERIFIED | [Estado y tareas aislados](VERIFICATION_REPORT.md#s12-14) |
| S12-15 | Aplicar la configuración y sus valores predeterminados en el recurso correcto. | VERIFIED | [Ajustes y valores predeterminados](VERIFICATION_REPORT.md#s12-15) |
| S12-16 | Controlar permisos por recurso y contexto. | VERIFIED | [Permisos efectivos por contexto](VERIFICATION_REPORT.md#s12-16) |
| S12-17 | Imponer límites de CPU por recurso y verificar el comportamiento cuando se agotan. | VERIFIED | [Presupuesto de CPU](VERIFICATION_REPORT.md#s12-17) |
| S12-18 | Imponer límites de memoria por recurso y verificar el comportamiento cuando se agotan. | VERIFIED | [Memoria por máquina Lua](VERIFICATION_REPORT.md#s12-18) |
| S12-19 | Registrar y gestionar fallos de recursos con un estado observable. | VERIFIED | [Persistencia del error](VERIFICATION_REPORT.md#s12-19) |
| S12-20 | Recuperar o desactivar controladamente un recurso después de un fallo. | VERIFIED | [Recuperación explícita](VERIFICATION_REPORT.md#s12-20) |
| S12-21 | Proporcionar diagnósticos de dependencias, estado y causa de fallo para la operación de recursos. | VERIFIED | [Diagnóstico operativo](VERIFICATION_REPORT.md#s12-21) |
| S12-22 | Verificar firmas e integridad de recursos antes de aceptar su instalación o actualización. | VERIFIED | [Firma e integridad de paquetes](VERIFICATION_REPORT.md#s12-22) |
| S12-23 | Mantener el dedicado y los recursos sanos operativos cuando otro recurso falle. | VERIFIED | [Fallo inyectado en el dedicado](VERIFICATION_REPORT.md#s12-23) |
| S12-24 | Cubrir en la suite recursos defectuosos, límites agotados y recuperación posterior. | VERIFIED | [Matriz de fallos y recuperación](VERIFICATION_REPORT.md#s12-24) |

## 13. Sistema de natives

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S13-01 | Registrar funciones nativas en un registro modular y añadir una mediante su punto de extensión. | VERIFIED | [Registro modular](VERIFICATION_REPORT.md#s13-01) |
| S13-02 | Conservar identificadores de natives estables al añadir o actualizar otras funciones. | VERIFIED | [Identificadores explícitos](VERIFICATION_REPORT.md#s13-02) |
| S13-03 | Validar argumentos antes de ejecutar una native. | VERIFIED | [Validación previa de argumentos](VERIFICATION_REPORT.md#s13-03) |
| S13-04 | Validar los retornos de las natives según el contrato publicado. | VERIFIED | [Validación del retorno](VERIFICATION_REPORT.md#s13-04) |
| S13-05 | Exponer tipos definidos para los parámetros y retornos del registro. | VERIFIED | [Tipos del contrato](VERIFICATION_REPORT.md#s13-05) |
| S13-06 | Generar documentación automática a partir del mismo registro usado en ejecución. | VERIFIED | [Catálogo reproducible](VERIFICATION_REPORT.md#s13-06) |
| S13-07 | Versionar los contratos de natives y comunicar cambios en sus metadatos. | VERIFIED | [Versión y cambio de contrato](VERIFICATION_REPORT.md#s13-07) |
| S13-08 | Aplicar permisos efectivos antes de invocar funciones nativas. | VERIFIED | [Permiso de invocación](VERIFICATION_REPORT.md#s13-08) |
| S13-09 | Devolver errores diagnosticables sin comprometer la ejecución del recurso. | VERIFIED | [Errores de invocación contenidos](VERIFICATION_REPORT.md#s13-09) |
| S13-10 | Verificar la compatibilidad de las versiones soportadas y el comportamiento ante una versión incompatible. | VERIFIED | [Compatibilidad del contrato](VERIFICATION_REPORT.md#s13-10) |
| S13-11 | Exponer cada native únicamente en los contextos cliente o servidor permitidos. | VERIFIED | [Contextos autorizados](VERIFICATION_REPORT.md#s13-11) |
| S13-12 | Invocar las natives registradas desde Lua mediante bindings documentados. | VERIFIED | [Invocación desde Lua](VERIFICATION_REPORT.md#s13-12) |
| S13-13 | Demostrar que la interfaz del registro se puede conectar a futuros lenguajes sin acoplar el núcleo al runtime de Lua. | VERIFIED | [Interfaz alternativa JSON](VERIFICATION_REPORT.md#s13-13) |
| S13-14 | Clasificar y probar por separado las natives independientes del videojuego y las que requieren futura integración. | VERIFIED | [Separación por procedencia](VERIFICATION_REPORT.md#s13-14) |
| S13-15 | Exigir procedencia verificable para cualquier dirección de memoria, offset o función interna asociada a GTA VI y limitar el catálogo actual a los contratos comprobables. | VERIFIED | [Procedencia comprobable](VERIFICATION_REPORT.md#s13-15) |

## 14. Sistema NUI avanzado

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S14-01 | Cargar y renderizar una interfaz HTML en el entorno NUI. | VERIFIED | [Renderizado HTML](VERIFICATION_REPORT.md#s14-01) |
| S14-02 | Aplicar estilos CSS a la interfaz y comprobar su presentación. | VERIFIED | [Estilos calculados](VERIFICATION_REPORT.md#s14-02) |
| S14-03 | Ejecutar JavaScript en una interfaz NUI y comprobar la interacción. | VERIFIED | [Interacción JavaScript](VERIFICATION_REPORT.md#s14-03) |
| S14-04 | Compilar TypeScript y ejecutar el resultado en una interfaz NUI. | VERIFIED | [Compilación TypeScript y ejecución](VERIFICATION_REPORT.md#s14-04) |
| S14-05 | Permitir que un recurso use React de forma opcional y demostrar una interfaz equivalente sin esa dependencia. | VERIFIED | [React opcional](VERIFICATION_REPORT.md#s14-05) |
| S14-06 | Establecer el puente Lua-NUI y verificar la entrega al recurso que lo abrió. | VERIFIED | [Puente NUI con Lua del cliente](VERIFICATION_REPORT.md#s14-06) |
| S14-07 | Intercambiar mensajes bidireccionales con tipos, destinatario y orden verificables. | VERIFIED | [Orden y tipos del puente](VERIFICATION_REPORT.md#s14-07) |
| S14-08 | Completar callbacks entre la interfaz y Lua con resultados y errores previstos. | VERIFIED | [Resultados y fallos de callbacks](VERIFICATION_REPORT.md#s14-08) |
| S14-09 | Adquirir, transferir y devolver el foco según el estado de la interfaz. | VERIFIED | [Transferencia y devolución del foco](VERIFICATION_REPORT.md#s14-09) |
| S14-10 | Abrir, actualizar y cerrar ventanas según el contrato de la interfaz. | VERIFIED | [Apertura y actualización de ventanas](VERIFICATION_REPORT.md#s14-10) |
| S14-11 | Verificar alta, suspensión y cierre de la interfaz durante el ciclo de vida del recurso. | VERIFIED | [Ciclo de vida de la interfaz](VERIFICATION_REPORT.md#s14-11) |
| S14-12 | Cargar los archivos declarados por el recurso mediante rutas permitidas. | VERIFIED | [Rutas de archivos declarados](VERIFICATION_REPORT.md#s14-12) |
| S14-13 | Aislar interfaces de recursos diferentes y comprobar la separación de sus datos. | VERIFIED | [Aislamiento entre interfaces](VERIFICATION_REPORT.md#s14-13) |
| S14-14 | Validar el origen de la navegación y de los mensajes en el puente. | VERIFIED | [Origen y navegación del puente](VERIFICATION_REPORT.md#s14-14) |
| S14-15 | Aplicar los permisos de cada interfaz al invocar operaciones del cliente o de Lua. | VERIFIED | [Permisos de interfaz](VERIFICATION_REPORT.md#s14-15) |
| S14-16 | Demostrar herramientas de desarrollo para inspeccionar, ejecutar y probar una interfaz de recursos. | VERIFIED | [Inspección y prueba del SDK](VERIFICATION_REPORT.md#s14-16) |
| S14-17 | Depurar un fallo de interfaz mediante registros, inspección y trazas del puente. | VERIFIED | [Traza de diagnóstico](VERIFICATION_REPORT.md#s14-17) |
| S14-18 | Recargar una interfaz activa y comprobar la actualización y limpieza de su estado según el contrato. | VERIFIED | [Recarga con reversión y nueva sesión](VERIFICATION_REPORT.md#s14-18) |
| S14-19 | Comparar el rendimiento de Chromium Embedded Framework y WebView2 bajo la misma carga de interfaces. | VERIFIED | [Comparativa de ejecución NUI](VERIFICATION_REPORT.md#s14-19) |
| S14-20 | Comparar la compatibilidad de Chromium Embedded Framework y WebView2 con plataformas y APIs requeridas. | VERIFIED | [Plataformas y API de interfaz](VERIFICATION_REPORT.md#s14-20) |
| S14-21 | Comparar el consumo de memoria de Chromium Embedded Framework y WebView2 con el mismo conjunto de interfaces. | VERIFIED | [Memoria privada de las interfaces](VERIFICATION_REPORT.md#s14-21) |
| S14-22 | Evaluar las licencias y condiciones de redistribución de Chromium Embedded Framework y WebView2. | VERIFIED | [Licencias de anfitriones NUI](VERIFICATION_REPORT.md#s14-22) |
| S14-23 | Ejecutar las demostraciones NUI en un entorno de prueba independiente del videojuego. | VERIFIED | [Terminal independiente](VERIFICATION_REPORT.md#s14-23) |
| S14-24 | Demostrar que la interfaz de inventario presenta y modifica el estado por el puente autorizado. | VERIFIED | [Inventario con límites](VERIFICATION_REPORT.md#s14-24) |
| S14-25 | Demostrar que el HUD muestra datos actualizados durante el escenario. | VERIFIED | [Indicadores del recorrido](VERIFICATION_REPORT.md#s14-25) |
| S14-26 | Demostrar el funcionamiento de la interfaz de teléfono. | VERIFIED | [Teléfono simulado](VERIFICATION_REPORT.md#s14-26) |
| S14-27 | Demostrar el menú administrativo con operaciones acordes a los permisos del usuario. | VERIFIED | [Menú de moderación](VERIFICATION_REPORT.md#s14-27) |
| S14-28 | Demostrar listado y selección de personajes mediante la interfaz. | VERIFIED | [Selección de personajes](VERIFICATION_REPORT.md#s14-28) |
| S14-29 | Demostrar la interfaz de garaje y acciones sobre vehículos autorizados. | VERIFIED | [Garaje del personaje activo](VERIFICATION_REPORT.md#s14-29) |
| S14-30 | Demostrar que la interfaz bancaria muestra saldo y tramita operaciones de prueba. | VERIFIED | [Banco de prueba](VERIFICATION_REPORT.md#s14-30) |

## 15. Sistema de voz multijugador

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S15-01 | Transmitir voz por proximidad y verificar el cambio de audibilidad al cruzar el radio configurado. | VERIFIED | [Audio de proximidad](VERIFICATION_REPORT.md#s15-01) |
| S15-02 | Restringir la escucha de un canal privado a sus miembros autorizados. | VERIFIED | [Miembros del canal privado](VERIFICATION_REPORT.md#s15-02) |
| S15-03 | Transmitir voz por canales de radio con selección de canal verificable. | VERIFIED | [Sintonía de radio](VERIFICATION_REPORT.md#s15-03) |
| S15-04 | Ofrecer push-to-talk y comprobar los estados de pulsación, liberación y apagado. | VERIFIED | [Pulsar para hablar](VERIFICATION_REPORT.md#s15-04) |
| S15-05 | Silenciar audio local o remoto según el control seleccionado. | VERIFIED | [Silencio local y por participante](VERIFICATION_REPORT.md#s15-05) |
| S15-06 | Ajustar el volumen individual y verificar el efecto sobre el participante correspondiente. | VERIFIED | [Volumen por participante](VERIFICATION_REPORT.md#s15-06) |
| S15-07 | Seleccionar un micrófono y verificar que la captura usa el dispositivo elegido. | VERIFIED | [Entrada de audio seleccionada](VERIFICATION_REPORT.md#s15-07) |
| S15-08 | Seleccionar un dispositivo de salida y verificar el destino de la reproducción. | VERIFIED | [Salida de audio seleccionada](VERIFICATION_REPORT.md#s15-08) |
| S15-09 | Comprimir audio y medir la relación entre calidad, consumo y tasa de bits. | VERIFIED | [Compresión y calidad de audio](VERIFICATION_REPORT.md#s15-09) |
| S15-10 | Medir latencia de voz y verificar el cumplimiento del presupuesto definido. | VERIFIED | [Latencia local de extremo a extremo](VERIFICATION_REPORT.md#s15-10) |
| S15-11 | Ajustar el jitter buffer y verificar la continuidad del audio con variaciones de retardo. | VERIFIED | [Reproducción con retardo variable](VERIFICATION_REPORT.md#s15-11) |
| S15-12 | Mantener la reproducción y recuperar la continuidad tras pérdida de paquetes de audio. | VERIFIED | [Continuidad tras pérdida](VERIFICATION_REPORT.md#s15-12) |
| S15-13 | Aplicar permisos de transmisión, escucha y administración de canales de voz. | VERIFIED | [Permisos de voz](VERIFICATION_REPORT.md#s15-13) |
| S15-14 | Verificar medidas de protección contra abuso de los canales y del tráfico de voz. | VERIFIED | [Cuotas y moderación](VERIFICATION_REPORT.md#s15-14) |
| S15-15 | Evaluar Opus como opción abierta para codificación de voz y medir sus compromisos. | VERIFIED | [Comparación con PCM y licencia](VERIFICATION_REPORT.md#s15-15) |
| S15-16 | Evaluar Mumble como opción abierta para transporte o servicio de voz. | VERIFIED | [Prototipo aislado de túnel](VERIFICATION_REPORT.md#s15-16) |
| S15-17 | Estudiar implementaciones de voz de referencia y registrar alternativas aplicables a VIMP. | VERIFIED | [Decisiones de audio](VERIFICATION_REPORT.md#s15-17) |
| S15-18 | Separar la voz del tráfico crítico y comprobar que audio intenso no degrada la sincronización del mundo fuera de su presupuesto. | VERIFIED | [Sincronización concurrente](VERIFICATION_REPORT.md#s15-18) |

## Controles de cierre

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| G01 | Identificar los requisitos originales y documentar sus dependencias | VERIFIED | [Revisión de entrada](VERIFICATION_REPORT.md#entrada-del-bloque-03) |
| G02 | Revisar archivos modificados, nuevos y dependencias | VERIFIED | [Inventario de cierre](VERIFICATION_REPORT.md#cierre-03-g02) |
| G03 | Comprobar licencias y procedencia | VERIFIED | [Procedencia y avisos](VERIFICATION_REPORT.md#cierre-03-g03) |
| G04 | Compilar las configuraciones aplicables sobre la revisión de cierre | VERIFIED | [Compilaciones de cierre](VERIFICATION_REPORT.md#cierre-03-g04) |
| G05 | Pasar todas las pruebas aplicables de S11 a S15 | VERIFIED | [Pruebas de cierre](VERIFICATION_REPORT.md#cierre-03-g05) |
| G06 | Verificar integración, estabilidad y regresiones | VERIFIED | [Integración y regresiones](VERIFICATION_REPORT.md#cierre-03-g06) |
| G07 | Completar la revisión defensiva de seguridad y estabilidad | VERIFIED | [Revisión defensiva](VERIFICATION_REPORT.md#cierre-03-g07) |
| G08 | Medir rendimiento con escenarios reproducibles | VERIFIED | [Mediciones de cierre](VERIFICATION_REPORT.md#cierre-03-g08) |
| G09 | Actualizar documentación y contratos | VERIFIED | [Contratos revisados](VERIFICATION_REPORT.md#cierre-03-g09) |
| G10 | Vincular evidencias con cada tarea y revisión | VERIFIED | [Trazabilidad por requisito](VERIFICATION_REPORT.md#cierre-03-g10) |
| G11 | Superar la auditoría independiente del SHA de cierre | VERIFIED | [Auditoría independiente](VERIFICATION_REPORT.md#auditoría-independiente-del-bloque-03) `53f5ee719369c31bc6cf08a89b5318ea50b33961` |
| G12 | Consolidar y cotejar el acta de cierre | VERIFIED | [Acta de cierre](VERIFICATION_REPORT.md#acta-de-cierre-del-bloque-03) |
