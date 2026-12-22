# Bloque 05. Panel, SDK, distribución, pruebas y escalabilidad

Se cotejaron los 105 requisitos con la directiva en la [revisión de entrada](VERIFICATION_REPORT.md#entrada-del-bloque-05). La última columna indica la evidencia que se deberá reunir para comprobar cada criterio.

## 21. Panel de administración

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S21-01 | El dashboard muestra un resumen operativo del servidor y el estado de sus servicios | VERIFIED | [Resumen operativo en navegador](VERIFICATION_REPORT.md#s21-01) |
| S21-02 | El panel permite consultar jugadores conectados y ejecutar sobre ellos las acciones de administración autorizadas | VERIFIED | [Jugadores y expulsión por sesión](VERIFICATION_REPORT.md#s21-02) |
| S21-03 | El panel lista los recursos y permite gestionar su ciclo de vida y consultar su estado | VERIFIED | [Control de recursos Lua](VERIFICATION_REPORT.md#s21-03) |
| S21-04 | La consola del panel recibe salida del servidor en tiempo real y acepta las operaciones autorizadas | VERIFIED | [Consola operativa del dedicado](VERIFICATION_REPORT.md#s21-04) |
| S21-05 | El operador programa, modifica y cancela reinicios y el panel ejecuta el reinicio en la ventana programada | VERIFIED | [Programación de reinicios](VERIFICATION_REPORT.md#s21-05) |
| S21-06 | El panel permite consultar, editar y validar la configuración del servidor | VERIFIED | [Edición validada por el dedicado](VERIFICATION_REPORT.md#s21-06) |
| S21-07 | El panel permite asignar y revocar permisos y aplica dichos cambios a las operaciones correspondientes | VERIFIED | [Permisos individuales efectivos](VERIFICATION_REPORT.md#s21-07) |
| S21-08 | Se pueden asignar roles administrativos con permisos diferenciados y comprobar el alcance de cada rol | VERIFIED | [Roles administrativos diferenciados](VERIFICATION_REPORT.md#s21-08) |
| S21-09 | El operador puede aplicar, consultar y levantar baneos, y el servidor aplica su estado vigente al conectar | VERIFIED | [Suspensión y readmisión](VERIFICATION_REPORT.md#s21-09) |
| S21-10 | El historial conserva operaciones previas y permite al operador consultar su secuencia | VERIFIED | [Secuencia persistente](VERIFICATION_REPORT.md#s21-10) |
| S21-11 | El panel permite consultar logs del servidor y localizar los registros asociados con una operación | VERIFIED | [Registro por operación](VERIFICATION_REPORT.md#s21-11) |
| S21-12 | El panel presenta estadísticas de operación con unidades e intervalos identificables | VERIFIED | [Muestras del proceso](VERIFICATION_REPORT.md#s21-12) |
| S21-13 | La monitorización detecta cambios de salud e informa el estado de la instancia | VERIFIED | [Pérdida y recuperación](VERIFICATION_REPORT.md#s21-13) |
| S21-14 | El panel permite crear y restaurar una copia de respaldo verificando su contenido | VERIFIED | [Respaldo verificado de configuración](VERIFICATION_REPORT.md#s21-14) |
| S21-15 | El panel genera alertas para condiciones operativas configuradas | VERIFIED | [Umbral de ocupación](VERIFICATION_REPORT.md#s21-15) |
| S21-16 | Las operaciones fallidas producen diagnósticos accesibles al operador y muestran su resultado real | VERIFIED | [Diagnóstico comprobable](VERIFICATION_REPORT.md#s21-16) |
| S21-17 | El operador puede gestionar varias instancias e identificar en cuál se aplica cada acción | VERIFIED | [Instancias independientes](VERIFICATION_REPORT.md#s21-17) |
| S21-18 | La autenticación protege el acceso al panel, rechaza credenciales inválidas y controla sesiones vencidas o cerradas | VERIFIED | [Aislamiento de sesiones](VERIFICATION_REPORT.md#s21-18) |
| S21-19 | El registro de auditoría permite rastrear el operador, la acción, el momento y el resultado | VERIFIED | [Auditoría de resultados](VERIFICATION_REPORT.md#s21-19) |
| S21-20 | Las tareas operativas cubiertas por el panel se ejecutan de extremo a extremo desde su interfaz con los archivos internos gestionados por VIMP | VERIFIED | [Recorrido operativo por interfaz](VERIFICATION_REPORT.md#s21-20) |
| S21-21 | Cada acción sensible exige un permiso explícito y genera un registro de auditoría, incluida la denegación | VERIFIED | [Matriz de permisos y revalidación](VERIFICATION_REPORT.md#s21-21) |

## 22. SDK oficial para desarrolladores

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S22-01 | El SDK de VIMP se distribuye como un conjunto utilizable de herramientas y APIs para desarrollar un recurso | VERIFIED | [Instalación limpia del SDK](VERIFICATION_REPORT.md#s22-01) |
| S22-02 | La CLI documenta sus operaciones y devuelve resultados y códigos de salida verificables | VERIFIED | [Contrato de la CLI](VERIFICATION_REPORT.md#s22-02) |
| S22-03 | El generador crea un recurso con archivos y manifiesto que VIMP puede cargar | VERIFIED | [Generación y carga](VERIFICATION_REPORT.md#s22-03) |
| S22-04 | Las plantillas cubren escenarios publicados y cada recurso generado ejecuta el ejemplo correspondiente | VERIFIED | [Plantillas de servidor, cliente y ambas partes](VERIFICATION_REPORT.md#s22-04) |
| S22-05 | Los validadores aceptan recursos válidos y señalan la ubicación y causa de los errores de recursos inválidos | VERIFIED | [Errores localizados](VERIFICATION_REPORT.md#s22-05) |
| S22-06 | El depurador Lua permite inspeccionar la ejecución de un recurso, pausarla y reanudarla | VERIFIED | [Pausa e inspección Lua](VERIFICATION_REPORT.md#s22-06) |
| S22-07 | El autocompletado propone símbolos de la API de VIMP en un editor compatible | VERIFIED | [Autocompletado contextual](VERIFICATION_REPORT.md#s22-07) |
| S22-08 | Las definiciones de tipos describen los símbolos y las firmas públicas correspondientes a la versión del SDK | VERIFIED | [Tipos de la versión instalada](VERIFICATION_REPORT.md#s22-08) |
| S22-09 | La documentación de APIs cubre las operaciones, parámetros, retornos y ejemplos del SDK | VERIFIED | [Referencia pública de Lua](VERIFICATION_REPORT.md#s22-09) |
| S22-10 | La documentación de natives indica firmas, disponibilidad y ejemplos de uso | VERIFIED | [Catálogo de funciones nativas](VERIFICATION_REPORT.md#s22-10) |
| S22-11 | Una herramienta genera automáticamente documentación de APIs y detecta diferencias cuando cambia la fuente | VERIFIED | [Generación y detección de cambios](VERIFICATION_REPORT.md#s22-11) |
| S22-12 | Los ejemplos publicados se ejecutan con el SDK y producen el resultado documentado | VERIFIED | [Ejemplos ejecutables](VERIFICATION_REPORT.md#s22-12) |
| S22-13 | Las herramientas de perfilado localizan consumo de CPU y memoria por recurso en un escenario medible | VERIFIED | [CPU y memoria por recurso](VERIFICATION_REPORT.md#s22-13) |
| S22-14 | Las herramientas de diagnóstico recogen información suficiente para reproducir errores de carga o ejecución | VERIFIED | [Diagnóstico reproducible](VERIFICATION_REPORT.md#s22-14) |
| S22-15 | Las herramientas de migración convierten los elementos portables de recursos Lua de ecosistemas previos e identifican lo que requiere adaptación | VERIFIED | [Migración comprobada](VERIFICATION_REPORT.md#s22-15) |
| S22-16 | El analizador de compatibilidad identifica capacidades, dependencias y construcciones incompatibles de un recurso | VERIFIED | [Análisis de compatibilidad](VERIFICATION_REPORT.md#s22-16) |
| S22-17 | La herramienta de empaquetado genera un artefacto que el entorno de VIMP puede instalar y verificar | PENDING | Recorrido de empaquetado, instalación y carga del recurso |
| S22-18 | El framework de pruebas ejecuta casos de recursos y distingue resultados correctos, fallos y errores de carga | PENDING | Suite de un recurso de ejemplo con resultados esperados |
| S22-19 | Se mide el tiempo y los pasos necesarios para crear y ejecutar un recurso en VIMP y se eliminan los pasos evitables detectados | PENDING | Medición reproducible del recorrido inicial y propuesta verificada de mejora |

## 23. Sistema de distribución de recursos

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S23-01 | Un repositorio de recursos permite publicar, localizar y obtener versiones de paquetes | PENDING | Recorrido de publicación y descarga desde un repositorio de prueba |
| S23-02 | Las versiones semánticas distinguen cambios mayores, menores y correcciones, y se ordenan según sus reglas | PENDING | Pruebas de versionado, precedencia y rangos |
| S23-03 | El resolvedor elige dependencias compatibles y diagnostica conflictos de versiones | PENDING | Pruebas de grafos de dependencias compatibles y conflictivos |
| S23-04 | La instalación automática descarga, verifica y coloca el recurso y las dependencias resueltas | PENDING | Instalación repetible en una instancia limpia |
| S23-05 | Una actualización sustituye la versión instalada según la política de compatibilidad seleccionada | PENDING | Pruebas de actualización con versiones candidatas distintas |
| S23-06 | Los archivos de bloqueo fijan la resolución completa e instalan las mismas versiones en entornos limpios | PENDING | Comparación de dos instalaciones a partir del mismo archivo de bloqueo |
| S23-07 | La verificación de integridad identifica y rechaza un artefacto dañado | PENDING | Prueba con sumas válidas y contenido alterado de un artefacto de ensayo |
| S23-08 | La verificación de firmas acepta paquetes firmados por claves de confianza y rechaza firmas inválidas | PENDING | Pruebas con claves y artefactos de ensayo |
| S23-09 | La caché reutiliza descargas verificadas y distingue entradas por versión e integridad | PENDING | Prueba de instalación repetida y reemplazo de una entrada inválida |
| S23-10 | La reversión recupera la última versión utilizable y sus dependencias tras una actualización fallida | PENDING | Prueba de actualización fallida y restauración operativa |
| S23-11 | El instalador verifica la compatibilidad declarada de cada paquete con el destino | PENDING | Matriz de paquetes compatibles e incompatibles por versión |
| S23-12 | Los metadatos del paquete se pueden publicar, consultar y validar contra su esquema | PENDING | Esquema versionado y pruebas de lectura y validación |
| S23-13 | El análisis defensivo de paquetes informa riesgos de dependencias y configuraciones antes de publicar o instalar | PENDING | Prueba con avisos y metadatos de ensayo verificables |
| S23-14 | Una comunidad puede distribuir e instalar recursos desde un repositorio propio con el servicio central de VIMP deshabilitado | PENDING | Recorrido de publicación, resolución e instalación desde infraestructura independiente |

## 24. Sistema avanzado de pruebas

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S24-01 | Los clientes sin interfaz se conectan y ejecutan escenarios sin sesión gráfica | PENDING | Prueba en un agente de CI sin interfaz gráfica |
| S24-02 | Los bots automatizados ejecutan acciones configurables y reportan resultados individuales | PENDING | Ejecución por lotes de bots con acciones verificables |
| S24-03 | El simulador genera perfiles de jugadores con ritmos y acciones representativos y controlables | PENDING | Escenario con perfiles de actividad distintos |
| S24-04 | El simulador reproduce patrones seleccionables de volumen y frecuencia del tráfico de juego | PENDING | Trazas de carga esperada y tráfico observado |
| S24-05 | El simulador ejecuta recorridos de vehículos y valida su estado observado | PENDING | Escenario de vehículo con trayectoria y estado esperados |
| S24-06 | El simulador crea, actualiza y retira entidades dentro de un escenario comprobable | PENDING | Prueba de ciclo de vida de entidades |
| S24-07 | El simulador carga recursos Lua y reproduce acciones y fallos de scripts controlados | PENDING | Escenario con recursos de ejemplo y fallo conocido |
| S24-08 | Una sesión puede grabarse con eventos, tiempos y datos suficientes para reproducir el escenario | PENDING | Grabación inspeccionable de una sesión de ensayo |
| S24-09 | Una sesión grabada puede reproducirse y comprobarse contra el resultado de referencia | PENDING | Prueba de reproducción sobre una grabación fija |
| S24-10 | Se pueden capturar estados completos de los componentes seleccionados en puntos del escenario | PENDING | Capturas de estado de una ejecución conocida |
| S24-11 | Una herramienta compara snapshots y localiza diferencias de estado entre ejecuciones | PENDING | Comparación de capturas iguales y con una diferencia conocida |
| S24-12 | Los escenarios aplican latencia configurable y registran el retardo observado | PENDING | Perfil de latencia y comprobación con métricas de sesión |
| S24-13 | Los escenarios aplican pérdida de paquetes configurable y registran la pérdida observada | PENDING | Perfil de pérdida y comprobación con métricas de transporte |
| S24-14 | Los escenarios simulan desconexiones y comprueban el comportamiento de sesión y recuperación | PENDING | Prueba con interrupción y reconexión controladas |
| S24-15 | La suite reproduce fallos históricos y comprueba que las correcciones se conservan | PENDING | Casos de regresión asociados a cambios del repositorio |
| S24-16 | La suite verifica operaciones simultáneas y la consistencia de sus resultados | PENDING | Escenarios concurrentes con invariantes comprobadas |
| S24-17 | La suite comprueba controles de acceso, límites de entrada y manejo defensivo de fallos | PENDING | Pruebas locales de seguridad con resultados esperados |
| S24-18 | El banco de carga ejecuta perfiles parametrizados y registra resultados y errores | PENDING | Ejecución registrada con perfiles de carga escalonados |
| S24-19 | Las pruebas prolongadas registran duración, fallos y evolución de métricas durante toda la ejecución | PENDING | Informe y series temporales de una corrida sostenida |
| S24-20 | Un escenario repetido con la misma configuración, datos y semilla produce resultados deterministas dentro del alcance documentado | PENDING | Comparación automatizada de ejecuciones equivalentes |
| S24-21 | CI/CD ejecuta automáticamente las pruebas configuradas y publica sus resultados | PENDING | Ejecución de la canalización y artefactos de pruebas |
| S24-22 | Las herramientas de VIMP demuestran una ventaja global en una evaluación equivalente, con resultados por cobertura, automatización, reproducción y diagnóstico | PENDING | Matriz de herramientas, metodología común y evidencias de ejecución |

## 25. Escalabilidad extrema

| ID | Criterio | Estado | Evidencia o dependencia |
| --- | --- | --- | --- |
| S25-01 | El laboratorio evalúa un escenario de 16 clientes y publica el resultado con su perfil de actividad | PENDING | Informe de carga de 16 clientes y parámetros de ejecución |
| S25-02 | El laboratorio evalúa un escenario de 32 clientes y publica el resultado con su perfil de actividad | PENDING | Informe de carga de 32 clientes y parámetros de ejecución |
| S25-03 | El laboratorio evalúa un escenario de 64 clientes y publica el resultado con su perfil de actividad | PENDING | Informe de carga de 64 clientes y parámetros de ejecución |
| S25-04 | El laboratorio evalúa un escenario de 100 clientes y publica el resultado con su perfil de actividad | PENDING | Informe de carga de 100 clientes y parámetros de ejecución |
| S25-05 | El laboratorio evalúa un escenario de 250 clientes y publica el resultado con su perfil de actividad | PENDING | Informe de carga de 250 clientes y parámetros de ejecución |
| S25-06 | El laboratorio evalúa un escenario de 500 clientes y publica el resultado con su perfil de actividad | PENDING | Informe de carga de 500 clientes y parámetros de ejecución |
| S25-07 | El laboratorio evalúa un escenario de 1.000 clientes y publica el resultado con su perfil de actividad | PENDING | Informe de carga de 1.000 clientes y parámetros de ejecución |
| S25-08 | El laboratorio evalúa un escenario de 2.000 clientes y publica el resultado con su perfil de actividad | PENDING | Informe de carga de 2.000 clientes y parámetros de ejecución |
| S25-09 | El laboratorio evalúa 5.000 clientes como objetivo experimental y registra el alcance y las limitaciones del ensayo | PENDING | Informe experimental de 5.000 clientes cuando el entorno lo permita |
| S25-10 | La revisión de escalabilidad identifica y justifica cada límite fijo de sesiones, entidades, tamaño de paquetes y snapshots, y elimina los límites arbitrarios de prototipos | PENDING | Inventario de límites, decisiones técnicas y mediciones de capacidad |
| S25-11 | Las pruebas aumentan la carga por escalones acordes con el hardware y los recursos disponibles | PENDING | Plan de progresión y resultados por escalón |
| S25-12 | Los informes registran el consumo de CPU durante la ejecución de carga | PENDING | Serie de uso de CPU y descripción del equipo |
| S25-13 | Los informes registran el consumo de RAM durante la ejecución de carga | PENDING | Serie de uso de memoria y método de medición |
| S25-14 | Los informes calculan la latencia media y los percentiles p95 y p99 a partir del mismo conjunto de muestras | PENDING | Distribución de latencia, volumen de muestras e intervalo |
| S25-15 | Los informes registran jitter con una definición de cálculo documentada | PENDING | Serie de tiempos y métrica de variación |
| S25-16 | Los informes registran la pérdida de paquetes por escenario | PENDING | Contadores de transporte y método de medición |
| S25-17 | Los informes registran el ancho de banda con unidades y dirección del tráfico | PENDING | Contadores de bytes y tiempo de observación |
| S25-18 | Los informes registran paquetes por segundo con una ventana de medición explícita | PENDING | Contadores de paquetes e intervalos |
| S25-19 | Los informes registran la frecuencia de ticks alcanzada bajo carga | PENDING | Contadores de ticks y observación temporal |
| S25-20 | Los informes registran la duración de ticks y su variación durante la carga | PENDING | Medición de duración por tick |
| S25-21 | Los informes miden el tiempo de serialización durante la carga | PENDING | Instrumentación de la fase de serialización |
| S25-22 | Los informes miden el tiempo de procesamiento del servidor durante la carga | PENDING | Instrumentación de las fases de procesamiento |
| S25-23 | Los informes registran cuántas entidades se sincronizan en cada perfil ensayado | PENDING | Contadores de entidades sincronizadas en servidor y clientes |
| S25-24 | Los informes registran el número de recursos Lua activos y los perfiles ejecutados | PENDING | Inventario de recursos y métricas del runtime |
| S25-25 | Los informes calculan el consumo por jugador y especifican el denominador y las condiciones del ensayo | PENDING | Métricas de consumo, actividad y conteo de jugadores |
| S25-26 | Los informes cuantifican la precisión de la sincronización frente al estado autoritativo | PENDING | Comparación de estados con errores y muestreo documentados |
| S25-27 | Los informes registran la estabilidad mediante fallos, desconexiones y evolución de métricas durante el ensayo | PENDING | Trazas de la ejecución y resumen de estabilidad |
| S25-28 | El laboratorio ejecuta escenarios de carga prolongados cuando el entorno lo permite y documenta duración y perfil | PENDING | Informe de una ejecución sostenida y condiciones del entorno |
| S25-29 | Los resultados distinguen sesiones conectadas, bots inactivos y jugadores con carga representativa, y reservan cualquier afirmación sobre 5.000 jugadores reales a evidencia de esa carga | PENDING | Informe con actividad por cliente, método de medición y alcance de las conclusiones |

## Controles de cierre

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| G01 | Identificar los requisitos originales y documentar sus dependencias | VERIFIED | [Revisión de entrada](VERIFICATION_REPORT.md#entrada-del-bloque-05) |
| G02 | Revisar archivos modificados, nuevos y dependencias | PENDING | Revisión de cierre de S21 a S25 |
| G03 | Comprobar licencias y procedencia | PENDING | Revisión de cierre de S21 a S25 |
| G04 | Compilar las configuraciones aplicables sobre la revisión de cierre | PENDING | Revisión de cierre de S21 a S25 |
| G05 | Pasar todas las pruebas aplicables de S16 a S20 | PENDING | Revisión de cierre de S21 a S25 |
| G06 | Verificar integración, estabilidad y regresiones | PENDING | Revisión de cierre de S21 a S25 |
| G07 | Completar la revisión defensiva de seguridad y estabilidad | PENDING | Revisión de cierre de S21 a S25 |
| G08 | Medir rendimiento con escenarios reproducibles | PENDING | Revisión de cierre de S21 a S25 |
| G09 | Actualizar documentación y contratos | PENDING | Revisión de cierre de S21 a S25 |
| G10 | Vincular evidencias con cada tarea y revisión | PENDING | Revisión de cierre de S21 a S25 |
| G11 | Superar la auditoría independiente del SHA de cierre | PENDING | Revisión de cierre de S21 a S25 |
| G12 | Consolidar y cotejar el acta de cierre | PENDING | Revisión de cierre de S21 a S25 |
