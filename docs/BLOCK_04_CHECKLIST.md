# VIMP · Lista de comprobación del bloque 04

Secciones 16 a 20 de la directiva por bloques. La [revisión de entrada](VERIFICATION_REPORT.md#entrada-del-bloque-04) documenta la base y sus dependencias.

## 16. Base de datos y persistencia

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S16-01 | Ejecutar el contrato de almacenamiento mediante un adaptador SQLite. | VERIFIED | [Conformidad de SQLite](VERIFICATION_REPORT.md#s16-01) |
| S16-02 | Ejecutar el mismo contrato de almacenamiento mediante un adaptador PostgreSQL. | VERIFIED | [PostgreSQL con libpq](VERIFICATION_REPORT.md#s16-02) |
| S16-03 | Ejecutar el mismo contrato de almacenamiento mediante un adaptador MySQL. | VERIFIED | [MySQL con InnoDB](VERIFICATION_REPORT.md#s16-03) |
| S16-04 | Ejecutar el mismo contrato de almacenamiento mediante un adaptador MariaDB. | VERIFIED | [MariaDB en instancia aislada](VERIFICATION_REPORT.md#s16-04) |
| S16-05 | Ejecutar consultas asíncronas y entregar resultados o errores al solicitante correcto. | VERIFIED | [Entrega asíncrona aislada](VERIFICATION_REPORT.md#s16-05) |
| S16-06 | Limitar y reutilizar conexiones mediante un pool y gestionar su agotamiento. | VERIFIED | [Pool acotado](VERIFICATION_REPORT.md#s16-06) |
| S16-07 | Confirmar y revertir transacciones conservando las invariantes de datos. | VERIFIED | [Lotes atómicos](VERIFICATION_REPORT.md#s16-07) |
| S16-08 | Ejecutar sentencias preparadas con parámetros tipados y validar su reutilización. | VERIFIED | [Reutilización de sentencias preparadas](VERIFICATION_REPORT.md#s16-08) |
| S16-09 | Ejecutar migraciones sobre datos existentes y verificar el resultado y la recuperación ante errores. | VERIFIED | [Migración transaccional de datos existentes](VERIFICATION_REPORT.md#s16-09) |
| S16-10 | Comprobar los índices requeridos y su efecto en consultas representativas. | VERIFIED | [Índice compuesto y coste de búsqueda](VERIFICATION_REPORT.md#s16-10) |
| S16-11 | Verificar la lectura, invalidación y consistencia de la caché de datos. | VERIFIED | [Coherencia de caché entre conexiones](VERIFICATION_REPORT.md#s16-11) |
| S16-12 | Generar copias de seguridad consistentes durante la operación prevista. | VERIFIED | [Copias consistentes sin sobrescritura](VERIFICATION_REPORT.md#s16-12) |
| S16-13 | Restaurar una copia y comprobar la integridad y disponibilidad de los datos. | VERIFIED | [Restaurar y volver a leer](VERIFICATION_REPORT.md#s16-13) |
| S16-14 | Reconectar el adaptador tras la pérdida de la conexión y validar el tratamiento de operaciones pendientes. | VERIFIED | [Reconexión con solicitudes pendientes](VERIFICATION_REPORT.md#s16-14) |
| S16-15 | Clasificar errores de almacenamiento y devolver resultados diagnósticos al recurso consumidor. | VERIFIED | [Diagnósticos de almacenamiento para Lua](VERIFICATION_REPORT.md#s16-15) |
| S16-16 | Identificar la versión del esquema y controlar la apertura de versiones incompatibles. | VERIFIED | [Control de versión del esquema](VERIFICATION_REPORT.md#s16-16) |
| S16-17 | Persistir usuarios y verificar su recuperación posterior. | VERIFIED | [Usuarios entre procesos](VERIFICATION_REPORT.md#s16-17) |
| S16-18 | Persistir personajes y restaurar sus atributos y asociaciones. | VERIFIED | [Personajes por cuenta](VERIFICATION_REPORT.md#s16-18) |
| S16-19 | Persistir inventarios y comprobar la recuperación de artículos y cantidades. | VERIFIED | [Artículos por personaje](VERIFICATION_REPORT.md#s16-19) |
| S16-20 | Persistir vehículos y restaurar el estado asociado a cada identificador. | VERIFIED | [Estado de vehículos](VERIFICATION_REPORT.md#s16-20) |
| S16-21 | Persistir economía y verificar saldos y registros de operaciones. | VERIFIED | [Movimientos y saldos](VERIFICATION_REPORT.md#s16-21) |
| S16-22 | Persistir propiedades y restaurar sus relaciones de titularidad. | VERIFIED | [Titularidad de propiedades](VERIFICATION_REPORT.md#s16-22) |
| S16-23 | Persistir organizaciones y comprobar sus miembros y datos asociados. | VERIFIED | [Organizaciones y miembros](VERIFICATION_REPORT.md#s16-23) |
| S16-24 | Persistir configuraciones y recuperar los valores esperados tras reiniciar. | VERIFIED | [Preferencias por cuenta](VERIFICATION_REPORT.md#s16-24) |
| S16-25 | Persistir estados del mundo y restaurar una representación consistente. | VERIFIED | [Estado del mundo](VERIFICATION_REPORT.md#s16-25) |
| S16-26 | Verificar que las operaciones de almacenamiento mantienen el hilo principal dentro del presupuesto de tick incluso bajo carga de E/S. | VERIFIED | [Tick bajo carga de escritura](VERIFICATION_REPORT.md#s16-26) |
| S16-27 | Verificar consistencia de los datos después de un reinicio ordenado. | VERIFIED | [Cierre con transacciones pendientes](VERIFICATION_REPORT.md#s16-27) |
| S16-28 | Verificar consistencia ante desconexiones durante operaciones de almacenamiento. | VERIFIED | [Salida durante escrituras bloqueadas](VERIFICATION_REPORT.md#s16-28) |
| S16-29 | Verificar consistencia después de fallos inesperados durante la escritura o recuperación. | VERIFIED | [Recuperación tras interrupción](VERIFICATION_REPORT.md#s16-29) |

## 17. Framework de roleplay modular

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S17-01 | Publicar un framework oficial de referencia como conjunto de recursos ejecutables de VIMP. | VERIFIED | [Distribución oficial de recursos de roleplay](VERIFICATION_REPORT.md#s17-01) |
| S17-02 | Verificar que el framework es independiente del núcleo y que el servidor arranca sin sus recursos. | VERIFIED | [Arranque independiente](VERIFICATION_REPORT.md#s17-02) |
| S17-03 | Demostrar que una comunidad puede sustituir el framework completo por recursos propios mediante APIs públicas. | VERIFIED | [Sustitución completa por un recurso comunitario](VERIFICATION_REPORT.md#s17-03) |
| S17-04 | Ofrecer un recurso separado de selección y gestión de varios personajes por cuenta. | VERIFIED | [Selección de personajes](VERIFICATION_REPORT.md#s17-04) |
| S17-05 | Ofrecer un recurso separado que permita guardar, consultar y cambiar un inventario. | VERIFIED | [Inventario persistente](VERIFICATION_REPORT.md#s17-05) |
| S17-06 | Ofrecer un recurso separado de economía con operaciones coherentes y verificables. | VERIFIED | [Economía en céntimos](VERIFICATION_REPORT.md#s17-06) |
| S17-07 | Ofrecer un recurso separado de bancos con consulta y movimientos de cuenta. | VERIFIED | [Movimientos bancarios](VERIFICATION_REPORT.md#s17-07) |
| S17-08 | Ofrecer un recurso separado que asigne trabajos y gestione sus acciones. | VERIFIED | [Empleos y turnos](VERIFICATION_REPORT.md#s17-08) |
| S17-09 | Ofrecer un recurso separado de policía y sus flujos autorizados. | VERIFIED | [Intervenciones policiales autorizadas](VERIFICATION_REPORT.md#s17-09) |
| S17-10 | Ofrecer un recurso separado de servicios médicos y sus flujos de atención. | VERIFIED | [Flujo de atención médica](VERIFICATION_REPORT.md#s17-10) |
| S17-11 | Ofrecer un recurso separado que gestione organizaciones y miembros. | VERIFIED | [Organizaciones y miembros](VERIFICATION_REPORT.md#s17-11) |
| S17-12 | Ofrecer un recurso separado que gestione bandas y sus miembros. | VERIFIED | [Bandas y bajas voluntarias](VERIFICATION_REPORT.md#s17-12) |
| S17-13 | Ofrecer un recurso separado que gestione propiedades y titularidad. | VERIFIED | [Propiedades y cambio de titular](VERIFICATION_REPORT.md#s17-13) |
| S17-14 | Ofrecer un recurso separado que registre, almacene y recupere vehículos de un garaje. | VERIFIED | [Registro y recuperación en garaje](VERIFICATION_REPORT.md#s17-14) |
| S17-15 | Ofrecer un recurso separado de gestión de vehículos y sus relaciones de propiedad. | VERIFIED | [Titularidad compartida con garaje](VERIFICATION_REPORT.md#s17-15) |
| S17-16 | Ofrecer un recurso separado de tiendas con compras y modificaciones de inventario verificables. | VERIFIED | [Compra y cobro en una escritura](VERIFICATION_REPORT.md#s17-16) |
| S17-17 | Ofrecer un recurso separado de administración con acciones autorizadas. | VERIFIED | [Administración desde el anfitrión](VERIFICATION_REPORT.md#s17-17) |
| S17-18 | Ofrecer un recurso separado que aplique permisos a las acciones de roleplay. | VERIFIED | [Permisos antes de ejecutar acciones](VERIFICATION_REPORT.md#s17-18) |
| S17-19 | Ofrecer un recurso separado que registre eventos y acciones de los módulos de roleplay. | VERIFIED | [Registro de actividad del conjunto](VERIFICATION_REPORT.md#s17-19) |
| S17-20 | Ejecutar un escenario completo de roleplay que conecte los módulos de referencia exclusivamente mediante APIs públicas de VIMP. | VERIFIED | [Recorrido integrado de roleplay](VERIFICATION_REPORT.md#s17-20) |

## 18. Anticheat y seguridad

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S18-01 | Mantener la autoridad sobre estados y acciones en el servidor y verificar su aplicación en cada frontera de confianza. | VERIFIED | [Autoridad por frontera](VERIFICATION_REPORT.md#s18-01) |
| S18-02 | Validar estrictamente los paquetes antes de procesarlos y comprobar el rechazo seguro de datos inválidos. | VERIFIED | [Validación del protocolo](VERIFICATION_REPORT.md#s18-02) |
| S18-03 | Autenticar clientes y operadores mediante el mecanismo previsto para cada frontera. | VERIFIED | [Accesos privados y operador](VERIFICATION_REPORT.md#s18-03) |
| S18-04 | Comprobar que la repetición de mensajes que requieren unicidad no produce un efecto adicional. | VERIFIED | [Uso único de credenciales y mensajes](VERIFICATION_REPORT.md#s18-04) |
| S18-05 | Validar esquema, origen y autorización de eventos antes de entregarlos. | VERIFIED | [Origen y autorización de eventos](VERIFICATION_REPORT.md#s18-05) |
| S18-06 | Aplicar límites de tasa y verificar la recuperación al terminar el exceso. | VERIFIED | [Cuotas y recuperación](VERIFICATION_REPORT.md#s18-06) |
| S18-07 | Aplicar límites de tamaño o cantidad de mensajes según el contrato del canal. | VERIFIED | [Límites de mensajes y colas](VERIFICATION_REPORT.md#s18-07) |
| S18-08 | Controlar permisos y registrar rechazos de operaciones no autorizadas. | VERIFIED | [Rechazos por rol y contexto](VERIFICATION_REPORT.md#s18-08) |
| S18-09 | Validar movimientos respecto a la posición, el tiempo y las reglas del servidor. | VERIFIED | [Movimiento autoritativo](VERIFICATION_REPORT.md#s18-09) |
| S18-10 | Validar que cada acción respeta sus precondiciones autoritativas. | VERIFIED | [Precondiciones de acciones](VERIFICATION_REPORT.md#s18-10) |
| S18-11 | Prevenir la duplicación de entidades al repetir o superponer solicitudes legítimas. | VERIFIED | [Unicidad de entidades](VERIFICATION_REPORT.md#s18-11) |
| S18-12 | Proteger las transacciones frente a operaciones no autorizadas o parciales y comprobar las invariantes resultantes. | VERIFIED | [Autorización y atomicidad de operaciones](VERIFICATION_REPORT.md#s18-12) |
| S18-13 | Rechazar cambios de estado que llegan desde un origen sin autoridad sobre ese estado. | VERIFIED | [Origen autoritativo de la réplica](VERIFICATION_REPORT.md#s18-13) |
| S18-14 | Establecer, renovar e invalidar sesiones con controles verificables de identidad y expiración. | VERIFIED | [Renovación e invalidación de sesiones](VERIFICATION_REPORT.md#s18-14) |
| S18-15 | Persistir y aplicar baneos conforme al ámbito y la duración configurados. | VERIFIED | [Baneos privados con ámbito y vencimiento](VERIFICATION_REPORT.md#s18-15) |
| S18-16 | Aplicar y revertir sanciones conforme a los permisos y reglas de operación. | VERIFIED | [Aplicación y retirada de sanciones](VERIFICATION_REPORT.md#s18-16) |
| S18-17 | Registrar los eventos de seguridad necesarios para investigar incidentes. | VERIFIED | [Eventos de seguridad consultables](VERIFICATION_REPORT.md#s18-17) |
| S18-18 | Registrar y consultar acciones administrativas con identidad, acción y momento verificables. | VERIFIED | [Auditoría de sanciones administrativas](VERIFICATION_REPORT.md#s18-18) |
| S18-19 | Aislar recursos y limitar su acceso a estados o funciones de otros recursos. | VERIFIED | [Aislamiento de recursos](VERIFICATION_REPORT.md#s18-19) |
| S18-20 | Almacenar y utilizar credenciales con controles de acceso y exclusión de registros sensibles. | VERIFIED | [Acceso a credenciales y exclusión de registros](VERIFICATION_REPORT.md#s18-20) |
| S18-21 | Proteger las APIs con autenticación, permisos y validación según su ámbito de exposición. | VERIFIED | [Autorización y validación de APIs](VERIFICATION_REPORT.md#s18-21) |
| S18-22 | Verificar integridad de artefactos y datos que requieren un origen verificable. | VERIFIED | [Origen verificable de recursos e invitaciones](VERIFICATION_REPORT.md#s18-22) |
| S18-23 | Ejecutar las pruebas defensivas dentro del entorno autorizado de VIMP y registrar su alcance. | VERIFIED | [Entorno propio de validación](VERIFICATION_REPORT.md#s18-23) |
| S18-24 | Aplicar fuzzing defensivo a parsers y comprobar que fallan de forma controlada. | VERIFIED | [Datos generados para el parser de configuración](VERIFICATION_REPORT.md#s18-24) |
| S18-25 | Aplicar fuzzing defensivo a los límites de serialización y deserialización. | VERIFIED | [Límites del ciclo de serialización](VERIFICATION_REPORT.md#s18-25) |
| S18-26 | Aplicar fuzzing defensivo a mensajes y transiciones del protocolo de VIMP. | VERIFIED | [Entrega de mensajes y transiciones](VERIFICATION_REPORT.md#s18-26) |
| S18-27 | Aplicar fuzzing defensivo a otras entradas no confiables de VIMP y medir cobertura de sus validaciones. | VERIFIED | [Cobertura de valores persistidos](VERIFICATION_REPORT.md#s18-27) |
| S18-28 | Comprobar que las protecciones recurren a mecanismos y controladores no invasivos y preservan la privacidad de los usuarios. | VERIFIED | [Revisión de privacidad y controladores](VERIFICATION_REPORT.md#s18-28) |

## 19. Launcher profesional

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S19-01 | Comparar el alcance y el rendimiento del launcher de VIMP con referencias documentadas y mostrar mejoras medibles en recorridos de uso equivalentes. | VERIFIED | [Comparación reproducible del launcher](VERIFICATION_REPORT.md#s19-01) |
| S19-02 | Validar una interfaz actual del launcher con recorridos claros de búsqueda, selección y conexión. | VERIFIED | [Interfaz de exploración y conexión](VERIFICATION_REPORT.md#s19-02) |
| S19-03 | Medir inicio, respuesta y consumo del launcher con un directorio representativo. | VERIFIED | [Perfil de rendimiento en Windows](VERIFICATION_REPORT.md#s19-03) |
| S19-04 | Autenticar al usuario y verificar el estado de autenticación y cierre. | VERIFIED | [Sesión de jugador en el launcher](VERIFICATION_REPORT.md#s19-04) |
| S19-05 | Crear, elegir y recuperar perfiles de usuario. | VERIFIED | [Perfiles de jugador por cuenta](VERIFICATION_REPORT.md#s19-05) |
| S19-06 | Consultar y mostrar un directorio de servidores utilizable desde el launcher. | VERIFIED | [Directorio de servidores utilizable](VERIFICATION_REPORT.md#s19-06) |
| S19-07 | Buscar servidores mediante términos y comprobar coincidencias reproducibles. | VERIFIED | [Búsqueda reproducible](VERIFICATION_REPORT.md#s19-07) |
| S19-08 | Combinar filtros avanzados y verificar el conjunto de resultados. | VERIFIED | [Filtros de ocupación y texto](VERIFICATION_REPORT.md#s19-08) |
| S19-09 | Añadir, recuperar y retirar servidores favoritos. | VERIFIED | [Favoritos persistentes](VERIFICATION_REPORT.md#s19-09) |
| S19-10 | Consultar el historial de conexiones registradas. | VERIFIED | [Historial local de conexiones](VERIFICATION_REPORT.md#s19-10) |
| S19-11 | Conectar con Quick Join según la selección rápida configurada. | VERIFIED | [Conexión rápida persistente](VERIFICATION_REPORT.md#s19-11) |
| S19-12 | Conectar directamente mediante un host y un puerto válidos. | VERIFIED | [Conexión directa al dedicado](VERIFICATION_REPORT.md#s19-12) |
| S19-13 | Aceptar una invitación válida y tramitar la conexión al destino indicado. | VERIFIED | [Invitación al destino seleccionado](VERIFICATION_REPORT.md#s19-13) |
| S19-14 | Conectar a servidores privados conforme a su requisito de acceso. | VERIFIED | [Admisión a servidor privado](VERIFICATION_REPORT.md#s19-14) |
| S19-15 | Mostrar el estado actualizado de cada servidor y su transición offline. | VERIFIED | [Presencia y transición a desconectado](VERIFICATION_REPORT.md#s19-15) |
| S19-16 | Mostrar ping o latencia observada y distinguir muestras no disponibles. | VERIFIED | [Ping observado de la sesión activa](VERIFICATION_REPORT.md#s19-16) |
| S19-17 | Mostrar la cantidad de jugadores y comprobar su actualización. | VERIFIED | [Ocupación actualizada](VERIFICATION_REPORT.md#s19-17) |
| S19-18 | Verificar la selección de los idiomas ofrecidos por el launcher y su efecto en la interfaz o en los servidores presentados según el control utilizado. | VERIFIED | [Selección de idioma del servidor](VERIFICATION_REPORT.md#s19-18) |
| S19-19 | Mostrar y usar las categorías de servidores para navegar. | VERIFIED | [Navegación por categorías](VERIFICATION_REPORT.md#s19-19) |
| S19-20 | Detectar y aplicar actualizaciones automáticamente según la política configurada. | VERIFIED | [Actualización automática según política](VERIFICATION_REPORT.md#s19-20) |
| S19-21 | Verificar los archivos instalados e identificar ausencias o cambios inesperados. | VERIFIED | [Integridad de la versión activa](VERIFICATION_REPORT.md#s19-21) |
| S19-22 | Reanudar descargas interrumpidas y comprobar la integridad del archivo final. | VERIFIED | [Reanudación con verificación](VERIFICATION_REPORT.md#s19-22) |
| S19-23 | Revertir a una versión válida tras una actualización fallida. | VERIFIED | [Recuperación de una versión válida](VERIFICATION_REPORT.md#s19-23) |
| S19-24 | Gestionar la caché local y comprobar su invalidación y limpieza. | VERIFIED | [Caché de descargas](VERIFICATION_REPORT.md#s19-24) |
| S19-25 | Mostrar diagnósticos accionables de errores de conexión, directorio y actualización. | VERIFIED | [Diagnósticos de conexión y actualización](VERIFICATION_REPORT.md#s19-25) |
| S19-26 | Modificar y recuperar la configuración del launcher. | VERIFIED | [Preferencias de sesión persistentes](VERIFICATION_REPORT.md#s19-26) |
| S19-27 | Validar accesibilidad de los recorridos principales mediante teclado, foco y nombres accesibles. | VERIFIED | [Teclado, foco y nombres accesibles](VERIFICATION_REPORT.md#s19-27) |
| S19-28 | Firmar y verificar actualizaciones antes de activarlas y comprobar el rechazo de artefactos no verificables. | VERIFIED | [Firma de versiones de Windows](VERIFICATION_REPORT.md#s19-28) |
| S19-29 | Medir y comprobar que el actualizador solo descarga los archivos necesarios para el cambio solicitado. | VERIFIED | [Tráfico de actualizaciones parciales](VERIFICATION_REPORT.md#s19-29) |

## 20. Masterlist y servicios centrales

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| S20-01 | Registrar un servidor válido y comprobar su aparición conforme a las reglas de publicación. | VERIFIED | [Registro y visibilidad inicial](VERIFICATION_REPORT.md#s20-01) |
| S20-02 | Actualizar presencia mediante heartbeats autenticados. | VERIFIED | [Renovación autenticada](VERIFICATION_REPORT.md#s20-02) |
| S20-03 | Detectar y publicar transiciones online y offline según vigencia del heartbeat. | VERIFIED | [Vigencia del anuncio](VERIFICATION_REPORT.md#s20-03) |
| S20-04 | Validar y publicar la información de jugadores definida por el servicio. | VERIFIED | [Ocupación y privacidad del jugador](VERIFICATION_REPORT.md#s20-04) |
| S20-05 | Validar y exponer los metadatos de cada servidor. | VERIFIED | [Metadatos persistentes del anuncio](VERIFICATION_REPORT.md#s20-05) |
| S20-06 | Publicar y consultar las etiquetas asignadas a servidores. | VERIFIED | [Etiquetas públicas](VERIFICATION_REPORT.md#s20-06) |
| S20-07 | Publicar y consultar los idiomas anunciados por los servidores. | VERIFIED | [Idiomas publicados](VERIFICATION_REPORT.md#s20-07) |
| S20-08 | Publicar y consultar regiones de servidores. | VERIFIED | [Regiones del directorio](VERIFICATION_REPORT.md#s20-08) |
| S20-09 | Buscar servidores mediante términos y verificar resultados esperados. | VERIFIED | [Búsqueda por términos](VERIFICATION_REPORT.md#s20-09) |
| S20-10 | Paginar los resultados con orden estable y límites comprobados. | VERIFIED | [Paginación estable](VERIFICATION_REPORT.md#s20-10) |
| S20-11 | Aplicar filtros y verificar sus combinaciones válidas. | VERIFIED | [Filtros combinados](VERIFICATION_REPORT.md#s20-11) |
| S20-12 | Registrar y descubrir servidores privados únicamente según sus reglas de visibilidad y acceso. | VERIFIED | [Descubrimiento privado separado](VERIFICATION_REPORT.md#s20-12) |
| S20-13 | Emitir y validar invitaciones válidas para el servidor correspondiente. | VERIFIED | [Invitación vinculada al dedicado](VERIFICATION_REPORT.md#s20-13) |
| S20-14 | Publicar una API de directorio documentada y probar sus contratos con clientes propios. | VERIFIED | [API v1 y clientes propios](VERIFICATION_REPORT.md#s20-14) |
| S20-15 | Aplicar rate limiting a los puntos de entrada del servicio y comprobar el tratamiento del exceso. | VERIFIED | [Límites del servicio HTTP](VERIFICATION_REPORT.md#s20-15) |
| S20-16 | Verificar la identidad del servidor que registra o actualiza su anuncio. | VERIFIED | [Identidad de la publicación](VERIFICATION_REPORT.md#s20-16) |
| S20-17 | Rechazar información falsificada o actualizaciones emitidas por un actor sin autoridad sobre el registro. | VERIFIED | [Integridad de los campos del anuncio](VERIFICATION_REPORT.md#s20-17) |
| S20-18 | Usar y actualizar la caché del directorio sin servir datos fuera de la vigencia definida. | VERIFIED | [Vigencia de la caché pública](VERIFICATION_REPORT.md#s20-18) |
| S20-19 | Monitorizar salud, errores y métricas del servicio de descubrimiento. | VERIFIED | [Salud y métricas del descubrimiento](VERIFICATION_REPORT.md#s20-19) |
| S20-20 | Adoptar la arquitectura más simple que cumpla los requisitos de descubrimiento y medir la necesidad de cada componente distribuido propuesto. | VERIFIED | [Capacidad y arquitectura del directorio](VERIFICATION_REPORT.md#s20-20) |

## Controles de cierre

| ID | Criterio | Estado | Evidencia o dependencia |
|---|---|---|---|
| G01 | Identificar los requisitos originales y documentar sus dependencias | VERIFIED | [Revisión de entrada](VERIFICATION_REPORT.md#entrada-del-bloque-04) |
| G02 | Revisar archivos modificados, nuevos y dependencias | VERIFIED | [Inventario de archivos y dependencias](VERIFICATION_REPORT.md#cierre-04-g02) |
| G03 | Comprobar licencias y procedencia | VERIFIED | [Procedencia y distribución](VERIFICATION_REPORT.md#cierre-04-g03) |
| G04 | Compilar las configuraciones aplicables sobre la revisión de cierre | VERIFIED | [Compilaciones de cierre](VERIFICATION_REPORT.md#cierre-04-g04) |
| G05 | Pasar todas las pruebas aplicables de S16 a S20 | VERIFIED | [Baterías locales y remotas](VERIFICATION_REPORT.md#cierre-04-g05) |
| G06 | Verificar integración, estabilidad y regresiones | VERIFIED | [Integración y estabilidad](VERIFICATION_REPORT.md#cierre-04-g06) |
| G07 | Completar la revisión defensiva de seguridad y estabilidad | VERIFIED | [Revisión defensiva final](VERIFICATION_REPORT.md#cierre-04-g07) |
| G08 | Medir rendimiento con escenarios reproducibles | VERIFIED | [Mediciones de cierre](VERIFICATION_REPORT.md#cierre-04-g08) |
| G09 | Actualizar documentación y contratos | VERIFIED | [Contratos revisados](VERIFICATION_REPORT.md#cierre-04-g09) |
| G10 | Vincular evidencias con cada tarea y revisión | VERIFIED | [Trazabilidad de los 126 criterios](VERIFICATION_REPORT.md#cierre-04-g10) |
| G11 | Superar la auditoría independiente del SHA de cierre | VERIFIED | [Auditoría independiente](VERIFICATION_REPORT.md#auditoría-independiente-del-bloque-04) `b6599c03fe6e78c2722e02e8b729b4230bcb97b1` |
| G12 | Consolidar y cotejar el acta de cierre | VERIFIED | [Acta de cierre](VERIFICATION_REPORT.md#acta-de-cierre-del-bloque-04) |
