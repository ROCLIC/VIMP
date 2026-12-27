# VIMP API map

## Account-bound roleplay

The optional `POST /v1/player/invite` endpoint takes an empty JSON object and a player bearer session. A server-local mapping selects the account and the login name. Invalid sessions receive 401, missing bindings 403, and unavailable signing status 503. The returned ticket binds one server process for up to 30 seconds. The [protocol](PROTOCOL.md) and [resource contracts](RESOURCE_SYSTEM.md) define session and write semantics. The [roleplay resource](../examples/roleplay/README.md) demonstrates two-party trades with authoritative balances.

For local Windows launches, POST /v1/player/local-invite accepts exactly {"port":30120} with a player bearer session. Use the actual UDP port as an integer from 1 through 65535. Both directory endpoints and the private dedicated must use 127.0.0.1. A successful response has exactly name, port and ticket. Malformed input receives 400. An unavailable or mismatched local status receives 503. Only the private status file carries local_join_port. The presence agent strips it and invite_epoch before publication. This check does not authenticate a remote UDP endpoint.

## Private voice rooms

Call `Server::set_private_voice_room(id, members)` on the owning thread with a nonzero 16-bit room and unique session IDs. Only the server can replace the roster. Active members need voice negotiation. A suspended member can be retained or removed during the resume window. A suspended outsider cannot be added. An invalid roster leaves every channel unchanged. Membership replaces the previous channel, including a different private room. Removing a member restores the proximity channel. The server accepts at most `maxPlayers` managed rooms.

`private_voice_members(id)` returns a sorted snapshot including suspended members. An empty roster reserves a room. `release_private_voice_room(id)` clears it and restores ordinary channel management. Delegated voice administrators cannot move users into or out of a managed room. Radio IDs are independent. These are in-memory server controls. They add no packet fields, game integration or persistent identity.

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
