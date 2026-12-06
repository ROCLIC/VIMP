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

La prueba de carga reproduce 16 sesiones simultáneas en loopback, ocho con movimiento
y ocho que observan, durante una ventana corta de unos segundos. La capacidad de una
partida en una red externa depende del equipo, la latencia, los recursos Lua y el número
de entidades. El formato actual permite hasta 11 entidades de mundo por snapshot.

Las instrucciones del [SDK](SDK.md) permiten modificar el recurso y repetir la partida
con tus propios objetos. El [informe de validación](VALIDATION.md) conserva los resultados
de las ejecuciones automatizadas.
