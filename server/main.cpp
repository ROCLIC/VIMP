// ROCLIC
#include "adapters/interface/server_adapter.hpp"
#include "engine/core/cli.hpp"
#include "engine/resources/resource_database.hpp"
#include "engine/resources/resource_manager.hpp"
#include "engine/scripting/script_runtime.hpp"
#include "server/join_tickets.hpp"
#include "server/ban_reader.hpp"
#include "engine/core/resource_names.hpp"
#include "server/server.hpp"
#include "server/status_file.hpp"
#include "server/panel_bridge.hpp"
#include "server/vehicle_position_store.hpp"
#include "server/world_checkpoint.hpp"
#include <algorithm>
#include <spdlog/async.h>
#include <sstream>
#include <atomic>
#include <csignal>
#include <iostream>
// ROCLIC

namespace {
static_assert(vimp::max_demo_vehicles == vimp::VehiclePositionStore::max_slots);
constinit std::atomic_flag stopRequested{};
extern "C" void handle_signal(int) { stopRequested.test_and_set(std::memory_order_relaxed); }

vimp::Clock::time_point lease_deadline(const std::filesystem::path &file) {
    using namespace std::chrono;
    std::error_code error;
    const auto updated = std::filesystem::last_write_time(file, error);
    if (error)
        return vimp::Clock::time_point::min();
    const auto now = vimp::Clock::now();
    const auto wall = std::filesystem::file_time_type::clock::now();
    if (updated > wall + seconds(15) || updated <= wall - seconds(15))
        return vimp::Clock::time_point::min();
    // A future timestamp must not grant extra time if the next read blocks.
    const auto age = wall - std::min(wall, updated);
    return now + duration_cast<vimp::Clock::duration>(seconds(15) - age);
}

std::filesystem::path separate_database_path(const vimp::Arguments &args, const std::string &option) {
    const auto path = args.get(option, "");
    if (path.empty())
        throw std::invalid_argument(option + " requires a file path");
    const auto resolved = std::filesystem::weakly_canonical(path);
    for (const auto name : {"--config", "--status-file", "--join-key", "--supervisor-lease",
                            "--script", "--moderation-db", "--resource-db", "--vehicle-db", "--restore-world"}) {
        if (option == name)
            continue;
        const auto value =
            args.get(name, std::string_view(name) == "--config" ? "configs/server.json" : "");
        if (value.empty())
            continue;
        const auto other = std::filesystem::weakly_canonical(value);
        std::error_code error;
        if (other == resolved || std::filesystem::equivalent(other, resolved, error))
            throw std::invalid_argument(option + " requires a separate file");
    }
    return resolved;
}

constexpr std::size_t tick_profile_capacity = 8192;

struct DedicatedTickSample {
    vimp::TickTiming tick;
    vimp::Clock::duration expiry{}, simulation{}, lua{}, admission{}, maintenance{}, reporting{}, status{};
    vimp::ServerPollTiming poll;
};

struct TickTotals {
    std::uint64_t observed{}, deadlineMisses{}, workOverruns{};
    vimp::Clock::duration maxWork{}, maxDelay{};

    // ROCLIC: retain one correlated peak even after the percentile window fills.
    DedicatedTickSample peak{};
    std::uint64_t peakIndex{}, latestIndex{};
    vimp::TickTiming latest{};

