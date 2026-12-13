# Partida de prueba

La Alpha ejecuta un mundo simulado con personajes, un vehículo compartido y objetos
creados por recursos Lua. Abre tres terminales desde la raíz del paquete de Windows.

```powershell
.\bin\vimp-server.exe --config .\configs\server.json --resources .\examples\resources
```

```powershell
.\bin\vimp-client.exe --name Caminante --interactive walk
```

```powershell
.\bin\vimp-client.exe --name Conductor --interactive drive
```

Pulsa `w`, `a`, `s` o `d` en minúscula para cambiar de rumbo. El personaje o el vehículo
continúa hasta que cambies de rumbo o pulses `x` para detenerlo. `q` o Ctrl+C solicita
la desconexión. Un cliente abierto sin `--interactive` puede observar la partida.

El cliente imprime cada segundo las posiciones que recibe del servidor. Para la entidad
que controlas muestra también la predicción local y la corrige con las confirmaciones
del servidor. El vehículo conserva su posición al salir el conductor.

La prueba de carga del repositorio abre su propio servidor en `127.0.0.1` con un puerto libre.
La prueba de CI abre 16 sesiones simultáneas, ocho con movimiento y ocho que observan.
Puedes variar el número de clientes, los jugadores en movimiento y la separación de
arranque. Desde el repositorio, apunta `--bin-dir` a la carpeta de ejecutables compilados.

```powershell
python tests/load_smoke.py --bin-dir build/windows-mingw/bin --config configs/server.json --clients 32 --moving 16 --stagger-ms 15
```

La prueba informa la mediana, el percentil 95 y el máximo de las muestras de RTT observadas.
Admite hasta 64 sesiones en esta prueba corta. La capacidad de una partida en red externa
depende del equipo, la latencia, los recursos Lua y el número de entidades. La replicación
negociada admite hasta 64 entidades por estado completo.

En la ejecución local de Windows con VIMP 0.1.10 y `--clients 64 --moving 61 --stagger-ms 25`,
las 64 sesiones coincidieron y cerraron limpiamente. Las 384 muestras de RTT dieron una mediana
de 20,03 ms y un percentil 95 de 34,99 ms. La prueba del puerto comprueba eventos de
entrada y salida, el movimiento de la baliza y la elevación del marcador de atraque
cuando se activa la señal.

Las instrucciones del [SDK](SDK.md) permiten modificar el recurso y repetir la partida
con tus propios objetos. El [informe de validación](VALIDATION.md) conserva los resultados
de las ejecuciones automatizadas.
