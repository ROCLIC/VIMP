# Contrato de adaptación

El servidor dedicado usa `IGameAdapter` para consultar entidades, cambiar posiciones,
crear o retirar objetos y aplicar eventos. El transporte, el directorio, el panel y
la verificación de invitaciones operan fuera del adaptador.

El ejecutable compone `MockGameAdapter` y el escenario de demostración. `--world empty`
omite el escenario para que los clientes y los recursos creen sus propias entidades.
El escenario conoce sus propios identificadores y mantiene por separado los objetos de
jugadores y recursos. El servidor recibe la referencia del vehículo demostrativo desde
la composición de la aplicación.

## Invariantes para una integración

- Llama al adaptador desde el hilo de simulación. La recepción de entradas externas debe
  alimentar el ciclo de simulación a través de un despacho acotado.
- Mantén IDs opacos, estables durante la vida de cada entidad y distintos tras reutilizarla.
  Una referencia caducada no debe modificar otra entidad.
- Entrega coordenadas finitas en unidades de mundo. El protocolo actual las cuantiza a
  milímetros y el servidor valida los límites antes de publicar un snapshot.
- Haz que el servidor conserve la autoridad sobre el movimiento, el control de vehículos
  y las operaciones de los recursos. Valida las entradas antes de tocar el entorno recibido.
- Arranca el adaptador antes de escuchar conexiones y cierra sesiones y recursos antes
  de liberar el mundo.

## Validación al conectar un adaptador

1. Ejecuta las pruebas de alta y baja de entidades, caducidad de IDs, posiciones límite
   y reinicio del mundo.
2. Verifica conexión simultánea, observación, predicción, reconciliación y transferencia
   de un vehículo.
3. Ejecuta un recurso Lua y comprueba que la parada del recurso retire sus propios objetos.
4. Prueba la apertura del servidor desde el panel, la parada durante una sesión y la
   recuperación tras una configuración inválida.
5. Mide capacidad y tráfico en el entorno autorizado. La Alpha replica hasta 64 entidades
   completas con `--world-capacity 64` y conserva una vista de 11 para observadores antiguos.
   Los escenarios mayores requieren validar replicación por relevancia.

La integración con GTA VI requerirá interfaces y materiales autorizados, un modelo de
autoridad confirmado en el entorno real y pruebas sobre las capacidades que ofrezca.

## Flota de prueba y recuperación

En la rama principal, el dedicado puede arrancar con 1 a 32 vehículos en el mundo
`demo`. La opción `--world-capacity`, si se indica, debe reservar una entidad más
que el número de vehículos para el resto del escenario.

```powershell
.\bin\vimp-server.exe --world demo --demo-vehicles 2 --vehicle-db .\flota.sqlite
```

Abre dos clientes con nombres distintos y `--drive east` para ocupar dos vehículos.
Cada asiento se asigna de forma exclusiva. Al terminar una sesión, el siguiente
conductor recibe ese vehículo desde su última posición aplicada por el servidor.

Para probar los asientos durante una sesión, abre dos clientes con `--interactive walk`
y nombres distintos. Con ambos cerca del mismo coche, pulsa **E** en uno y **P** en el
otro. El primero puede conducir con **W/A/S/D** y el pasajero se desplaza con el coche.
Pulsa **F** en cualquier cliente para volver a caminar dentro de la misma sesión.
Cada coche admite un conductor y hasta tres pasajeros en la simulación.

Con `--vehicle-db`, el dedicado recupera las coordenadas X, Y y Z por número de
vehículo al arrancar. Cada arranque comienza con todos los asientos disponibles.
El servidor comprueba cambios una vez por segundo, guarda la flota en una transacción
de SQLite desde un hilo de trabajo y confirma el último guardado al cerrar. Tras una
interrupción brusca, el arranque recupera el último lote confirmado. Al reducir el
tamaño de la flota se conservan las posiciones de los números que vuelvan a habilitarse.

Usa un archivo SQLite de flota por instancia. La prueba `vimp-vehicle-fleet-smoke`
conduce dos vehículos, comprueba el estado autoritativo con un observador y reinicia
el dedicado con el mismo archivo. `vimp-vehicle-seating-smoke` usa el teclado de dos
clientes para entrar, conducir con un pasajero, salir y volver a entrar.
[Protocolo de conducción](PROTOCOL.md#catálogo-y-vehículos).

## Entidades persistentes

La [API de persistencia](../server/world_checkpoint.hpp) recibe una selección
explícita de entidades. Cada clave persistente es un entero positivo de 32 bits
elegido por el escenario. Su valor es el ID de red actual. Por ejemplo, antes
de apagar el adaptador con dos entidades existentes se puede ejecutar

```cpp
vimp::save_checkpoint("mundo.sqlite", adapter, {{70, doorId}, {90, workerId}});
```

La operación reemplaza la selección anterior en una transacción SQLite. Guarda
tipo, actividad, salud, equipo y coordenadas de hasta 1024 entidades. Las copias anteriores
sin salud o equipo reciben por defecto 100 y ningún accesorio, respectivamente.
El esquema solo se actualiza al guardar. No admite jugadores, entidades
temporales ni tráfico. Usa un archivo independiente de las bases de flota y recursos.
Ejecuta estas operaciones al iniciar o cerrar el mundo, fuera del ciclo de ticks.

```powershell
.\bin\vimp-server.exe --world empty --world-capacity 32 --restore-world .\mundo.sqlite
```

El dedicado lee la copia antes de iniciar los scripts. La opción de consola
no escribe al cerrar. En modo demo, reserva espacio también para la flota y el
objeto inicial. Si faltan plazas, se revierte la incorporación y falla el inicio.
La función `restore_checkpoint` devuelve la relación de claves persistentes
con los IDs asignados por el nuevo mundo. No reutilices IDs de sesiones previas.
