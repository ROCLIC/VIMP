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
