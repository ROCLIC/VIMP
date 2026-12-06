#include "adapters/mock/mock_game_adapter.hpp"
#include "engine/core/cli.hpp"
#include "server/server.hpp"
#include <cmath>
#include <csignal>
#include <iostream>

namespace {
volatile std::sig_atomic_t stopRequested = 0;
extern "C" void handle_signal(int) { stopRequested = 1; }
} // namespace
int main(int argc, char **argv) {
    try {
        vimp::Arguments args(argc, argv, {"--config", "--run-for-ms"});
        if (args.has("--help")) {
            std::cout << "vimp-server [--config configs/server.json] [--run-for-ms "
                         "0..86400000]\nCtrl+C stops the server.\n";
            return 0;
        }
        if (args.has("--version")) {
            std::cout << "VIMP " << vimp::version << '\n';
            return 0;
        }
        const auto config = vimp::ServerConfig::load(args.get("--config", "configs/server.json"));
        const auto duration = args.number("--run-for-ms", 0, 86400000);
        auto logger = vimp::make_logger("server", config.logLevel);
        std::cout << "========================================\n        VIMP Dedicated Server\n    "
                     "          v"
                  << vimp::version << "\n========================================\n"
                  << std::flush;
        vimp::Engine engine(logger);
        engine.initialize();
        vimp::NetworkRuntime network(logger);
        vimp::MockGameAdapter adapter;
        adapter.initialize();
        vimp::Server server(network, config, logger, &adapter);
        server.start();
        std::signal(SIGINT, handle_signal);
        std::signal(SIGTERM, handle_signal);
        const auto started = vimp::Clock::now();
        engine.run(
            config.tickRate,
            [&] {
                const auto elapsed = std::chrono::duration<double>(vimp::Clock::now() - started);
                const auto angle = elapsed.count();
                adapter.update_entity(1, {10.0 * std::cos(angle), 10.0 * std::sin(angle), 0});
                server.poll();
            },
            [&] {
                return stopRequested != 0 || (duration && vimp::Clock::now() - started >=
                                                              std::chrono::milliseconds(duration));
            });
        server.stop();
        adapter.shutdown();
        engine.shutdown();
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "[FATAL] " << error.what() << '\n';
        return 1;
    }
}
