// ROCLIC
#include "client/client.hpp"
#include "client/console_input.hpp"
#include "client/ui_channel.hpp"
#include "engine/core/cli.hpp"
#include "engine/resources/resource_manager.hpp"
#include "engine/voice/device.hpp"
#ifdef _WIN32
#include "engine/core/windows_latency.hpp"
#endif
#include <array>
#include <atomic>
#include <cctype>
#include <csignal>
#include <cstdlib>
#include <fmt/format.h>
#include <iostream>
// ROCLIC

namespace {
#ifdef _WIN32
vimp::WindowsLatency::Phase launcher_phase(vimp::ClientState state) {
    using Phase = vimp::WindowsLatency::Phase;
    switch (state) {
    case vimp::ClientState::Connecting: return Phase::connecting;
    case vimp::ClientState::Handshaking: return Phase::negotiating;
    case vimp::ClientState::Active: return Phase::active;
    case vimp::ClientState::WaitingToReconnect: return Phase::reconnecting;
    case vimp::ClientState::Disconnecting: return Phase::closing;
    default: return Phase::unknown;
    }
}
#endif

constinit std::atomic_flag stopRequested{};
extern "C" void handle_signal(int) { stopRequested.test_and_set(std::memory_order_relaxed); }
vimp::MoveDirection parse_direction(const std::string &direction) {
    if (direction == "north")
        return vimp::MoveDirection::North;
    if (direction == "east")
        return vimp::MoveDirection::East;
    if (direction == "south")
        return vimp::MoveDirection::South;
    if (direction == "west")
        return vimp::MoveDirection::West;
    throw std::invalid_argument("Expected north, east, south or west");
}

std::optional<vimp::MoveDirection> direction_for_key(char key) {
    switch (key) {
    case 'w':
        return vimp::MoveDirection::North;
    case 'a':
        return vimp::MoveDirection::West;
    case 's':
        return vimp::MoveDirection::South;
    case 'd':
        return vimp::MoveDirection::East;
    default:
        return std::nullopt;
    }
}

std::optional<vimp::protocol::VehicleActionKind> vehicle_action_for_key(char key) {
    using vimp::protocol::VehicleActionKind;
    switch (key) {
    case 'e':
        return VehicleActionKind::EnterDriver;
    case 'p':
        return VehicleActionKind::EnterPassenger;
    case 'f':
        return VehicleActionKind::Exit;
    default:
        return std::nullopt;
    }
}
} // namespace
int main(int argc, char **argv) {
    try {
        vimp::Arguments args(argc, argv,
                             {"--host", "--port", "--name", "--run-for-ms", "--log-level", "--move",
                              "--drive", "--interactive", "--resources", "--command",
                              "--command-arg", "--resource-console", "--ui-stdio", "--reconnect-attempts", "--network-stats-ms",
#ifdef _WIN32
                              "--launcher-rtt",
#endif
                              "--voice-input", "--voice-output", "--voice-list"});
        if (args.has("--help")) {
            std::cout
                << "vimp-client [--host 127.0.0.1] [--port 30120] [--name Player]\n"
                   "            [--run-for-ms 0..86400000] [--log-level info]\n"
                   "            [--reconnect-attempts 0..5]\n"
                   "            [--voice-list 1] [--voice-output index] [--voice-input index (interactive T talk, R release)]\n"
                   "            [--network-stats-ms 0|100..60000]\n"
                   "            [--move direction | --drive direction | --interactive walk|drive]\n"
                   "            [--resources local-resource-directory [--resource-console 1 | --ui-stdio owner]]\n"
                   "            [--command resource:name [--command-arg text]]\n"
                   "Directions: north, east, south, west. Ctrl+C "
                   "disconnects; duration starts after handshake.\n"
                   "Interactive keys: W/A/S/D moves, X stops, Q disconnects.\n"
                   "Vehicle keys: E enters as driver, P enters as passenger, F exits.\n"
                   "Private servers read the invitation from VIMP_JOIN_TICKET.\n";
            return 0;
        }
        if (args.has("--version")) {
            std::cout << "VIMP " << vimp::version << '\n';
            return 0;
        }
        using Device = vimp::voice::AudioDevice;
        if (args.has("--voice-list")) {
            if (args.number("--voice-list", 0, 1) != 1)
                throw std::invalid_argument("Use --voice-list 1");
            Device inputs(Device::Direction::Input);
            unsigned id = 0;
            for (const auto &name : inputs.names())
                std::cout << "input " << id++ << " " << name << '\n';
            Device outputs(Device::Direction::Output);
            id = 0;
            for (const auto &name : outputs.names())
                std::cout << "output " << id++ << " " << name << '\n';
            return 0;
        }
        if ((args.has("--command") && !args.has("--resources")) ||
            (args.has("--command-arg") && !args.has("--command")))
            throw std::invalid_argument(
                "--command requires --resources and --command-arg requires --command");
        const auto port = args.number("--port", 30120, 65535);
        const auto duration = args.number("--run-for-ms", 0, 86400000);
        const auto networkStatsMs = args.number("--network-stats-ms", 0, 60000);
        if (networkStatsMs && networkStatsMs < 100)
            throw std::invalid_argument("--network-stats-ms must be 0 or between 100 and 60000");
        const auto networkStatsPeriod = std::chrono::milliseconds(networkStatsMs);
        std::optional<vimp::MoveDirection> direction;
        vimp::ConnectOptions connection;
        connection.reconnectAttempts = args.number("--reconnect-attempts", 0, 5);
        if (const auto *ticket = std::getenv("VIMP_JOIN_TICKET"))
            connection.joinTicket = ticket;
        const auto moves = args.has("--move");
        const auto drives = args.has("--drive");
        const auto interactive = args.has("--interactive");
        const bool resourceConsole = args.has("--resource-console");
        if (resourceConsole && (args.number("--resource-console", 0, 1) != 1 ||
                                !args.has("--resources") || interactive))
            throw std::invalid_argument("Use --resource-console 1 with --resources and without --interactive");
        std::optional<Device> microphone;
        const auto micId = args.number("--voice-input", 0, 65535);
        if (args.has("--voice-input")) {
            if (!interactive)
                throw std::invalid_argument("--voice-input requires interactive mode");
            microphone.emplace(Device::Direction::Input);
            if (micId >= microphone->names().size())
                throw std::invalid_argument("Unknown microphone index");
        }
        if (static_cast<int>(moves) + static_cast<int>(drives) + static_cast<int>(interactive) > 1)
            throw std::invalid_argument("Choose one of --move, --drive or --interactive");
        const auto mode = args.get("--interactive", "walk");
        if (interactive && mode != "walk" && mode != "drive")
            throw std::invalid_argument("Interactive mode must be walk or drive");
        if (moves || drives)
            direction = parse_direction(args.get(drives ? "--drive" : "--move", ""));
        if (direction || interactive) {
            auto control = vimp::protocol::player_movement_capability;
            if (drives || mode == "drive")
                control |= vimp::protocol::vehicle_control_capability;
            connection.requestedCapabilities |= control;
            connection.requiredCapabilities |= control;
        }
        if (interactive)
            connection.requestedCapabilities |= vimp::protocol::vehicle_seating_capability;
        const auto uiOwner = args.get("--ui-stdio", "");
        if (args.has("--ui-stdio") && (!vimp::valid_resource_name(uiOwner) || interactive ||
            resourceConsole || !args.has("--resources") || args.has("--command")))
            throw std::invalid_argument("Expected one interface resource and exclusive standard input");
        auto logger = vimp::make_logger("client", uiOwner.empty() ? args.get("--log-level", "info") : "off");
        vimp::Engine engine(logger);
        engine.initialize();
        vimp::NetworkRuntime network(logger);
        std::optional<Device> speaker;
        if (args.has("--voice-output")) {
            connection.requestedCapabilities |= vimp::protocol::player_movement_capability;
            speaker.emplace(Device::Direction::Output);
            speaker->select(args.number("--voice-output", 0, 65535));
        }
        vimp::Client client(network, logger);
        if (microphone)
            client.enable_opus();
        if (speaker)
            client.set_playback_sink([&](const auto &pcm) { speaker->play(pcm); });
        vimp::ResourceManager resources(nullptr,
                                        [&logger](std::string_view name, std::string_view message) {
                                            logger->info("[RESOURCE:{}] {}", name, message);
                                        });
        std::optional<vimp::UiChannel> ui;
        const auto loadResources = args.has("--resources");
        if (loadResources) {
            connection.requestedCapabilities |= vimp::protocol::resource_events_capability;
            resources.set_network_sender([&client](std::uint64_t target, std::string_view resource,
                                                   std::string_view topic,
                                                   vimp::ResourceSetting value) {
                return target == 0 && client.send_resource_event(resource, topic, std::move(value));
            });
            client.set_resource_event_sink(
                [&resources](const vimp::protocol::ResourceEvent &event) {
                    resources.receive_network_event(0, event.resource, event.topic, event.value);
                });
            const auto root = std::filesystem::path(args.get("--resources", ""));
            if (!uiOwner.empty()) {
                vimp::read_resource_interface(root / uiOwner);
                const std::vector<std::string> selected{uiOwner};
                resources.start(root, selected);
                ui.emplace(uiOwner);
            } else {
                resources.start(root);
            }
            if (args.has("--command") &&
                !resources.queue_command(args.get("--command", ""), args.get("--command-arg", "")))
                throw std::invalid_argument("Command was not registered by an active resource");
        }
        client.connect(args.get("--host", "127.0.0.1"), static_cast<std::uint16_t>(port),
                       args.get("--name", "Player"), std::move(connection));
        std::signal(SIGINT, handle_signal);
        std::signal(SIGTERM, handle_signal);
        std::optional<vimp::ConsoleInput> input;
        std::string line;
        bool invalidLine = false;
        if (resourceConsole) {
            input.emplace();
            logger->info("[CONTROL] Enter resource:command and arguments, or /quit");
        }
        if (interactive) {
            input.emplace();
            logger->info("[CONTROL] W/A/S/D moves, X stops, Q disconnects");
            logger->info("[CONTROL] E enters as driver, P enters as passenger, F exits");
        }
        std::optional<vimp::Clock::time_point> activeSince;
        vimp::Clock::time_point nextPositionLog{};
        vimp::Clock::time_point nextNetworkStats{};
        vimp::Clock::time_point releaseAt{};
        vimp::Clock::time_point nextMove{};
        vimp::Clock::time_point lastResourceTick{};
        std::uint64_t loggedSnapshot = 0;
#ifdef _WIN32
        vimp::WindowsLatency latency;
        if (args.has("--launcher-rtt"))
            latency.connect(args.get("--launcher-rtt", ""));
#endif
        bool wasActive = false;
        engine.run(
            200,
            [&] {
                client.poll();
                const auto now = vimp::Clock::now();
                const bool active = client.state() == vimp::ClientState::Active;
                if (active && !wasActive) {
                    if (!activeSince)
                        activeSince = now;
                    lastResourceTick = now;
                    nextPositionLog = now;
                    nextNetworkStats = now + networkStatsPeriod;
                    loggedSnapshot = 0;
                    client.ping();
                }
                if (microphone) {
                    if (active && !wasActive)
                        client.enable_push_to_talk(true);
                    if (microphone->selected() && (!active || now >= releaseAt)) {
                        client.press_to_talk(false);
                        microphone->stop();
                        logger->info("[VOICE] Microphone off");
                    }
                    vimp::voice::Pcm samples;
                    for (int n = 0; n < 3 && microphone->capture(samples); ++n)
                        client.send_voice(samples);
                }
#ifdef _WIN32
                latency.publish(active ? client.rtt_ms() : std::nullopt);
                latency.publish_phase(launcher_phase(client.state()));
                if (latency.disconnect_requested())
                    stopRequested.test_and_set(std::memory_order_relaxed);
#endif
                wasActive = active;
                if (active && networkStatsMs && now >= nextNetworkStats) {
                    if (const auto stats = client.network_statistics()) {
                        const auto rtt = stats->applicationRttMs
                                             ? fmt::format("{:.1f}", *stats->applicationRttMs)
                                             : "-";
                        logger->info(
                            "[NET-STATS] session={} pongs={} snapshot={} app_rtt_ms={} "
                            "transport_rtt_ms={} sent_bytes_per_s={:.0f} received_bytes_per_s={:.0f} "
                            "pending_reliable={} pending_unreliable={}",
                            stats->session, stats->pongs, stats->snapshotSequence, rtt,
                            stats->transportRttMs, stats->sentBytesPerSecond,
                            stats->receivedBytesPerSecond, stats->pendingReliableBytes,
                            stats->pendingUnreliableBytes);
                    }
                    nextNetworkStats = now + networkStatsPeriod;
                }
                if (loadResources && client.state() == vimp::ClientState::Active &&
                    now - lastResourceTick >= std::chrono::milliseconds(33)) {
                    for (const auto &failure : resources.tick(
                             std::chrono::duration<double>(now - lastResourceTick).count()))
                        logger->error("[RESOURCE] Disabled {}: {}", failure.name, failure.reason);
                    lastResourceTick = now;
                }
                if (ui && !ui->poll(resources, active))
                    stopRequested.test_and_set(std::memory_order_relaxed);
                if (input) {
                    std::array<char, 32> keys{};
                    const auto count = input->read(keys);
                    for (const auto pressed : std::span(keys).first(count)) {
                        if (resourceConsole) {
                            const bool echo = input->terminal();
                            if (pressed == '\r' || pressed == '\n') {
                                if (echo)
                                    std::cout << std::endl;
                                if (invalidLine) {
                                    logger->warn("[CONTROL] Rejected input line");
                                } else if (line == "/quit") {
                                    stopRequested.test_and_set(std::memory_order_relaxed);
                                    break;
                                } else if (!line.empty()) {
                                    const auto split = line.find(' ');
                                    const std::string_view text(line);
                                    const auto arg = split == text.npos ? std::string_view{} : text.substr(split+1);
                                    if (!active || !resources.queue_command(text.substr(0, split), arg))
                                        logger->warn("[CONTROL] Command unavailable");
                                }
                                line.clear();
                                invalidLine = false;
                            } else if (pressed == '\b' || pressed == 127) {
                                if (!line.empty()) {
                                    line.pop_back();
                                    if (echo)
                                        std::cout << "\b \b" << std::flush;
                                }
                            } else if (pressed < 32 || pressed > 126 || line.size() >= 194) {
                                invalidLine = true;
                            } else if (!invalidLine) {
                                line.push_back(pressed);
                                if (echo)
                                    std::cout << pressed << std::flush;
                            }
                            continue;
                        }
                        const auto key =
                            static_cast<char>(std::tolower(static_cast<unsigned char>(pressed)));
                        if (microphone && active && (client.extensions() & vimp::protocol::voice_extension)) {
                            if (key == 't' && !microphone->selected()) {
                                microphone->select(micId);
                                client.press_to_talk(true);
                                releaseAt = now + std::chrono::seconds(10);
                                logger->info("[VOICE] Microphone on, R to release, 10 second limit");
                            } else if (key == 'r' && microphone->selected()) {
                                client.press_to_talk(false);
                                microphone->stop();
                                logger->info("[VOICE] Microphone off");
                            }
                        }
                        if (key == 'q')
                            stopRequested.test_and_set(std::memory_order_relaxed);
                        else if (key == 'x')
                            direction.reset();
                        else if (const auto action = vehicle_action_for_key(key)) {
                            direction.reset();
                            if (!client.request_vehicle(*action))
                                logger->warn("[CONTROL] Vehicle action unavailable");
                        } else if (const auto selected = direction_for_key(key))
                            direction = *selected;
                    }
                    if (input->closed())
                        stopRequested.test_and_set(std::memory_order_relaxed);
                }
                if (!stopRequested.test(std::memory_order_relaxed) &&
                    direction && now >= nextMove && client.move(*direction))
                    nextMove = now + vimp::movement_interval;
                if (client.state() == vimp::ClientState::Active && now >= nextPositionLog) {
                    const auto world = client.render_buffered_world(now);
                    if (world && world->sequence != loggedSnapshot) {
                        logger->info("[WORLD] Snapshot {} ({} entities)", world->sequence,
                                     world->entities.size());
                        for (const auto &entity : world->entities)
                            logger->info("[WORLD] Entity {} position {:.3f}, {:.3f}, {:.3f} ({})",
                                         entity.id, entity.position.x, entity.position.y,
                                         entity.position.z, vimp::entity_kind_name(entity.kind));
                        loggedSnapshot = world->sequence;
                        nextPositionLog = now + std::chrono::seconds(1);
                    }
                }
                if (stopRequested.test(std::memory_order_relaxed) ||
                    (activeSince && duration &&
                     now - *activeSince >= std::chrono::milliseconds(duration)))
                    client.disconnect();
            },
            [&] {
                return client.state() == vimp::ClientState::Closed ||
                       client.state() == vimp::ClientState::Failed;
            });
        logger->info("[WORLD] Received fragments={} compressed={} saved_bytes={}",
                     client.fragments_received(), client.compressed_fragments(), client.fragment_savings());
        return client.state() == vimp::ClientState::Closed ? 0 : 1;
    } catch (const std::exception &error) {
        std::cerr << "[FATAL] " << error.what() << '\n';
        return 1;
    }
}
// ROCLIC
