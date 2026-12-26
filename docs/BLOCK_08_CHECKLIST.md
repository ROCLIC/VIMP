# VIMP · Production development ledger

This ledger tracks the new directive after the seven original blocks. Section IDs 36–40 are internal ledger groups. The § references map back to the user's original sections. A group can close only when its entire stated scope has evidence. See the [entry audit](MASTER_AUDIT.md) and [resume point](NEXT_ACTIONS.md).

## 36. Architecture and adapter

| ID | Requirement | State | Evidence or dependency |
|---|---|---|---|
| S36-01 | §§1–2. Inventory, contracts, dependency and evidence audit with a private comparison | VERIFIED | [Baseline audit](MASTER_AUDIT.md) |
| S36-02 | §§3,14. Remove concrete simulator dependencies from dedicated startup, preserving empty and demo modes | VERIFIED | [Contract and conformance tests](ADAPTER.md#dedicated-provider-lifecycle) · [Release checks](VERIFICATION_REPORT.md#provider-validation) |
| S36-03 | §§3,14. Verify startup rollback, lifetime, explicit vehicle behavior and teardown of a substitute provider | VERIFIED | [Contract and conformance tests](ADAPTER.md#dedicated-provider-lifecycle) · [Release checks](VERIFICATION_REPORT.md#provider-validation) |
| S36-04 | §§5,14. Define input, event, world state, actor and transformation contracts with bounded validation | VERIFIED | [Client presentation and intent](ADAPTER.md#client-presentation-and-intent) · [Tests](VERIFICATION_REPORT.md#client-adapter-validation) |
| S36-05 | §§1,14. Implement the game adapter only through a supported, authorized PC integration and validate it on the game | BLOCKED | Supported game build, documented integration interface and authorization required |

## 37. Transport, scale and world

| ID | Requirement | State | Evidence or dependency |
|---|---|---|---|
| S37-01 | §4. Verify transport, admission, reliable lanes, snapshots, interpolation, prediction and recovery | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| S37-02 | §§4,15. Compare 30 and 60 Hz at 64, 128 and 256 moving clients with repeatable CPU, memory, RTT, traffic and stability measurements | VERIFIED | [Paired measurements](BENCHMARK_RESULTS.md#paired-simulation-rates) · [Tests](VERIFICATION_REPORT.md#rate-validation) |
| S37-03 | §5. Exercise entity lifecycle, persistence, disconnection, players, vehicles, NPCs, props and animation state | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| S37-04 | §5. Replicate general entity attachments with lifecycle, ownership and compatibility tests | VERIFIED | [Wire contract](PROTOCOL.md#attachment-extension) · [Validation](VERIFICATION_REPORT.md#attachment-validation) |
| S37-05 | §§4,12. Verify congestion handling, event limits and server authority under adverse network conditions | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |

## 38. Resources and SDK

| ID | Requirement | State | Evidence or dependency |
|---|---|---|---|
| S38-01 | §6. Verify resource manifests, ordering, permissions, profiles, lifecycle and isolation | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| S38-02 | §7. Verify client, shared and server Lua, local and network events, exports, timers, callbacks and budgets | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| S38-03 | §7. Specify the future JavaScript and C# runtime boundary without changing Lua behavior | VERIFIED | [Runtime contract and extension design](RESOURCE_SYSTEM.md#runtime-contract) · [Lua verification](VERIFICATION_REPORT.md#runtime-contract-validation) |
| S38-04 | §13. Validate SDK templates, types, debugger, CLI, manifest tools and package workflow | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| S38-05 | §§1,13. Prepare resource distribution and distinguish the private catalog from a public marketplace | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |

## 39. Operator and player services

| ID | Requirement | State | Evidence or dependency |
|---|---|---|---|
| S39-01 | §8. Implement and test controlled registration and account recovery in the Windows launcher | VERIFIED | [Account and region acceptance](VERIFICATION_REPORT.md#account-and-region-acceptance) |
| S39-02 | §8. Verify login, profiles, update integrity, incremental transfers, history, discovery, ping, direct connect, diagnostics and settings | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| S39-03 | §§8–9. Expose region filtering through the launcher and directory | VERIFIED | [Account and region acceptance](VERIFICATION_REPORT.md#account-and-region-acceptance) |
| S39-04 | §9. Verify service recovery, identities, invites, API availability and independent hosting | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| S39-05 | §10. Verify roles, console, commands, restarts, statistics and moderation | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| S39-06 | §10. Add persistent player allowlisting distinct from bans and one-use invitations | VERIFIED | [Private access list](PANEL.md#private-access-list) · [Acceptance](VERIFICATION_REPORT.md#private-admission) |
| S39-07 | §10. Measure CPU and process RAM with network statistics for each managed instance | VERIFIED | [Per-process counters](PANEL.md#dedicated-process-telemetry) · [Browser](../tests/panel_browser.py) |
| S39-08 | §11. Verify migrations, storage providers, pool, binding, backups and restore procedures | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| S39-09 | §12. Review identity boundaries, credential handling, event validation, replay, throttling, sandboxing, auditing and updates | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |

## 40. Release quality

| ID | Requirement | State | Evidence or dependency |
|---|---|---|---|
| S40-01 | §15. Run release checks, protocol, loss, latency, reconnect, persistence, stress and regression tests on Windows and Linux | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| S40-02 | §16. Maintain navigable references for architecture, networking, security, API, resources, SDK, development and roadmap | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| S40-03 | §§17–18. Preserve compatibility, provenance, attribution, phase reports and small commits | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| S40-04 | §19. Reassess production readiness with measured evidence and disclose external blockers | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |

## Closure controls

| ID | Requirement | State | Evidence or dependency |
|---|---|---|---|
| G01 | Trace directive and baseline | VERIFIED | [Baseline audit](MASTER_AUDIT.md) |
| G02 | Review changed files and dependencies | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| G03 | Confirm licensing and provenance | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| G04 | Build applicable configurations | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| G05 | Pass all applicable tests | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| G06 | Verify integration, stability and regressions | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| G07 | Review trust boundaries and stability | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| G08 | Measure repeatable performance | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| G09 | Update documentation and contracts | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| G10 | Cite evidence for each requirement | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| G11 | Obtain independent approval for the functional revision | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
| G12 | Finalize and cross-check the acceptance report | PENDING | [Acceptance plan](MASTER_AUDIT.md#priorities-and-acceptance) |
