// ROCLIC
#include "adapters/mock/mock_game_adapter.hpp"
#include "engine/core/cli.hpp"
#include "engine/scripting/script_runtime.hpp"
#include "server/server.hpp"
#include <cmath>
#include <csignal>
#include <iostream>
// ROCLIC

namespace {
volatile std::sig_atomic_t stopRequested = 0;
extern "C" void handle_signal(int) { stopRequested = 1; }
} // namespace
int main(int argc, char **argv) {
    try {
        vimp::Arguments args(argc, argv, {"--config", "--run-for-ms", "--script"});
        if (args.has("--help")) {
            std::cout << "vimp-server [--config configs/server.json] [--run-for-ms "
                         "0..86400000] [--script path.lua]\nCtrl+C stops the server.\n";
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
        const auto primary = adapter.entities().front().id;
        const auto vehicle = adapter.spawn_entity({-4, -4, 0}, vimp::EntityKind::Vehicle);
        vimp::ScriptRuntime script(adapter);
        if (args.has("--script")) {
            script.start(vimp::read_script_source(args.get("--script", "")));
            logger->info("[SCRIPT] Loaded");
        }
        vimp::Server server(network, config, logger, &adapter, vehicle);
        server.start();
        std::signal(SIGINT, handle_signal);
        std::signal(SIGTERM, handle_signal);
        const auto started = vimp::Clock::now();
        auto lastTick = started;
        auto nextMarkerChange = started + std::chrono::seconds(2);
        std::optional<vimp::EntityId> marker;
        engine.run(
            config.tickRate,
            [&] {
                const auto now = vimp::Clock::now();
                const auto elapsed = std::chrono::duration<double>(now - started);
                const auto angle = elapsed.count();
                adapter.update_entity(primary, {10.0 * std::cos(angle), 10.0 * std::sin(angle), 0});
                if (now >= nextMarkerChange) {
                    if (marker) {
                        adapter.despawn_entity(*marker);
                        marker.reset();
                    } else {
                        marker = adapter.spawn_entity({0, 0, 2});
                    }
                    nextMarkerChange = now + std::chrono::seconds(2);
                }
                if (script.active()) {
                    try {
                        script.tick(std::chrono::duration<double>(now - lastTick).count());
                    } catch (const std::exception &error) {
                        logger->error("[SCRIPT] Disabled after failure: {}", error.what());
                    }
                }
                lastTick = now;
                server.poll();
            },
            [&] {
                return stopRequested != 0 || (duration && vimp::Clock::now() - started >=
                                                              std::chrono::milliseconds(duration));
            });
        server.stop();
        script.stop();
        adapter.shutdown();
        engine.shutdown();
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "[FATAL] " << error.what() << '\n';
        return 1;
    }
}
// ROCLIC
