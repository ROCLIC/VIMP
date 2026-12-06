# Panel de administración

El panel muestra las entradas del directorio y sus últimos recuentos de jugadores.
Un operador puede registrar servidores, ver su presencia y retirarlos para revocar el
token de su agente.

Desde la raíz del paquete, crea la cuenta local del operador. La herramienta pide
la contraseña sin ponerla en los argumentos del comando.

```powershell
python .\services\directory_server.py --database .\directory.sqlite operator roclic
python .\services\directory_server.py --database .\directory.sqlite serve --admin-origin http://127.0.0.1:30201
```

Abre `http://127.0.0.1:30201/panel` e inicia sesión. En **Registrar servidor**,
introduce el identificador, nombre visible, IPv4 y puerto. Al registrar la entrada,
el panel muestra el token del agente una vez. Pásalo al agente como indica la
[guía del directorio](DIRECTORY.md).

Para cambiar una contraseña, repite el comando `operator` con la misma cuenta. El
cambio revoca sus sesiones. **Cerrar sesión** revoca la sesión actual. Las contraseñas
se almacenan como verificadores scrypt con sal individual y las sesiones vencen en una hora.

Para acceso remoto, configura un origen HTTPS y su certificado en el servicio o en un
proxy HTTPS conectado al servicio por loopback. El proxy debe reenviar el encabezado
`Host` del origen configurado. El panel comprueba el origen y un token CSRF antes de
autorizar cambios. Su cookie de sesión usa `HttpOnly`, `SameSite=Strict` y `Secure`
cuando el origen es HTTPS.
