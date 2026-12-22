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
