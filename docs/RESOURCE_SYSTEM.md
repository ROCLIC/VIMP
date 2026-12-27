# VIMP resource system

A resource packages code and data under one name. A running instance belongs to one side and one generation. The [manifest guide](RESOURCES.md) and [schema](../sdk/resource.schema.json) describe the accepted fields. The [generated Lua API](LUA_API.md) is the function-level reference.

## Checked writes and account access

An explicit server-only `accounts` permission is required for `players.account`. Omitted permissions never enable this capability. A per-resource host restriction must also allow accounts. Directory invitation bindings and the use of the API are documented in the [roleplay walkthrough](../examples/roleplay/README.md).

The [roleplay receipt example](../examples/roleplay/README.md#recibos-de-mi-cuenta) uses all six conditions when confirming a player sale. It writes two wallets, the seller sequence with two recent sales, and the two recent purchases. Two permission records are checked without writing. The seller row accepts the original five fields. The new format appends two nested receipt strings. Each receipt holds a sequence, item and price. A missing receipt is encoded as an empty string. A failed write rolls back the entire operation.

`storage.commit_checked` accepts a dense list of one to six distinct keys. Each row contains `key`, `before` and `after`. Use strings for exact comparisons or writes. Boolean false in `before` requires an absent key. Boolean false in `after` verifies the key without modifying it. At least one row must write. An invalid batch returns nil. A queued request has one asynchronous result. Only `committed` confirms all writes. On `conflict` reload the state and revalidate consent. Never retry an uncertain commit blindly.

SQLite checks the preconditions under BEGIN IMMEDIATE without the read cache. PostgreSQL and MariaDB reuse the resource writer lock and take row locks for guarded reads. All participating writers must follow the same locking and comparison protocol. The storage worker operates outside the Lua tick.

## Loading and isolation

1. [ResourceManager](https://github.com/ROCLIC/VIMP/blob/main/engine/resources/resource_manager.cpp) resolves the selected manifests, versions and dependencies. It validates sources before startup. Automatic discovery and named selection have different bounds. Use the [SDK](SDK.md) to check both sides.
2. Each active side evaluates its own `sharedScript` before `script` or `clientScript`. The manager intersects the requested permissions with host policy. A client instance receives no world mutator. Authoritative data changes belong to server code.
3. The manager owns the event routes, roster, storage completions, execution order and generation numbers. It dispatches bounded batches and reports script failures with their resource. Restarting an instance invalidates outstanding work tied to its previous generation.
4. The [Lua implementation](https://github.com/ROCLIC/VIMP/blob/main/engine/scripting/script_runtime.cpp) owns its VM, timers, handlers and spawned objects. It reports current and peak heap usage and releases owned objects on stop. Its instruction counter cannot preempt time spent inside a native call.

## Runtime contract

The manager holds one [IResourceRuntime](https://github.com/ROCLIC/VIMP/blob/main/engine/scripting/runtime_contract.hpp) per running generation. The production implementation in this tree is [ScriptRuntime](https://github.com/ROCLIC/VIMP/blob/main/engine/scripting/script_runtime.hpp) using Lua. The manager constructs Lua explicitly and configures its debugger probe before transferring ownership to the interface. The contract is an in-tree C++ interface. It carries no Lua handles and provides no ABI guarantee for external binaries.

| Boundary | Rule for a future runtime |
|---|---|
| Start and stop | Apply the same effective permissions, settings, assets and budget before running code. Release callbacks and owned entities after a failed or normal stop. |
| Host callbacks | Exchange typed values and request IDs. Copy borrowed strings at the callback boundary. Keep VM object references and exceptions local to the runtime. |
| Event queues | Preserve sender, side, peer and request metadata. Enforce batch boundaries. Discard queued work from stopped senders. |
| Async work | Return results through the manager on the application thread. Match the resource generation before delivery. |
| Accounting | Report heap usage and enforce execution limits. Reject a load when the configured limits cannot be enforced. |

## Adding another language

JavaScript and C# require implementations, package validation and runtime-specific isolation. A future loader should default existing manifests to Lua, resolve an explicit language against a host-controlled factory list and reject unsupported values before activating dependencies. Keep the debugger and source validator language-specific. A worker process can isolate runtimes that cannot bound native work in process. Its messages must use the same typed values, resource identity, generation and limits. No runtime should receive a native game pointer from an untrusted resource.

Before registering a new implementation, repeat [lifecycle and ownership tests](https://github.com/ROCLIC/VIMP/blob/main/tests/script_tests.cpp), [dependency and routing tests](https://github.com/ROCLIC/VIMP/blob/main/tests/resource_tests.cpp) and the network, storage and reload integrations. Test both directions of cross-language exports with old generations, errors and queue exhaustion. Browser JavaScript in the UI is separate from server scripting.

## Distribution

The [repository tool](../sdk/repository.py) and [distribution client](../sdk/distribute.py) serve a private catalog. [Integration tests](https://github.com/ROCLIC/VIMP/blob/main/tests/repository_smoke.py) exercise version selection, compatibility, signatures and installation. Operators decide which publisher keys and permissions to trust. A public marketplace still needs publisher enrollment, revocation, moderation, availability monitoring and a deployed service.
