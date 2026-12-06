# Validación de VIMP 0.0.1

Fecha de ejecución: **6 de diciembre de 2026**. Plataforma: Windows 10 Pro x64.
Compilación Release con LLVM-MinGW UCRT x64 release 20261202 / Clang 23.1.7 y CMake 4.5.1.
Dependencias instaladas y comprobadas mediante el manifest y baseline fijado de vcpkg.

## Resultado ejecutado

```text
vimp-tests       Passed
vimp-cli-smoke   Passed
100% tests passed, 0 tests failed out of 2
```

`vimp-tests` contiene **32 casos de GoogleTest**, con 0 fallos y 0 errores.
`vimp-cli-smoke` añade una prueba con procesos independientes. La última ejecución completa
local duró 8,43 segundos según CTest. El código se compiló con `-Wall -Wextra -Wpedantic
-Wconversion`; la compilación final no emitió advertencias del proyecto.

## Cobertura comprobada

| Área | Evidencia |
|---|---|
| Núcleo | Inicialización, doble inicialización rechazada, ejecución de ticks, cierre idempotente y tick rate inválido |
| Configuración | Archivo de ejemplo y valores por defecto, tipos/rangos inválidos, duplicados, claves desconocidas, tamaño máximo y archivo inexistente |
| Direcciones | IPv4 canónica válida y rechazo de formatos no admitidos |
| Adaptador | Estado inicial, lectura, actualización, eventos, entidad inexistente y posición no finita |
| Tráfico | Cuotas de mensajes y bytes, y renovación de ventana |
| Serialización | Round-trip de los seis mensajes y bytes de referencia de PING |
| Parser | Todos los prefijos truncados de WELCOME, cabeceras corruptas, campos inválidos, strings, bytes extra y tamaño máximo |
| Entradas aleatorias | 10 000 buffers reproducibles de hasta 299 bytes; prueba básica, no campaña de fuzzing |
| Una conexión | Transporte real por loopback y handshake completo |
| Dos conexiones | Conexiones simultáneas e identificadores distintos |
| IDs | Identificador no reutilizado tras desconectar y conectar otro cliente |
| Ping/pong | Respuestas en ambos sentidos y medición de RTT |
| Desconexión | Solicitud reconocida, liberación de plaza y fallo explícito si falta reconocimiento |
| Capacidad | Rechazo con una sesión activa y también con una conexión pendiente |
| Timeouts | Conexión sin saludo y sesión silenciosa |
| Paquetes de red | Paquete malformado, sesión incorrecta, mensaje antes del saludo, saludo no fiable y saludo duplicado |
| Límites de red | Cierre por cuota de mensajes y, de forma independiente, por cuota de bytes |
| Cierre del servidor | Cliente recibe cierre ordenado, se liberan conexiones y se puede volver a escuchar en el puerto |
| Ejecutables | Servidor + dos clientes, sesiones distintas, solapamiento, RTT real, desconexiones, cierre y argumentos inválidos |

## Evidencia guardada

En `docs/validation/windows-x64/` se conservan copias de los resultados de la ejecución local:

- `test-results.xml`: resultados de GoogleTest, con rutas de fuente relativas al proyecto.
- `cli-smoke.json`: stdout real del servidor y los dos clientes, puerto y sesiones.
- `ctest-output.txt`: registro de CTest de la compilación final.

Los timestamps son los generados por el entorno de prueba; las rutas locales se normalizaron
al directorio del proyecto para conservar evidencia portable.
Los IDs y puertos son los observados durante esa ejecución; no son valores fijos esperados
para un servidor posterior.

## Estado de otras plataformas

Hay presets y un workflow para Windows/MSVC y Linux/GCC. No se ejecutaron localmente esos
compiladores. La presencia de CI no demuestra que haya pasado: el resultado del workflow
debe consultarse en GitHub para el commit correspondiente.

La primera ejecución remota del commit `2140f3b` compiló Linux/GCC y pasó 31/32 casos y la
prueba de procesos. El caso restante suponía reapertura inmediata del puerto, pero GNS
destruye el socket UDP de forma diferida en su hilo de transporte. La prueba ahora exige
reapertura dentro de 2,5 segundos y sigue fallando si el puerto no se libera. Esta corrección
pasó nuevamente los 32 casos y la prueba de procesos en Windows; se somete otra vez a CI.

No se realizaron pruebas de carga, de larga duración, de red pública, de pérdida o
reordenamiento, sanitizers ni una auditoría de seguridad independiente. No se ha medido una
capacidad de jugadores más allá de los escenarios cubiertos por las pruebas.
