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
        engine.run(
            200,
            [&] {
                client.poll();
                if (client.state() == vimp::ClientState::Active && !activeSince) {
                    activeSince = vimp::Clock::now();
                    client.ping();
                }
                if (stopRequested ||
                    (activeSince && duration &&
                     vimp::Clock::now() - *activeSince >= std::chrono::milliseconds(duration)))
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
