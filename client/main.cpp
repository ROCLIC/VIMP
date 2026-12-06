// ROCLIC
#include "client/client.hpp"
#include "engine/core/cli.hpp"
#include <csignal>
#include <iostream>
// ROCLIC

namespace {
volatile std::sig_atomic_t stopRequested = 0;
extern "C" void handle_signal(int) { stopRequested = 1; }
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
} // namespace
int main(int argc, char **argv) {
    try {
        vimp::Arguments args(
            argc, argv,
            {"--host", "--port", "--name", "--run-for-ms", "--log-level", "--move", "--drive"});
        if (args.has("--help")) {
            std::cout << "vimp-client [--host 127.0.0.1] [--port 30120] [--name Player]\n"
                         "            [--run-for-ms 0..86400000] [--log-level info]\n"
                         "            [--move north|east|south|west] [--drive "
                         "north|east|south|west]\nCtrl+C "
                         "disconnects; duration starts after handshake.\n";
            return 0;
        }
        if (args.has("--version")) {
            std::cout << "VIMP " << vimp::version << '\n';
            return 0;
        }
        const auto port = args.number("--port", 30120, 65535);
        const auto duration = args.number("--run-for-ms", 0, 86400000);
        std::optional<vimp::MoveDirection> direction;
        vimp::ConnectOptions connection;
        const auto drives = args.has("--drive");
        if (drives && args.has("--move"))
            throw std::invalid_argument("Choose one of --move or --drive");
        if (drives || args.has("--move")) {
            direction = parse_direction(args.get(drives ? "--drive" : "--move", ""));
            auto control = vimp::protocol::player_movement_capability;
            if (drives)
                control |= vimp::protocol::vehicle_control_capability;
            connection.requestedCapabilities |= control;
            connection.requiredCapabilities |= control;
        }
        auto logger = vimp::make_logger("client", args.get("--log-level", "info"));
        vimp::Engine engine(logger);
        engine.initialize();
        vimp::NetworkRuntime network(logger);
        vimp::Client client(network, logger);
        client.connect(args.get("--host", "127.0.0.1"), static_cast<std::uint16_t>(port),
                       args.get("--name", "Player"), connection);
        std::signal(SIGINT, handle_signal);
        std::signal(SIGTERM, handle_signal);
        std::optional<vimp::Clock::time_point> activeSince;
        vimp::Clock::time_point nextPositionLog{};
        vimp::Clock::time_point nextMove{};
        std::uint64_t loggedSnapshot = 0;
        engine.run(
            200,
            [&] {
                client.poll();
                const auto now = vimp::Clock::now();
                if (client.state() == vimp::ClientState::Active && !activeSince) {
                    activeSince = now;
                    client.ping();
                }
                if (direction && now >= nextMove && client.move(*direction))
                    nextMove = now + vimp::movement_interval;
                if (client.state() == vimp::ClientState::Active && now >= nextPositionLog) {
                    const auto world = client.render_world(now - std::chrono::milliseconds(150));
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
                if (stopRequested || (activeSince && duration &&
                                      now - *activeSince >= std::chrono::milliseconds(duration)))
                    client.disconnect();
            },
            [&] {
                return client.state() == vimp::ClientState::Closed ||
                       client.state() == vimp::ClientState::Failed;
            });
        return client.state() == vimp::ClientState::Closed ? 0 : 1;
    } catch (const std::exception &error) {
        std::cerr << "[FATAL] " << error.what() << '\n';
        return 1;
    }
}
// ROCLIC
