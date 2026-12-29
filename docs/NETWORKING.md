# VIMP networking guide

The [binary specification](PROTOCOL.md) defines the wire format. The [protocol header](../engine/protocol/protocol.hpp) is the reference for packet types, capabilities and limits. Distinguish a connection, a server session, an entity ID and a directory account.

## Session and traffic

- [NetworkRuntime](../engine/networking/runtime.cpp) owns GameNetworkingSockets. The application calls poll on the owning thread. Reliable control, world traffic and negotiated voice have distinct delivery and priority rules.
- [Server](../server/server.cpp) validates pending connections, version, capability dependencies, invitation and per-session limits. A private managed entry may require [additional admission checks](SECURITY.md#managed-admission-policy). A directory profile does not authenticate a direct game connection.
- [Client](../client/client.cpp) negotiates extensions, tracks application RTT and sends movement intent. The server selects the controlled entity. The client buffers confirmed transforms and replays outstanding local inputs after correction. Reconnection can resume a reserved session when both ends negotiate support and the server accepts the token.
- Application packets are bounded to 256 bytes including the 12-byte header. Resource network messages have an additional limit of 12 events and 3072 bytes per second. These values exclude transport overhead.

## Heartbeat observations

Both endpoints keep a 64-sequence receive window for Ping requests per transport connection. An unseen sequence within that window may arrive out of order. A repeated or older request produces no reply and does not extend the activity deadline. A new connection starts with an empty window, including a resumed session. The separate outgoing history still requires a pending sequence for each Pong. This filter does not authenticate a peer.

Run `python tests/transport_conditions.py build/windows-mingw/bin` to measure loopback impairment. The relay counts UDP payload bytes forwarded after drops, including transport framing and excluding IP and UDP headers. Up is client to server. Rates cover the interval from relay startup to client exit. The mean absolute change in consecutive fresh application RTTs is unavailable with fewer than two responses. It is distinct from one-way jitter. Transport rate estimates may still be zero in a short run. For CPU, memory and a longer four-client local run use `python tests/profile_udp.py --bin-dir build/windows-mingw/bin --sustained-seconds 60`.

## From world to view

1. [Capture](../engine/synchronization/positions.cpp) quantizes positions and checks IDs and state. [Interest selection](../engine/synchronization/interest.cpp) limits relevance per viewer when enabled.
2. The server projects negotiated fields before encoding fragments. The [attachment extension](PROTOCOL.md#attachment-extension) hides missing parents. Older peers retain world positions.
3. A full view establishes a baseline. When possible, the sender uses a smaller delta against that baseline. [Assembly](../engine/synchronization/world_assembly.cpp) validates complete views before publication. Missing baselines require a later complete refresh.
4. [Playback](../engine/synchronization/interpolation.cpp) buffers transforms for remote actors. [Client presentation](ADAPTER.md#client-presentation-and-intent) exposes a borrowed view to the adapter.

## Tuning and verification

[Session metrics](../tests/session_metrics.py) aggregate the periodic lines emitted by a client using `--network-stats-ms 1000`. The analyzer checks a single clean connection, advancing snapshot and pong counters and an application RTT sample. Percentiles cover the sampled values. They do not count every packet. A zero transport rate over short intervals can mean that an estimate is unavailable. Use the UDP relay counters for datagrams and byte totals. The [operations guide](PRODUCTION_OPERATIONS.md#probar-la-red-sin-publicar-un-servicio) describes namespace and loopback coverage.

[Defaults](../engine/core/config.hpp) are 30 simulation ticks and 10 snapshot opportunities per second, with a 1 s heartbeat, 5 s handshake timeout and 10 s client timeout. The idle strategy can reduce the actual rate. A world bandwidth setting of zero disables the per-view byte budget. A nonzero budget starts at 2048 bytes/s. Neither setting reserves bandwidth on the network.

See [paired measurements](BENCHMARK_RESULTS.md#paired-simulation-rates) for the separate 5 Hz experiment. Use [transport tests](../tests/network_tests.cpp), the [assembly suite](../tests/world_assembly_tests.cpp) and the [development commands](DEVELOPMENT.md) to reproduce the functional checks. Loopback clients establish no WAN service capacity.

## Recepción bajo interrupción

Ejecutar `python -B tests/profile_udp.py --bin-dir build/windows-mingw/bin --sustained-seconds 60 --require-compression` y repetir con `--stationary`. Cuatro clientes locales, 35 ms de retardo por sentido y un corte bidireccional de 150 ms por ensayo. Se exige avance de snapshots, cierre limpio, descarte en ambos sentidos y recepción comprimida por cada cliente. En [Windows](validation/fragment-traffic.json) se decodificaron 3.587 fragmentos comprimidos con movimiento y 448 en reposo. El ahorro agregado frente al formato sin comprimir fue de 157.011 y 28.348 bytes respectivamente. El mayor p95 individual de RTT fue 125,1 y 130,1 ms. El presupuesto de Harbor sin retardo no aplica a estos dos ensayos. No son mediciones WAN.
