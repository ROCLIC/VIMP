# Seguridad de la versión 0.0.7

El servidor escucha en `127.0.0.1` por defecto. El objetivo de esta entrega es desarrollo y
validación local de la infraestructura. La autenticación y las pruebas de carga o red adversa
son trabajo pendiente antes de operar un servicio público.

## Controles implementados

- Configuración limitada a 16 KiB; claves, tipos, rangos y duplicados validados.
- IPv4 canónica, puerto no nulo y valores de temporización coherentes.
- Paquetes de hasta 256 bytes, cabecera fija, versión exacta y longitudes comprobadas.
- Cadenas acotadas y sin caracteres de control, para evitar inyección de líneas en logs.
- Rechazo de mensajes en dirección o estado incorrectos y sesiones ligadas a su conexión.
- Capacidades requeridas verificadas antes de asignar sesión; capacidades opcionales desconocidas ignoradas.
- Snapshots en dirección servidor a cliente, asociados a una sesión y limitados a 249 bytes.
- Cadencia máxima de 20 snapshots por segundo por cliente y búfer de hasta 32 snapshots.
- Cola de movimiento de 32 entradas y control limitado a la entidad asignada por el servidor.
- El servidor autoriza una sola sesión conductora por vehículo y valida el catálogo por sesión.
- Lua carga texto indicado por el operador y expone únicamente matemáticas y operaciones sobre objetos propios.
- Cada script tiene límites de memoria, instrucciones, tamaño y operaciones por llamada.
- Ventana fija de 64 muestras RTT; PONG duplicados, no solicitados, caducados o sobrescritos no renuevan actividad.
- Límite de plazas que incluye conexiones pendientes de handshake.
- Timeout para conexiones sin saludo y sesiones sin actividad válida.
- Cuotas por conexión y ventana fija de un segundo para mensajes y bytes recibidos.
- Colas GNS por conexión: recepción 32 KiB/128 mensajes; envío 32 KiB; mensaje máximo 256.
- Presupuesto de 256 mensajes recibidos por tick del servidor y 128 por poll del cliente.
- Primer paquete inválido o exceso de cuota provoca cierre; no se acumulan cadenas arbitrarias
  ni un historial ilimitado de mensajes dentro de la aplicación.
- RAII para runtime, sockets y mensajes; cierre con plazos acotados.

La cuota se aplica a bytes VIMP, sin contar cabeceras UDP/GNS. La ventana fija admite una
ráfaga de hasta dos cuotas cerca de su frontera; no es un token bucket. Los límites de colas
no incluyen toda la memoria interna del transporte y no representan un límite global de RAM.
El límite de `maxPlayers` no constituye una capacidad de rendimiento demostrada.

## Identidad y transporte

Se usa `IP_AllowWithoutAuth=1` para conexiones IP directas sin autoridad de certificados de
identidad. Se mantiene el transporte de GNS y sus mecanismos criptográficos predeterminados;
VIMP todavía no autentica cuentas ni la identidad del servidor. No configura certificados
de una autoridad propia ni un servicio de confianza. No se debe interpretar una sesión o un
nonce como un secreto, una cuenta, un token de autorización o protección de identidad.

Los identificadores son monotónicos dentro de un objeto Server y no se reutilizan tras una
desconexión. No persisten entre procesos, no son globalmente únicos y no permiten restaurar
una sesión anterior. Reconectar el mismo objeto cliente crea una sesión distinta y limpia
su estado anterior. Los nombres enviados por clientes no les otorgan permisos.

## Límites pendientes

No se han implementado autenticación, autorización administrativa, protección anti-cheat,
mitigación de DDoS, cuotas por IP, reputación, aislamiento de scripts en procesos ni distribución firmada.
Las conexiones que están negociando dentro de GNS antes del callback siguen sujetas a los
controles internos de esa biblioteca; las cuotas VIMP comienzan cuando la aplicación acepta.
La prueba local de dos clientes no mide resistencia frente a un atacante ni escalabilidad.

Las funciones públicas Server, Client y adaptadores requieren llamadas desde el hilo de
aplicación. Sus referencias deben vivir más que los objetos que dependen de ellas. El orden
usado por los ejecutables es la referencia de composición.

## Evolución

Antes de abrir un servicio a Internet, definir identidad y confianza del servidor, políticas
de exposición y despliegue, control de admisión por origen y supervisión de recursos. Añadir
pruebas probabilísticas de pérdida/reordenamiento, fuzzing con sanitizers y carga sostenida.
Ya existen pruebas deterministas de pérdida total, retraso y respuestas reordenadas. Los sanitizers
están disponibles como opción CMake en Linux, pero su ejecución no está validada en esta entrega.

Cualquier adaptador de videojuegos debe utilizar interfaces y materiales autorizados. Este
repositorio no contiene código filtrado, archivos de Rockstar ni ports de juegos.
