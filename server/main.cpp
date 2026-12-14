// ROCLIC
#include "adapters/mock/mock_game_adapter.hpp"
#include "adapters/mock/mock_scenario.hpp"
#include "engine/core/cli.hpp"
#include "engine/resources/resource_database.hpp"
#include "engine/resources/resource_manager.hpp"
#include "engine/scripting/script_runtime.hpp"
#include "server/join_tickets.hpp"
#include "server/server.hpp"
#include "server/status_file.hpp"
#include <algorithm>
#include <csignal>
#include <iostream>
// ROCLIC

namespace {
volatile std::sig_atomic_t stopRequested = 0;
extern "C" void handle_signal(int) { stopRequested = 1; }

bool lease_active(const std::filesystem::path &file) {
    std::error_code error;
    const auto updated = std::filesystem::last_write_time(file, error);
    if (error)
        return false;
    const auto age = std::filesystem::file_time_type::clock::now() - updated;
    return age >= -std::chrono::seconds(15) && age < std::chrono::seconds(15);
}
} // namespace
int main(int argc, char **argv) {
    try {
        vimp::Arguments args(argc, argv,
                             {"--config", "--run-for-ms", "--script", "--resources",
                              "--status-file", "--join-key", "--supervisor-lease", "--world",
                              "--world-capacity", "--demo-vehicles", "--command", "--command-arg", "--resource-db"});
        if (args.has("--help")) {
            std::cout << "vimp-server [--config configs/server.json] [--run-for-ms "
                         "0..86400000] [--script path.lua | --resources directory] "
                         "[--status-file status.json [--join-key path]] [--supervisor-lease path] "
                         "[--world demo|empty] [--world-capacity 1..1024 with interestRadius]\n"
                         "            [--demo-vehicles 1..32]\n"
                         "            [--command resource:name [--command-arg text]]\n"
                         "            [--resource-db path.sqlite]\n"
                         "Ctrl+C stops the server.\n";
            return 0;
        }
        if (args.has("--version")) {
            std::cout << "VIMP " << vimp::version << '\n';
            return 0;
        }
        if ((args.has("--command") && !args.has("--resources")) ||
            (args.has("--command-arg") && !args.has("--command")))
            throw std::invalid_argument(
                "--command requires --resources and --command-arg requires --command");
        if (args.has("--resource-db") && !args.has("--resources"))
            throw std::invalid_argument("--resource-db requires --resources");
        const auto config = vimp::ServerConfig::load(args.get("--config", "configs/server.json"));
        if (config.startResources && !config.startResources->empty() && !args.has("--resources"))
            throw std::invalid_argument("startResources requires --resources directory");
        if (!config.resourceSettings.empty() && !args.has("--resources"))
            throw std::invalid_argument("resourceSettings requires --resources directory");
        if (config.resourceProfileIntervalMs && !args.has("--resources"))
            throw std::invalid_argument("resourceProfileIntervalMs requires --resources directory");
        const auto duration = args.number("--run-for-ms", 0, 86400000);
        const auto worldMode = args.get("--world", "demo");
        if (worldMode != "demo" && worldMode != "empty")
            throw std::invalid_argument("--world must be demo or empty");
        const auto vehicleCount = args.number("--demo-vehicles", 1, vimp::max_demo_vehicles);
        if (!vehicleCount || (worldMode != "demo" && args.has("--demo-vehicles")))
            throw std::invalid_argument("--demo-vehicles requires 1..32 vehicles in the demo world");
        const auto maxWorld = config.interestRadius ? vimp::max_simulated_entities
                                                    : vimp::protocol::max_world_entities;
        const auto minimumCapacity = worldMode == "demo" ? vehicleCount + 1 : 1;
        const auto defaultCapacity =
            std::max(static_cast<std::uint32_t>(vimp::protocol::max_snapshot_entities),
                     minimumCapacity + 1);
        const auto worldCapacity =
            args.number("--world-capacity", defaultCapacity, static_cast<std::uint32_t>(maxWorld));
        if (worldCapacity < minimumCapacity)
            throw std::invalid_argument("World capacity must fit the selected scenario");
        const std::filesystem::path supervisorLease = args.get("--supervisor-lease", "");
        if (args.has("--supervisor-lease") && !lease_active(supervisorLease))
            throw std::invalid_argument("The supervisor lease is missing or expired");
        auto logger = vimp::make_logger("server", config.logLevel);
        std::cout << "========================================\n        VIMP Dedicated Server\n    "
                     "          v"
                  << vimp::version << "\n========================================\n"
                  << std::flush;
        vimp::Engine engine(logger);
        engine.initialize();
        vimp::NetworkRuntime network(logger);
        vimp::MockGameAdapter adapter(false, worldCapacity);
        adapter.initialize();
        std::optional<vimp::MockScenario> scenario;
        if (worldMode == "demo")
            scenario.emplace(adapter, vehicleCount);
        vimp::ScriptRuntime script(
            adapter, [&logger](std::string_view message) { logger->info("[SCRIPT] {}", message); });
        std::optional<vimp::ResourceDatabase> resourceDatabase;
        vimp::ResourceManager resources(
            adapter,
            [&logger](std::string_view name, std::string_view message) {
                logger->info("[RESOURCE:{}] {}", name, message);
            },
            config.resourceSettings);
        if (args.has("--resource-db")) {
            const auto path = args.get("--resource-db", "");
            if (path.empty())
                throw std::invalid_argument("--resource-db requires a file path");
            const auto databasePath = std::filesystem::weakly_canonical(path);
            for (const auto option :
                 {"--config", "--status-file", "--join-key", "--supervisor-lease"}) {
                const auto other = args.get(
                    option, option == std::string_view("--config") ? "configs/server.json" : "");
                if (other.empty())
                    continue;
                const auto otherPath = std::filesystem::weakly_canonical(other);
                std::error_code error;
                if (otherPath == databasePath ||
                    std::filesystem::equivalent(otherPath, databasePath, error))
                    throw std::invalid_argument("--resource-db requires a separate file");
            }
            resourceDatabase.emplace(path);
            resources.set_storage(*resourceDatabase);
        }
        if (args.has("--script") && args.has("--resources"))
            throw std::invalid_argument("Choose one of --script or --resources");
        if (args.has("--script")) {
            script.start(vimp::read_script_source(args.get("--script", "")));
            logger->info("[SCRIPT] Loaded");
        }
        if (args.has("--resources")) {
            const auto root = args.get("--resources", "");
            if (config.resourceProfileIntervalMs)
                resources.enable_tick_profiling();
            if (config.startResources)
                resources.start(root, *config.startResources);
            else
                resources.start(root);
            for (const auto &name : resources.active_resources())
                logger->info("[RESOURCE] Loaded {}", name);
        }
        if (args.has("--command") &&
            !resources.queue_command(args.get("--command", ""), args.get("--command-arg", "")))
            throw std::invalid_argument("Command was not registered by an active resource");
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
        vimp::Server server(network, config, logger, &adapter, {}, tickets ? &*tickets : nullptr);
        if (scenario)
            server.set_drivable_vehicles(scenario->vehicles());
        if (args.has("--resources")) {
            resources.set_network_sender([&server](std::uint64_t session, std::string_view resource,
                                                   std::string_view topic,
                                                   vimp::ResourceSetting value) {
                return server.send_resource_event(
                    {session, std::string(resource), std::string(topic), std::move(value)});
            });
            server.set_resource_event_sink(
                [&resources](const vimp::protocol::ResourceEvent &event) {
                    resources.receive_network_event(event.session, event.resource, event.topic,
                                                    event.value);
                });
        }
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
        const auto profileInterval = std::chrono::milliseconds(config.resourceProfileIntervalMs);
        auto nextResourceReport = started + profileInterval;
        auto nextSupervisorCheck = started;
        bool statusFailed = false;
        engine.run(
            config.tickRate,
            [&] {
                const auto now = vimp::Clock::now();
                if (scenario)
                    scenario->tick(now - started);
                const auto tickSeconds = std::chrono::duration<double>(now - lastTick).count();
                const auto roster = server.player_roster();
                if (script.active()) {
                    try {
                        script.tick(tickSeconds, roster);
                    } catch (const std::exception &error) {
                        logger->error("[SCRIPT] Disabled after failure: {}", error.what());
                    }
                }
                for (const auto &failure : resources.tick(tickSeconds, roster))
                    logger->error("[RESOURCE] Disabled {}: {}", failure.name, failure.reason);
                lastTick = now;
                server.poll();
                if (profileInterval.count() && now >= nextResourceReport) {
                    nextResourceReport = now + profileInterval;
                    for (const auto &sample : resources.resource_metrics())
                        logger->info("[LUA-PROFILE] name={} active={} ticks={} tick_wall_ns={} "
                                     "max_tick_wall_ns={} lua_heap_bytes={} lua_peak_heap_bytes={}",
                                     sample.name, sample.active, sample.ticks.count,
                                     sample.ticks.wallNanoseconds, sample.ticks.maxWallNanoseconds,
                                     sample.heap.bytes, sample.heap.peakBytes);
                }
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
                const auto now = vimp::Clock::now();
                if (!supervisorLease.empty() && now >= nextSupervisorCheck) {
                    nextSupervisorCheck = now + std::chrono::milliseconds(250);
                    if (!lease_active(supervisorLease)) {
                        logger->info("[SUPERVISOR] Lease ended, stopping the server");
                        return true;
                    }
                }
                return stopRequested != 0 ||
                       (duration && now - started >= std::chrono::milliseconds(duration));
            });
        server.stop();
        const auto &stats = server.stats();
        logger->debug("[WORLD] Encoded {} fragments, queued {} fragments ({} VIMP bytes)",
                      stats.worldFragmentsEncoded, stats.worldFragmentsSent,
                      stats.worldFragmentBytes);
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
