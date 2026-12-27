# VIMP API map

## Game, client and host

| Caller | Contract | Ownership |
|---|---|---|
| Dedicated host | [Server adapter and lifecycle](../adapters/interface/server_adapter.hpp) | One initialized world per session owner. Scenario lifetime ends before adapter shutdown. |
| Game presentation | [Client adapter](../adapters/interface/client_adapter.hpp) | Copy any values needed after the frame callback returns. Submit movement intent through Client. |
| Native multiplayer application | [Server](../server/server.hpp), [Client](../client/client.hpp), [networking guide](NETWORKING.md) | The application owns polling. Only the server assigns session and controlled entity IDs. |
| Resource author | [Lua reference](LUA_API.md), [examples](../examples/resources), [SDK](SDK.md) | Declare sides, dependencies and permissions in the manifest. Exchange typed values through permitted routes. |
| Runtime implementer | [Runtime contract](RESOURCE_SYSTEM.md#runtime-contract) | The manager owns instances and generation routing. Lua is the available implementation. |

## Directory HTTP surface

The origin is configured by the operator. Use HTTPS remotely. Send JSON for POST bodies. See [handlers](../services/directory_server.py), [integration tests](../tests/directory_contract.py) and [directory setup](DIRECTORY.md).

| Method and path | Inputs and purpose |
|---|---|
| `GET /v1/live` | HTTP 200 with status `live` when the handler responds. No database access. |
| `GET /v1/ready` | HTTP 200 with status `ready` on write admission, or 503 with status `unavailable` and `Retry-After: 1`. No changes committed. |
| `GET /v1/health` | Public snapshot and aggregate metrics check. |
| `GET /v1/servers` | Public discovery with [bounded query options](../services/directory_query.py). |
| `POST /v1/heartbeat` | Server enrollment bearer token and `players`, `capacity`, `online`. A successful update returns 204. |
| `POST /v1/private` | Private discovery. A listing is separate from the invitation to join. |
| `POST /v1/player/activate` | Exact fields `name`, `password`, `code`. Redeem an operator-issued enrollment or recovery grant. |
| `POST /v1/player/login` | Exact fields `name` and `password`. The player session is scoped to the directory. |
| `POST /v1/player/session` and `POST /v1/player/logout` | Player bearer token and an empty JSON object. |
| `POST /v1/player/profile` | Player bearer token, profile `name` and `mode`. |

The read quota applies to all probes. Only successful public catalog reads support an explicit [HTTPS origin](DIRECTORY.md#consultar-desde-el-portal). No cross-origin credentials are enabled. See the [recovery guide](DIRECTORY_RECOVERY.md) for backup, restore and re-enrollment.

[Admin routes](../services/panel_api.py) have a separate operator session, permissions and request checks. Use the [panel guide](PANEL.md) for access control and process management. Keep secrets out of URLs, logs and resource messages. Review the [trust boundaries](SECURITY.md) before exposing a service.
