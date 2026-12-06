#include "client/client.hpp"
#include "engine/core/cli.hpp"
#include <csignal>
#include <iostream>

namespace {
volatile std::sig_atomic_t stopRequested = 0;
extern "C" void handle_signal(int) { stopRequested = 1; }
} // namespace
int main(int argc, char **argv) {
    try {
        vimp::Arguments args(argc, argv,
                             {"--host", "--port", "--name", "--run-for-ms", "--log-level"});
        if (args.has("--help")) {
            std::cout << "vimp-client [--host 127.0.0.1] [--port 30120] [--name Player]\n"
                         "            [--run-for-ms 0..86400000] [--log-level info]\nCtrl+C "
                         "disconnects; duration starts after handshake.\n";
            return 0;
        }
        if (args.has("--version")) {
            std::cout << "VIMP " << vimp::version << '\n';
            return 0;
        }
        const auto port = args.number("--port", 30120, 65535);
        const auto duration = args.number("--run-for-ms", 0, 86400000);
        auto logger = vimp::make_logger("client", args.get("--log-level", "info"));
        vimp::Engine engine(logger);
        engine.initialize();
        vimp::NetworkRuntime network(logger);
        vimp::Client client(network, logger);
        client.connect(args.get("--host", "127.0.0.1"), static_cast<std::uint16_t>(port),
                       args.get("--name", "Player"));
        std::signal(SIGINT, handle_signal);
        std::signal(SIGTERM, handle_signal);
        std::optional<vimp::Clock::time_point> activeSince;
        vimp::Clock::time_point nextPositionLog{};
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
                const auto &snapshot = client.latest_snapshot();
                if (client.state() == vimp::ClientState::Active && snapshot &&
                    snapshot->sequence != loggedSnapshot && now >= nextPositionLog) {
                    logger->info("[WORLD] Snapshot {} ({} entities)", snapshot->sequence,
                                 snapshot->entities.size());
                    for (const auto &entity : snapshot->entities)
                        logger->info("[WORLD] Entity {} position {:.3f}, {:.3f}, {:.3f}", entity.id,
                                     entity.xMm / 1000.0, entity.yMm / 1000.0, entity.zMm / 1000.0);
                    loggedSnapshot = snapshot->sequence;
                    nextPositionLog = now + std::chrono::seconds(1);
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