    void observe(const DedicatedTickSample &sample) {
        const auto &tick = sample.tick;
        ++observed;
        deadlineMisses += tick.finishDelay > vimp::Clock::duration::zero();
        workOverruns += tick.work > std::chrono::nanoseconds{1'000'000'000 / tick.rateHz};
        if (observed == 1 || tick.work > maxWork) {
            maxWork = tick.work;
            peakIndex = observed;
            peak = sample;
        }
        if (observed == 1 || tick.finishDelay > maxDelay) {
            maxDelay = tick.finishDelay;
            latestIndex = observed;
            latest = tick;
        }
    }
};

std::string lifetime_json(const TickTotals &lifetime) {
    using Nanoseconds = std::chrono::nanoseconds;
    std::ostringstream report;
    const auto &peak = lifetime.peak;
    const auto ns = [](auto duration) { return std::chrono::duration_cast<Nanoseconds>(duration).count(); };
    report << "{\"observed_ticks\":" << lifetime.observed
              << ",\"deadline_misses\":" << lifetime.deadlineMisses
              << ",\"work_overruns\":" << lifetime.workOverruns
              << ",\"max_work_ns\":" << std::chrono::duration_cast<Nanoseconds>(lifetime.maxWork).count()
              << ",\"max_finish_delay_ns\":" << std::chrono::duration_cast<Nanoseconds>(lifetime.maxDelay).count()
              << ",\"finish_peak\":{\"tick\":" << lifetime.latestIndex
              << ",\"rate_hz\":" << lifetime.latest.rateHz
              << ",\"start_delay_ns\":" << ns(lifetime.latest.startDelay)
              << ",\"work_ns\":" << ns(lifetime.latest.work)
              << ",\"finish_delay_ns\":" << ns(lifetime.latest.finishDelay) << "}"
              << ",\"peak\":{\"tick\":" << lifetime.peakIndex
              << ",\"work_ns\":" << ns(peak.tick.work)
              << ",\"simulation_ns\":" << ns(peak.simulation)
              << ",\"lua_ns\":" << ns(peak.lua)
              << ",\"receive_ns\":" << ns(peak.poll.receive)
              << ",\"sessions_ns\":" << ns(peak.poll.sessions)
              << ",\"replication_ns\":" << ns(peak.poll.replication)
              << ",\"admission_ns\":" << ns(peak.admission)
              << ",\"maintenance_ns\":" << ns(peak.maintenance)
              << ",\"reporting_ns\":" << ns(peak.reporting)
              << ",\"status_ns\":" << ns(peak.status)
              << ",\"stop_check_ns\":" << ns(peak.tick.stopCheck)
              << ",\"idle_check_ns\":" << ns(peak.tick.idleCheck)
              << ",\"expiry_ns\":" << ns(peak.expiry)
              << "}}";
    return report.str();
}

void write_tick_profile(std::span<const DedicatedTickSample> samples,
                        std::span<const vimp::Clock::duration> statusWrites,
                        const TickTotals &lifetime,
                        std::uint64_t total, std::uint32_t rate, std::uint32_t idleRate) {
    using Nanoseconds = std::chrono::nanoseconds;
    const auto period = Nanoseconds{1000000000 / rate};
    TickTotals window;
    for (const auto &sample : samples)
        window.observe(sample);
    const auto idleTicks = std::ranges::count_if(samples, [idleRate](const auto &sample) {
        return sample.tick.rateHz == idleRate;
    });
    std::size_t rateChanges = 0;
    Nanoseconds::rep idleIntervals = 0, activeIntervals = 0;
    Nanoseconds idleElapsed{}, activeElapsed{};
    for (std::size_t index = 1; index < samples.size(); ++index) {
        const auto &previous = samples[index - 1].tick;
        const auto &current = samples[index].tick;
        rateChanges += previous.rateHz != current.rateHz;
        const auto interval = std::chrono::duration_cast<Nanoseconds>(current.startedAt - previous.startedAt);
        if (previous.rateHz == idleRate) {
            idleElapsed += interval;
            ++idleIntervals;
        } else {
            activeElapsed += interval;
            ++activeIntervals;
        }
    }
    std::ostringstream report;
    report << "VIMP_TICK_PROFILE {\"tick_rate_hz\":" << rate
              << ",\"period_ns\":" << period.count() << ",\"total_ticks\":" << total
              << ",\"lifetime\":" << lifetime_json(lifetime)
              << ",\"sample_ticks\":" << samples.size() << ",\"deadline_misses\":" << window.deadlineMisses
              << ",\"work_overruns\":" << window.workOverruns << ",\"status_writes\":" << statusWrites.size()
              << ",\"idle_tick_rate_hz\":" << idleRate << ",\"idle_ticks\":" << idleTicks
              << ",\"rate_changes\":" << rateChanges
              << ",\"first_rate_hz\":" << (samples.empty() ? 0 : samples.front().tick.rateHz)
              << ",\"last_rate_hz\":" << (samples.empty() ? 0 : samples.back().tick.rateHz)
              << ",\"mean_idle_interval_ns\":" << (idleIntervals ? idleElapsed.count() / idleIntervals : 0)
              << ",\"mean_active_interval_ns\":" << (activeIntervals ? activeElapsed.count() / activeIntervals : 0);
    std::vector<Nanoseconds::rep> values;
    values.reserve(samples.size());
    const auto summarize = [&](std::string_view name) {
        std::ranges::sort(values);
        const auto percentile = [&](std::size_t rank) {
            return values.empty() ? Nanoseconds::rep{} : values[(values.size() * rank + 99) / 100 - 1];
        };
        report << ",\"" << name << "\":{\"p50\":" << percentile(50)
                  << ",\"p95\":" << percentile(95) << ",\"p99\":" << percentile(99)
                  << ",\"max\":" << percentile(100) << '}';
    };
    const auto summarizeTicks = [&](std::string_view name, auto duration) {
        values.clear();
        for (const auto &sample : samples)
            values.push_back(std::chrono::duration_cast<Nanoseconds>(duration(sample)).count());
        summarize(name);
    };
    summarizeTicks("work_ns", [](const auto &sample) { return sample.tick.work; });
    summarizeTicks("start_delay_ns", [](const auto &sample) { return sample.tick.startDelay; });
    summarizeTicks("finish_delay_ns", [](const auto &sample) { return sample.tick.finishDelay; });
    summarizeTicks("simulation_ns", [](const auto &sample) { return sample.simulation; });
    summarizeTicks("lua_ns", [](const auto &sample) { return sample.lua; });
    summarizeTicks("receive_ns", [](const auto &sample) { return sample.poll.receive; });
    summarizeTicks("sessions_ns", [](const auto &sample) { return sample.poll.sessions; });
    summarizeTicks("replication_ns", [](const auto &sample) { return sample.poll.replication; });
    values.clear();
    for (const auto elapsed : statusWrites)
        values.push_back(std::chrono::duration_cast<Nanoseconds>(elapsed).count());
    summarize("status_write_ns");
    report << "}\n";
    std::cout << report.str();
}
} // namespace
int main(int argc, char **argv) {
    try {
        vimp::Arguments args(argc, argv,
                             {"--config", "--run-for-ms", "--script", "--resources",
                              "--status-file", "--join-key", "--supervisor-lease", "--world",
                              "--moderation-db", "--ban-scope", "--panel-control", "--validate-config",
                              "--world-capacity", "--demo-vehicles", "--vehicle-db", "--command",
                              "--command-arg", "--resource-adapter", "--resource-db", "--tick-profile", "--restore-world", "--voice-radius"});
        if (args.has("--help")) {
            std::cout << "vimp-server [--config configs/server.json] [--validate-config 1] [--run-for-ms "
                         "0..86400000] [--script path.lua | --resources directory] "
                         "[--status-file status.json [--join-key path]] [--supervisor-lease path [--panel-control 1]] "
                         "[--world demo|empty] [--world-capacity 1..1024 with interestRadius]\n"
                         "            [--voice-radius 1..1000]\n"
                         "            [--demo-vehicles 1..32] [--vehicle-db path.sqlite] [--restore-world path.sqlite]\n"
                         "            [--command resource:name [--command-arg text]]\n"
                         "            [--resource-db path.sqlite] [--tick-profile 0|1]\n"
#ifdef VIMP_POSTGRES
                         "            [--resource-adapter postgresql] (instead of --resource-db)\n"
#endif
#ifdef VIMP_MYSQL
                         "            [--resource-adapter mysql|mariadb] (instead of --resource-db)\n"
#endif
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
        if (args.has("--resource-adapter") &&
            (!args.has("--resources") || args.has("--resource-db")))
            throw std::invalid_argument("--resource-adapter requires --resources without --resource-db");
        if (args.has("--resource-db") && !args.has("--resources"))
            throw std::invalid_argument("--resource-db requires --resources");
        const auto config = vimp::ServerConfig::load(args.get("--config", "configs/server.json"));
        if (config.startResources && !config.startResources->empty() && !args.has("--resources"))
            throw std::invalid_argument("startResources requires --resources directory");
        if (!config.resourceBudgets.empty() && !args.has("--resources"))
            throw std::invalid_argument("resourceBudgets requires --resources directory");
        if (!config.resourceSettings.empty() && !args.has("--resources"))
            throw std::invalid_argument("resourceSettings requires --resources directory");
        if (config.resourceProfileIntervalMs && !args.has("--resources"))
            throw std::invalid_argument("resourceProfileIntervalMs requires --resources directory");
        if (args.has("--validate-config")) {
            if (args.get("--validate-config", "") != "1")
                throw std::invalid_argument("Expected --validate-config 1");
            std::cout << "Configuration valid\n";
            return 0;
        }
        const auto duration = args.number("--run-for-ms", 0, 86400000);
        const auto profileTicks = args.number("--tick-profile", 0, 1) == 1;
        const auto worldMode = args.get("--world", "demo");
        if (worldMode != "demo" && worldMode != "empty")
            throw std::invalid_argument("--world must be demo or empty");
        const auto vehicleCount = args.number("--demo-vehicles", 1, vimp::max_demo_vehicles);
        if (!vehicleCount || (worldMode != "demo" && args.has("--demo-vehicles")))
            throw std::invalid_argument("--demo-vehicles requires 1..32 vehicles in the demo world");
        if (worldMode != "demo" && args.has("--vehicle-db"))
            throw std::invalid_argument("--vehicle-db requires --world demo");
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
        if (args.has("--supervisor-lease") && lease_deadline(supervisorLease) <= vimp::Clock::now())
            throw std::invalid_argument("The supervisor lease is missing or expired");
        auto logger = vimp::make_logger("server", config.logLevel);
        // Preserve log order and drain on shutdown. Only profiling runs need the queue.
        std::shared_ptr<spdlog::details::thread_pool> logWorker;
        if (config.resourceProfileIntervalMs) {
            logWorker = std::make_shared<spdlog::details::thread_pool>(1024, 1);
            auto queued = std::make_shared<spdlog::async_logger>(
                logger->name(), logger->sinks().begin(), logger->sinks().end(), logWorker,
                spdlog::async_overflow_policy::block);
            queued->set_level(logger->level());
            logger = std::move(queued);
        }
        std::cout << "========================================\n        VIMP Dedicated Server\n    "
                     "          v"
                  << vimp::version << "\n========================================\n"
                  << std::flush;
        vimp::Engine engine(logger);
        engine.initialize();
        vimp::NetworkRuntime network(logger);
        vimp::AdapterSession world(vimp::make_server_adapter(worldCapacity));
        auto &adapter = world.get();
        std::optional<vimp::VehiclePositionStore> vehicleDatabase;
        if (args.has("--vehicle-db"))
            vehicleDatabase.emplace(separate_database_path(args, "--vehicle-db"), vehicleCount);
        std::unique_ptr<vimp::IServerScenario> scenario;
        if (worldMode == "demo") {
            const auto positions = vehicleDatabase ? vehicleDatabase->initial_positions()
                                                   : std::span<const std::optional<vimp::Position>>{};
            scenario = vimp::make_demo_scenario(adapter, vehicleCount, positions);
            if (!scenario)
                throw std::runtime_error("World provider did not create the demo scenario");
            if (vehicleDatabase) {
                std::size_t slot = 1;
                for (const auto &state : vehicleDatabase->initial_states()) {
                    if (!adapter.set_vehicle(scenario->vehicle_for_slot(slot++).value(), state))
                        throw std::runtime_error("Cannot restore vehicle state");
                }
            }
        }
        if (args.has("--restore-world")) {
            const auto path = separate_database_path(args, "--restore-world");
            const auto restored = vimp::restore_checkpoint(path, adapter);
            logger->info("[WORLD] Restored {} persistent entities", restored.size());
        }
        vimp::ScriptRuntime script(
            adapter, [&logger](std::string_view message) { logger->info("[SCRIPT] {}", message); });
        std::optional<vimp::ResourceDatabase> resourceDatabase;
        vimp::ResourceManager resources(
            adapter,
            [&logger](std::string_view name, std::string_view message) {
                logger->info("[RESOURCE:{}] {}", name, message);
            },
            config.resourceSettings);
        for (const auto &[name, budget] : config.resourceBudgets)
            resources.set_budget(name, budget);
        if (args.has("--resource-db")) {
            resourceDatabase.emplace(separate_database_path(args, "--resource-db"));
            resources.set_storage(*resourceDatabase);
        }
        if (args.has("--resource-adapter")) {
            [[maybe_unused]] const auto adapterName = args.get("--resource-adapter", "");
#ifdef VIMP_POSTGRES
            if (adapterName == "postgresql")
                resourceDatabase.emplace(vimp::postgres_storage());
#endif
#ifdef VIMP_MYSQL
            if (adapterName == "mysql")
                resourceDatabase.emplace(vimp::mysql_storage());
            else if (adapterName == "mariadb")
                resourceDatabase.emplace(vimp::mariadb_storage());
#endif
            if (!resourceDatabase)
                throw std::invalid_argument("Unknown or unavailable resource adapter");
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
        std::optional<vimp::BanReader> moderation;
        if (args.has("--moderation-db") || args.has("--ban-scope")) {
            const auto scope = args.get("--ban-scope", "");
            if (!tickets || !vimp::valid_resource_name(scope))
                throw std::invalid_argument("Moderation requires private access and a valid scope");
            moderation.emplace(separate_database_path(args, "--moderation-db"), scope);
        }
        vimp::Server server(network, config, logger, &adapter, {}, tickets ? &*tickets : nullptr);
        server.set_prop_handler([&adapter](vimp::EntityId actor, vimp::EntityId target, bool open) {
            return adapter.interact_prop(actor, target, open);
        });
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
        std::optional<vimp::PanelBridge> panel;
        if (args.has("--panel-control")) {
            if (supervisorLease.empty() || args.get("--panel-control", "") != "1")
                throw std::invalid_argument("Panel control requires a supervisor lease");
            panel.emplace(supervisorLease.parent_path());
        }
        std::optional<vimp::StatusFile> status;
        if (args.has("--status-file"))
            status.emplace(args.get("--status-file", ""), tickets ? tickets->epoch() : "",
                           tickets && config.host == "127.0.0.1" ? config.port : 0U);
        if (args.has("--voice-radius"))
            server.enable_voice(args.number("--voice-radius", 0, 1000));
        server.start();
        if (status)
            status->publish(0, config.maxPlayers, true);
        std::signal(SIGINT, handle_signal);
        std::signal(SIGTERM, handle_signal);
        const auto started = vimp::Clock::now();
        auto lastTick = started;
        auto keepActiveUntil = started;
        auto nextStatus = started + std::chrono::seconds(1);
        auto nextVehicleCheckpoint = started + std::chrono::seconds(1);
        const auto profileInterval = std::chrono::milliseconds(config.resourceProfileIntervalMs);
        auto nextResourceReport = started + profileInterval;
        std::optional<vimp::SupervisorLease> supervisor;
        if (!supervisorLease.empty())
            supervisor.emplace([supervisorLease] { return lease_deadline(supervisorLease); });
        bool statusFailed = false;
        std::vector<DedicatedTickSample> tickSamples;
        TickTotals lifetime;
        auto nextCheckpoint = started + std::chrono::seconds(5);
        DedicatedTickSample phaseSample{};
        std::vector<vimp::Clock::duration> statusSamples;
        std::function<void(const vimp::TickTiming &)> observeTick;
        const auto collectStatus = [&](bool measure) {
            if (auto result = status->take_result()) {
                if (measure)
                    statusSamples.push_back(result->elapsed);
                if (result->error) {
                    if (!statusFailed)
                        logger->error("[STATUS] Could not publish: {}", *result->error);
                } else if (statusFailed) {
                    logger->info("[STATUS] Recovered status file");
                }
                statusFailed = result->error.has_value();
            }
        };
        if (profileTicks) {
            tickSamples.reserve(tick_profile_capacity);
            if (status)
                statusSamples.reserve(tick_profile_capacity);
            observeTick = [&](const vimp::TickTiming &sample) {
                phaseSample.tick = sample;
                lifetime.observe(phaseSample);
                if (config.resourceProfileIntervalMs && sample.startedAt >= nextCheckpoint) {
                    nextCheckpoint = sample.startedAt + std::chrono::seconds(5);
                    logger->info("[CORE-CHECKPOINT] {}", lifetime_json(lifetime));
                }
                if (tickSamples.size() < tick_profile_capacity) {
                    tickSamples.push_back(phaseSample);
                }
            };
        }
        engine.run(
            config.tickRate,
            [&] {
                const bool measure = profileTicks;
                const auto now = vimp::Clock::now();
                adapter.expire(now);
                const auto expired = measure ? vimp::Clock::now() : vimp::Clock::time_point{};
                if (measure)
                    phaseSample.expiry = expired - now;
                if (scenario)
                    scenario->tick(now - started);
                const auto luaStarted = measure ? vimp::Clock::now() : vimp::Clock::time_point{};
                if (measure)
                    phaseSample.simulation = scenario ? luaStarted - expired : vimp::Clock::duration{};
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
                auto boundary = measure ? vimp::Clock::now() : vimp::Clock::time_point{};
                if (measure)
                    phaseSample.lua = boundary - luaStarted;
                const auto recordPhase = [&](vimp::Clock::duration &elapsed) {
                    if (measure) {
                        const auto end = vimp::Clock::now();
                        elapsed = end - boundary;
                        boundary = end;
                    }
                };
                if (moderation)
                    server.update_admission(moderation->snapshot());
                recordPhase(phaseSample.admission);
                server.poll(measure ? &phaseSample.poll : nullptr);
                if (measure)
                    boundary = vimp::Clock::now();
                if (panel)
                    panel->poll(server, resources);
                if (vehicleDatabase && now >= nextVehicleCheckpoint) {
                    nextVehicleCheckpoint = now + std::chrono::seconds(1);
                    vehicleDatabase->submit(scenario->fleet_positions(), scenario->fleet_states());
                    if (const auto error = vehicleDatabase->take_error())
                        logger->warn("[VEHICLES] Checkpoint failed: {}", *error);
                }
                recordPhase(phaseSample.maintenance);
                if (profileInterval.count() && now >= nextResourceReport) {
                    nextResourceReport = now + profileInterval;
                    for (const auto &sample : resources.resource_metrics())
                        logger->info("[LUA-PROFILE] name={} active={} ticks={} tick_wall_ns={} "
                                     "max_tick_wall_ns={} lua_heap_bytes={} lua_peak_heap_bytes={}",
                                     sample.name, sample.active, sample.ticks.count,
                                     sample.ticks.wallNanoseconds, sample.ticks.maxWallNanoseconds,
                                     sample.heap.bytes, sample.heap.peakBytes);
                }
                recordPhase(phaseSample.reporting);
                if (status) {
                    collectStatus(measure && tickSamples.size() < tick_profile_capacity);
                    if (now >= nextStatus) {
                        nextStatus = now + std::chrono::seconds(1);
                        status->submit(server.player_count(), config.maxPlayers);
                    }
                }
                recordPhase(phaseSample.status);
            },
            [&] {
                const auto now = vimp::Clock::now();
                if (supervisor && !supervisor->active(now)) {
                    logger->info("[SUPERVISOR] Lease ended, stopping the server");
                    return true;
                }
                return stopRequested.test(std::memory_order_relaxed) ||
                       (duration && now - started >= std::chrono::milliseconds(duration));
            }, observeTick, {config.idleTickRate, [&] {
                const auto now = vimp::Clock::now();
                if (server.connection_count() || server.player_count())
                    keepActiveUntil = now + std::chrono::milliseconds(250);
                return now >= keepActiveUntil;
            }});
        server.stop();
        if (status) {
            status->finish();
            collectStatus(profileTicks && engine.ticks() <= tick_profile_capacity);
        }
        if (profileTicks)
            write_tick_profile(tickSamples, statusSamples, lifetime, engine.ticks(), config.tickRate,
                               config.idleTickRate);
        const auto &stats = server.stats();
        logger->debug("[WORLD] Encoded {} fragments, queued {} fragments ({} VIMP bytes)",
                      stats.worldFragmentsEncoded, stats.worldFragmentsSent,
                      stats.worldFragmentBytes);
        logger->debug("[WORLD] Queued fragments={} compressed={} saved_bytes={}",
                      stats.worldFragmentsSent, stats.worldCompressedFragments, stats.worldFragmentSavings);
        if (config.worldBytesPerSecond)
            logger->debug("[WORLD] Reserved {} VIMP bytes and deferred {} views under the world budget",
                          stats.worldBudgetReservedBytes, stats.worldBudgetDeferred);
        if (stats.worldTransportDeferred)
            logger->debug("[WORLD] Transport deferred {} world updates", stats.worldTransportDeferred);
        if (status) {
            try {
                status->publish(0, config.maxPlayers, false);
            } catch (const std::exception &error) {
                logger->error("[STATUS] Could not publish final state: {}", error.what());
            }
        }
        if (vehicleDatabase) {
            vehicleDatabase->submit(scenario->fleet_positions(), scenario->fleet_states());
            vehicleDatabase->finish();
        }
        resources.stop();
        script.stop();
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "[FATAL] " << error.what() << '\n';
        return 1;
    }
}
// ROCLIC
