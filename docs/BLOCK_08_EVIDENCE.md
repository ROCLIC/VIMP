# VIMP engineering evidence

Baseline `6512a17`. Functional revision [3ee394d](https://github.com/ROCLIC/VIMP/commit/3ee394d6297d4f39ba0ba318f9f46bba75d024a9). This report maps implementation to tests for the [ledger](BLOCK_08_CHECKLIST.md). Scope is the independent VIMP platform and simulated world. A passing local test cannot establish public availability or game compatibility.

## Transport and world

| Evidence | What it exercises |
|---|---|
| [Packet and capability cases](../tests/protocol_tests.cpp), [wire model](PROTOCOL.md), [network integration](../tests/network_tests.cpp) | Connection state, required capabilities, admission, heartbeats, bounded decoding, transport reliability, sequence and session checks. |
| [Interpolation and prediction](../tests/position_tests.cpp), [assembly](../tests/world_assembly_tests.cpp), [state properties](../tests/state_properties.cpp) | Corrected movement, ID ordering, complete publication, missing baselines, field negotiation, view selection and playback. |
| [Adverse conditions](../tests/transport_conditions.py), [native integration](../tests/network_tests.cpp) | Traffic and byte limits, deferred world sends, reliable ordering under loss, critical traffic while congested, full-frame recovery, session expiry and reservation replay rejection. The test transport can inject delay and loss. This is controlled local impairment. |
| [Entity lifecycle](../tests/entity_tests.cpp), [checkpoint](../server/world_checkpoint.cpp), [network integration](../tests/network_tests.cpp) | Generation reuse, selected persistent state, temporary entities, player disconnect and resume, vehicle seats, NPCs, props, state and animation metadata. A presentation adapter must supply actual animation playback. |
| [Attachment scope](ADAPTER.md#server-owned-attachments), [review corrections](VERIFICATION_REPORT.md#functional-review-corrections) | A server-owned object or prop may follow one parent. No chains, bone binding, shared edits from arbitrary clients or persistent relationship IDs. |

## Resources and tooling

[ResourceTest](../tests/resource_tests.cpp) covers resolution, version constraints, permissions, preflight, branch stop, restart, rollback and generation isolation. [ScriptRuntime](../tests/script_tests.cpp) covers text-only loading, ownership, timers, event limits, memory and execution controls. The Windows run of both suites after introducing the contract passed [62 cases](VERIFICATION_REPORT.md#runtime-contract-validation). The [resource guide](RESOURCE_SYSTEM.md) describes how Lua remains the active language.

The integration paths include [profiles and injected script failure](../tests/resource_profile_smoke.py), [storage](../tests/resource_storage_smoke.py), [migration](../tests/migrated_resource_smoke.py) and the [roleplay example](../tests/roleplay_smoke.py). These exercise the two script sides, shared source, addressed events, command and export paths, callbacks, failure handling and persistence.

The [SDK smoke test](../tests/sdk_smoke.py), [quickstart](../tests/sdk_quickstart.py), [editor](../tests/sdk_editor.py) and [reference generator](../scripts/lua_reference.py) cover templates, validation, CLI, debugger, generated API, type declarations and editor integration. [Repository smoke](../tests/repository_smoke.py) covers packaging, version selection, integrity checks and private installation. Hosting a public marketplace requires publisher policy, moderation and operational ownership.

## Launcher and services

- [Windows desktop](../tests/launcher_desktop.py), [catalog](../tests/launcher_catalog.py), [direct connection](../tests/launcher_connect.py), [accounts](../tests/launcher_account.py) and [accessibility](../tests/launcher_access.py) cover discovery, regional filters, latency display, local preferences, history, favorites, profiles, diagnostics and launch. Registration and recovery require operator-issued codes.
- [Update tests](../tests/launcher_update.py) cover signed manifests, integrity, reuse of installed files, rejection and recovery with test keys. Public signing custody and release infrastructure remain operational prerequisites.
- [Directory contract](../tests/directory_contract.py), [dual presence](../tests/directory_smoke.py) and [invites](../tests/invite_smoke.py) exercise the HTTP API, account rotation, independent registry availability, stopping and restarting an instance, ticket checks and revocation. Direct sessions run independently. Account databases are local to the directory. Changing the launcher directory is manual.
- [Browser administration](../tests/panel_browser.py) and [managed supervision](../tests/managed_smoke.py) exercise roles, process status, logs, commands, resource restart, session controls, schedules, access lists, suspensions and audit history. CPU and RAM are process counters. An unavailable sample is distinct from zero.

## Data and recovery

[Local database cases](../tests/resource_database_tests.cpp) and the [provider workflow](../.github/workflows/storage.yml) exercise SQLite and the external storage builds. The [backup tool](../scripts/resource_backup.py) handles resource data. The workflow checks schema rejection and restore round trips. [Worker recovery](../tests/storage_recovery.py) and [disconnect checks](../tests/storage_disconnect.py) address failures in the database path. Database tests use disposable instances. Resource backups are scoped to resource values. Operators need separate backups and restoration drills for account data, configuration, worlds and key material.

## Review boundaries

The [initial audit](MASTER_AUDIT.md) precedes implementation. Provider selection, process telemetry, access control, lifecycle contracts, synchronization and test harnesses use the existing toolchain. The vcpkg manifests, overlay ports and third-party notices are unchanged from the entry revision. The [installation check](../tests/install_provenance_smoke.py) includes redistributed notices and manual links. The [security review](SECURITY.md#production-review) records residual deployment risks.

Independent review of `86d107a` raised four issues. The IPv6 normalization correction is in `5d5a61b`. Prediction, presentation during negotiation and substitute provider coverage are in `3f2b32e`. The full test run exposed a separate packaging error corrected by `3ee394d`. The earlier audit did not issue a block closure approval.

## Independent follow-up

The second read-only review of 3ee394d confirmed all four earlier findings addressed. It checked the failed prediction regression before the fix, 16 passing targeted cases after the fix, the confirmed-extension presentation gate, the substitute IServerAdapter and canonical IPv6 keys. The five installed guides matched their originals byte for byte and their local links resolved. This is a review of the corrections. It cannot approve the outstanding game integration.

The diff from 6512a17 through 3ee394d contains 13 added and 66 modified files, with zero deletions. No new external dependency was introduced. The CMake changes add source files, provider selection and installation of the runtime manual. Existing release provenance files remain in the installed product. Every commit in this range has ROCLIC as its author.

## Installed SDK and compatibility

A separate install of 3ee394d created and checked a fresh server template in a path with spaces. Running the installed resource tool against the harbor scenario validated the layout and beacon on the server and the beacon on the client. The reference check matched 60 Lua symbols and three registered natives. The release pairing harness used the same published 0.1.10 binary hashes as the archived [block 7 compatibility run](validation/S31-compat.json). Each server and client combination received two snapshots. This verifies handshake and initial replication. The separate C++ tests cover negotiated attachment support.

A local unsigned Windows development archive contains the 104 installed files plus build metadata with per-file hashes. The archive was read back, checked for corruption and compared with the installation. A credential-pattern scan of the working sources and local archive matched a NUL-terminated OpenSSH header string in both network executables, consistent with the format constant in the pinned transport library. No key payload followed either marker. This is a bounded pattern check.

## Production assessment

The functional revision is suitable for continued testing of the independent VIMP platform. The [30 and 60 Hz comparison](BENCHMARK_RESULTS.md#follow-up-on-3ee394d) supports retaining the current default. The [500-client run](BENCHMARK_RESULTS.md#five-minutes-with-500-simulated-clients) covers a single simulated workload with limited snapshots. It provides no guarantee for 500 remote players.

The [operator drills](VERIFICATION_REPORT.md#pruebas-previas-al-despliegue) cover synthetic directory recovery across CI hosts and signing with disposable keys. Before public operation, restore the full deployment in isolation, establish operator control of production signing keys and channel policy, and test WAN traffic with representative client devices and community workloads. The catalog is private. A public marketplace and additional scripting engines remain future work.

S36-05 is externally blocked. This checkout contains no supported game build, documented authorized PC integration surface or authorization for a live game acceptance run. The mock provider is retained for development. A game-specific adapter and live verification require those external inputs.
