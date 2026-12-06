// ROCLIC
#include "adapters/mock/mock_game_adapter.hpp"
#include "engine/core/cli.hpp"
#include "engine/resources/resource_manager.hpp"
#include "engine/scripting/script_runtime.hpp"
#include "server/join_tickets.hpp"
#include "server/server.hpp"
#include "server/status_file.hpp"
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
        vimp::Arguments args(
            argc, argv,
            {"--config", "--run-for-ms", "--script", "--resources", "--status-file", "--join-key"});
        if (args.has("--help")) {
            std::cout << "vimp-server [--config configs/server.json] [--run-for-ms "
                         "0..86400000] [--script path.lua | --resources directory] "
                         "[--status-file status.json [--join-key path]]\n"
                         "Ctrl+C stops the server.\n";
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
        vimp::ResourceManager resources(adapter);
        if (args.has("--script") && args.has("--resources"))
            throw std::invalid_argument("Choose one of --script or --resources");
        if (args.has("--script")) {
            script.start(vimp::read_script_source(args.get("--script", "")));
            logger->info("[SCRIPT] Loaded");
        }
        if (args.has("--resources")) {
            resources.start(args.get("--resources", ""));
            for (const auto &name : resources.active_resources())
                logger->info("[RESOURCE] Loaded {}", name);
        }
        std::optional<vimp::JoinTickets> tickets;
        if (args.has("--join-key")) {
            if (!args.has("--status-file"))
                throw std::invalid_argument(
                    "--join-key requires --status-file for issuing invitations");
            const std::filesystem::path keyPath = args.get("--join-key", "");
            const std::filesystem::path statusPath = args.get("--status-file", "");
            tickets.emplace(keyPath);
            if (std::filesystem::exists(statusPath) &&
                std::filesystem::equivalent(keyPath, statusPath))
                throw std::invalid_argument("The join key and the status file must differ");
        }
        vimp::Server server(network, config, logger, &adapter, vehicle,
                            tickets ? &*tickets : nullptr);
        std::optional<vimp::StatusFile> status;
        if (args.has("--status-file"))
            status.emplace(args.get("--status-file", ""), tickets ? tickets->epoch() : "");
        server.start();
        if (status)
            status->publish(0, config.maxPlayers, true);
        std::signal(SIGINT, handle_signal);
        std::signal(SIGTERM, handle_signal);
        const auto started = vimp::Clock::now();
        auto lastTick = started;
        auto nextStatus = started + std::chrono::seconds(1);
        bool statusFailed = false;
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
                const auto tickSeconds = std::chrono::duration<double>(now - lastTick).count();
                if (script.active()) {
                    try {
                        script.tick(tickSeconds);
                    } catch (const std::exception &error) {
                        logger->error("[SCRIPT] Disabled after failure: {}", error.what());
                    }
                }
                for (const auto &failure : resources.tick(tickSeconds))
                    logger->error("[RESOURCE] Disabled {}: {}", failure.name, failure.reason);
                lastTick = now;
                server.poll();
                if (status && now >= nextStatus) {
                    nextStatus = now + std::chrono::seconds(1);
                    try {
                        status->publish(server.player_count(), config.maxPlayers, true);
                        if (statusFailed)
                            logger->info("[STATUS] Recovered status file");
                        statusFailed = false;
                    } catch (const std::exception &error) {
                        if (!statusFailed)
                            logger->error("[STATUS] Could not publish: {}", error.what());
                        statusFailed = true;
                    }
                }
            },
            [&] {
                return stopRequested != 0 || (duration && vimp::Clock::now() - started >=
                                                              std::chrono::milliseconds(duration));
            });
        server.stop();
        if (status) {
            try {
                status->publish(0, config.maxPlayers, false);
            } catch (const std::exception &error) {
                logger->error("[STATUS] Could not publish final state: {}", error.what());
            }
        }
        resources.stop();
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
