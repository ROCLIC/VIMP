# Invitaciones de acceso para jugadores

El operador de un servidor puede exigir un código de acceso que identifica el nombre
del jugador. Es válido para un arranque concreto del servidor y se consume en el
primer intento que supera la validación. La duración predeterminada es un minuto.

Desde la carpeta extraída de Windows, crea la clave privada del servidor y arráncalo.
La clave se genera una vez y se guarda en un archivo.

```powershell
python .\services\game_invite.py keygen .\vimp.join-key
.\bin\vimp-server.exe --config .\configs\server.json --status-file .\server-status.json --join-key .\vimp.join-key
```

En otra terminal, genera el código de un jugador cuando el servidor ya esté en línea.
En Windows, la herramienta reintenta durante una ventana breve si la publicación del
estado bloquea temporalmente su lectura. Antes de emitir el código comprueba que el
estado recuperado sea reciente y corresponda a un servidor en línea.

```powershell
python .\services\game_invite.py issue --key .\vimp.join-key --status-file .\server-status.json --name Jugador
```

El jugador introduce **Jugador** y el código emitido en el launcher y pulsa **Conectar**.
Desde la consola, pasa el código mediante la variable de entorno `VIMP_JOIN_TICKET` y usa
`vimp-client --name Jugador`. El código distingue el nombre exacto. Si el jugador
intenta reconectar o cambia el proceso del servidor, emite una invitación nueva.

Conserva la clave en el servidor o en el equipo autorizado para emitir invitaciones.
Entrega solo el código al jugador por un canal privado. El formato firmado usa HMAC-SHA256.
La autoridad del código es el servidor dedicado. El transporte IP de la Alpha mantiene
la configuración descrita en [Seguridad](SECURITY.md).
