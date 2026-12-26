# Laboratorio de sesiones de VIMP

El programa de prueba crea su propio servidor en loopback, tres clientes sin interfaz y un mundo simulado. El primer cliente conduce, el segundo viaja como pasajero y el tercero camina. Un marcador cambia de posición y desaparece al final. El recurso orbit avanza con el tiempo lógico y un recurso temporal agota deliberadamente su presupuesto. Las pruebas esperan un único fallo Lua controlado.

## Grabar y reproducir

Desde el repositorio compilado en Windows ejecuta los comandos en un directorio con espacio para nuevos archivos. Para Linux cambia la ruta del binario a build/linux/bin/vimp-scenario.

```powershell
$lab = "build/windows-mingw/bin/vimp-scenario.exe"
python tests/scenario.py record viaje.json --tool $lab --traffic burst --steps 8 --seed 42
python tests/scenario.py replay viaje.json --tool $lab
python tests/scenario.py record paseo.json --tool $lab --traffic cruise --steps 8 --seed 42
python tests/scenario.py diff viaje.json paseo.json
```

La comparación de planes distintos informa la primera diferencia y termina con código 1. La reproducción compara plan, código Lua de referencia por huella, posiciones en milímetros, asientos, acciones acumuladas y confirmadas, recursos activos, fallos y reconexión. El registro guarda también el instante monotónico observado de cada envío y el volumen de mensajes. Esos dos campos dependen del planificador y del transporte y se excluyen del cotejo lógico.

El plan admite de 2 a 128 pasos. Las tres acciones por paso se expresan como N, E, S, W, ping o idle. El pasajero acepta únicamente ping o idle. Los intervalos van de 100 a 1000 ms. Cada etapa espera los acuses pendientes y la igualdad de la réplica de posición de todos los clientes con el servidor. La prueba falla si el vehículo se desvía de la trayectoria esperada o si un cliente deja de responder. La última etapa exige que el peatón salga y establezca una sesión distinta antes del cierre.

## Retardo y descarte

`python tests/transport_conditions.py build/windows-mingw/bin --lag-ms 35 --loss 5` abre una cola local entre dos procesos propios. Aplica por sentido la espera indicada y descarta una fracción determinista sobre los datagramas recibidos. El informe distingue paquetes pendientes al cerrar, descartes, mediana de residencia en cola y RTT de aplicación. El reloj del sistema y la planificación pueden elevar el retardo. La prueba admite 0 a 100 ms y 0 a 10 por ciento.

## Automatización

CTest ejecuta vimp-scenario-smoke y vimp-transport-conditions. La integración conserva scenario.json, suite.xml y los informes de las suites nativas. Las capturas se realizan con datos efímeros locales.

## Duración y reproducibilidad

`vimp-load-bots --bots 16 --zones-radius 6 --hold-ms 180000 --format json` mantiene cuatro grupos activos durante tres minutos. La salida incorpora una serie por segundo con el tiempo observado, clientes, respuestas y movimientos acumulados, media del último RTT disponible, CPU del proceso y máximo residente. Se permite de 2 a 600 segundos. Los máximos de memoria son acumulativos. Un cierre prematuro invalida el ensayo y devuelve error.

La [corrida registrada](validation/S24-19-soak.json) produjo 180 muestras, 2880 respuestas de cliente, 16 cierres limpios y al menos 1790 movimientos confirmados por bot, incluida la formación previa. Los 16 clientes lógicos y el servidor se ejecutaron en un único proceso del sistema. La duración permite detectar regresiones breves y no acredita estabilidad durante días.

## Evaluación de las herramientas

Al comparar las herramientas se asignó un punto por cada capacidad acreditada. La evaluación común usó cuatro clientes de protocolo sin interfaz, una ventana de cuatro segundos por ejecución y dos perfiles de red. El primero usó loopback sin retardo añadido. El segundo añadió 35 ms por sentido y un intervalo de descarte de 150 ms. Se comprobaron seis ejecuciones, dos por implementación. Se completó la matriz con la inspección de pruebas y flujos de integración de cada revisión. Las capacidades sin evidencia no recibieron puntos.

| Área | Comprobaciones | Puntos VIMP |
| --- | --- | --- |
| Cobertura | Sesiones sin interfaz, retardo y pérdida, perfiles de movimiento | 3/3 |
| Automatización | Lotes, salida de fallo, informes de pruebas publicados en CI | 3/3 |
| Reproducción | Semilla, reproducción de trayectorias, comprobación del resultado | 3/3 |
| Diagnóstico | Métricas de red, resultados individuales, ruta al primer campo distinto | 3/3 |

VIMP obtuvo 12 de 12 frente a un máximo de 10 en las dos revisiones externas. La diferencia se concentra en los informes descargables y la ubicación exacta de la discrepancia. Las fuentes y mediciones externas se conservan en el registro privado S24-22. El resultado corresponde a esta rúbrica y sus versiones. Evita extrapolarlo a velocidad de red, rendimiento en juego o cualquier otra dimensión no medida.

## Inspector de sesiones locales

Compila los objetivos vimp-inspect, vimp-server, vimp-client y vimp-scenario. Desde la raíz de VIMP en Windows ejecuta `python -B tests/inspector.py build/windows-mingw/bin`. En Linux usa `build/linux/bin`. Se abre una URL temporal de bucle local para el navegador. Pulsa Intro en la consola para cerrar. El mapa dura 600 muestras. Para iniciar otra sesión vuelve a lanzar la herramienta.

Selecciona el jugador y el identificador de la entidad. El objeto móvil cruza el radio de seis unidades de dos observadores distintos. El mapa muestra el plano XY en milímetros, con marcas verdes para las entidades realmente recibidas. La zona circular es el radio de entrada. Las entidades previamente visibles pueden conservarse un octavo más lejos. El proceso coteja cada selección con la réplica y termina con error si no converge en dos segundos. Cada cliente mantiene contadores acumulados de mensajes de aplicación entrantes y bytes desde el inicio de la conexión. El transporte proporciona tasas de paquetes y bytes por segundo en ambos sentidos.

La interfaz retiene en memoria las últimas 16 capturas hasta cerrar la página. Usa el selector para consultar las posiciones y compara las dos últimas en el resumen de cambios. El simulador crea una sesión local aparte de cuatro segundos. Prueba 0 ms y 0 % y después 35 ms y 5 %. La cola admite 0 a 100 ms por trayecto y 0 a 10 % de descarte determinista. El historial conserva las ocho mediciones más recientes.

Para investigar diferencias de una grabación de escenario nueva, ejecuta `python tests/scenario.py diagnose sesion.json`. Se comparan por ID las posiciones autoritativas y cada réplica registrada. La salida JSON indica paso desde cero, milisegundo simulado, observador y coordenadas, con null para ausencias. El código de salida es 1 al detectar diferencias. Los comandos replay y diff siguen aceptando grabaciones antiguas sin réplicas.
