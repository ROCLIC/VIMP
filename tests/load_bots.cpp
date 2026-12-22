// ROCLIC
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <psapi.h>
#elif defined(__linux__)
#include <sys/resource.h>
#endif

#include "adapters/mock/mock_game_adapter.hpp"
#include "client/client.hpp"
#include "engine/core/cli.hpp"
#include "server/server.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <locale>
#include <memory>
#include <nlohmann/json.hpp>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {
using namespace std::chrono_literals;
using vimp::ClientState;
constexpr std::uint32_t default_bots = 500, maximum_bots = 1000;
constexpr std::size_t batch_size = 8;
constexpr auto batch_interval = 20ms;
constexpr auto zone_move_interval = 100ms;
constexpr unsigned zone_formation_moves = 24;
constexpr std::uint32_t zone_interest_radius = 6;
constexpr std::array zone_directions{vimp::MoveDirection::North, vimp::MoveDirection::East,
                                     vimp::MoveDirection::South, vimp::MoveDirection::West};

using Bots = std::vector<std::unique_ptr<vimp::Client>>;

void move_zones(const Bots &bots) {
    for (std::size_t i = 0; i < bots.size(); ++i)
        if (!bots[i]->move(zone_directions[i % zone_directions.size()]))
            throw std::runtime_error("A zone bot could not send its movement input");
}

std::size_t verify_zone_views(const Bots &bots, bool scoped) {
    std::array<std::set<vimp::EntityId>, zone_directions.size()> groups;
    std::set<vimp::EntityId> everyone;
    for (std::size_t i = 0; i < bots.size(); ++i) {
        const auto id = bots[i]->player_entity();
        if (!id || !everyone.insert(*id).second)
            throw std::runtime_error("A zone bot has no distinct player entity");
        groups[i % groups.size()].insert(*id);
    }
    const auto visible = scoped ? groups.front().size() : bots.size();
    for (std::size_t i = 0; i < bots.size(); ++i) {
        const auto &snapshot = bots[i]->latest_snapshot();
        const auto &expected = scoped ? groups[i % groups.size()] : everyone;
        if (!snapshot || !std::ranges::equal(snapshot->entities, expected, {},
                                             &vimp::protocol::EntityPosition::id))
            throw std::runtime_error("A zone bot received the wrong visible entities");
    }
    return visible;
}

double milliseconds(vimp::Clock::duration elapsed) {
    return std::chrono::duration<double, std::milli>(elapsed).count();
}

struct ProcessUsage {
    std::optional<double> cpuMs;
    std::optional<std::uint64_t> peakResidentBytes;
};

ProcessUsage process_usage() {
    ProcessUsage usage;
#if defined(_WIN32)
    const auto process = GetCurrentProcess();
    FILETIME started{}, exited{}, kernel{}, user{};
    if (GetProcessTimes(process, &started, &exited, &kernel, &user)) {
        const auto time = [](FILETIME value) {
            return (static_cast<std::uint64_t>(value.dwHighDateTime) << 32) | value.dwLowDateTime;
        };
        usage.cpuMs = static_cast<double>(time(kernel) + time(user)) / 10000.0;
    }
    PROCESS_MEMORY_COUNTERS memory{};
    if (K32GetProcessMemoryInfo(process, &memory, sizeof(memory)))
        usage.peakResidentBytes = memory.PeakWorkingSetSize;
#elif defined(__linux__)
    rusage counters{};
    if (getrusage(RUSAGE_SELF, &counters) == 0) {
        const auto time = [](const timeval &value) {
            return static_cast<double>(value.tv_sec) * 1000.0 +
                   static_cast<double>(value.tv_usec) / 1000.0;
        };
        usage.cpuMs = time(counters.ru_utime) + time(counters.ru_stime);
        if (counters.ru_maxrss >= 0)
            usage.peakResidentBytes = static_cast<std::uint64_t>(counters.ru_maxrss) * 1024;
    }
#endif
    return usage;
}

struct Distribution {
    std::size_t count = 0;
    double median = 0, p95 = 0, p99 = 0, max = 0;
};

Distribution distribution(std::vector<double> &samples) {
    if (samples.empty())
        throw std::runtime_error("No benchmark samples");
    std::ranges::sort(samples);
    const auto count = samples.size();
    return {count, (samples[(count - 1) / 2] + samples[count / 2]) / 2,
            samples[(95 * count + 99) / 100 - 1], samples[(99 * count + 99) / 100 - 1],
            samples.back()};
}

void json_distribution(const Distribution &sample) {
    std::cout << "{\"samples\":" << sample.count << ",\"median\":" << sample.median
              << ",\"p95\":" << sample.p95 << ",\"p99\":" << sample.p99 << ",\"max\":" << sample.max
              << '}';
}

template <typename T> void json_optional(const std::optional<T> &value) {
    if (value)
        std::cout << *value;
    else
        std::cout << "null";
}

std::unique_ptr<vimp::Server> listen(vimp::NetworkRuntime &network, vimp::ServerConfig &config,
                                     const std::shared_ptr<spdlog::logger> &logger,
                                     vimp::IGameAdapter *world) {
    for (std::uint16_t port = 44120; port < 44152; ++port) {
        config.port = port;
        auto server = std::make_unique<vimp::Server>(network, config, logger, world);
        try {
            server->start();
            return server;
        } catch (const std::runtime_error &) {
            // The benchmark uses its own listener and never contacts an existing server.
        }
    }
    throw std::runtime_error("No loopback benchmark port available");
}

// ROCLIC
void run(std::size_t count, std::chrono::milliseconds hold, bool pacedDisconnect, bool json,
         std::optional<std::uint32_t> zoneRadius, std::optional<std::uint16_t> dedicatedPort) {
    auto logger = vimp::make_logger("load-bots", "off");
    vimp::NetworkRuntime network(logger);
    vimp::ServerConfig config;
    config.host = "127.0.0.1";
    config.maxPlayers = static_cast<std::uint32_t>(count);
    config.interestRadius = zoneRadius.value_or(0);
    std::optional<vimp::MockGameAdapter> world;
    if (zoneRadius) {
        world.emplace(false, count);
        world->initialize();
    }
    std::unique_ptr<vimp::Server> server;
    if (dedicatedPort)
        config.port = *dedicatedPort;
    else
        server = listen(network, config, logger, world ? &*world : nullptr);
    Bots bots;
    bots.reserve(count);
    const auto all_in_state = [&bots](ClientState state) {
        return std::ranges::all_of(bots, [state](const auto &bot) { return bot->state() == state; });
    };

    namespace p = vimp::protocol;
    const auto capabilities = zoneRadius ? p::observation_capabilities | p::player_movement_capability
                                         : p::base_capabilities;
    const vimp::ConnectOptions connection{capabilities, capabilities};
    bool disconnectPhase = false;
    double closeSubmitMs = 0, closeLongestPollMs = 0;
    const auto pump = [&] {
        double serverPollMs = 0;
        if (server) {
            const auto pollStarted = vimp::Clock::now();
            server->poll();
            serverPollMs = milliseconds(vimp::Clock::now() - pollStarted);
            if (disconnectPhase)
                closeLongestPollMs = std::max(closeLongestPollMs, serverPollMs);
        }
        for (const auto &bot : bots) {
            bot->poll();
            if (bot->state() == ClientState::Failed) {
                const auto closed = std::ranges::count_if(bots, [](const auto &client) {
                    return client->state() == ClientState::Closed;
                });
                auto detail = "Benchmark client session " + std::to_string(bot->session()) +
                              " failed: " + bot->error() + "; clients closed " +
                              std::to_string(closed) + "; submit ms " + std::to_string(closeSubmitMs);
                if (server)
                    detail += "; disconnect requests accepted " +
                              std::to_string(server->stats().disconnectRequests) +
                              "; sessions still active on server " +
                              std::to_string(server->player_count()) + "; longest server poll ms " +
                              std::to_string(closeLongestPollMs);
                throw std::runtime_error(detail);
            }
        }
        std::this_thread::sleep_for(4ms);
        return serverPollMs;
    };
    const auto connectStarted = vimp::Clock::now();
    auto nextBatch = connectStarted;
    const auto deadline = nextBatch + 15s;
    while (vimp::Clock::now() < deadline) {
        if (vimp::Clock::now() >= nextBatch && bots.size() < count) {
            const auto pending = std::min(count - bots.size(), batch_size);
            for (std::size_t i = 0; i < pending; ++i) {
                auto bot = std::make_unique<vimp::Client>(network, logger);
                bot->connect(config.host, config.port, "Bot" + std::to_string(bots.size() + 1),
                             connection);
                bots.push_back(std::move(bot));
            }
            nextBatch = vimp::Clock::now() + batch_interval;
        }
        pump();
        if (bots.size() == count && (!server || server->player_count() == count) &&
            all_in_state(ClientState::Active))
            break;
    }
    std::set<std::uint64_t> sessions;
    for (const auto &bot : bots) {
        if (bot->state() == ClientState::Active)
            sessions.insert(bot->session());
    }
    if (sessions.size() != count || (server && server->player_count() != count))
        throw std::runtime_error("Only " + std::to_string(sessions.size()) + " bots connected");

    const auto connectElapsedMs = milliseconds(vimp::Clock::now() - connectStarted);
    if (zoneRadius) {
        const auto ready = vimp::Clock::now() + 2s;
        while (std::ranges::any_of(bots, [](const auto &bot) { return !bot->prediction(); })) {
            if (vimp::Clock::now() >= ready)
                throw std::runtime_error("A zone bot never received its assigned player entity");
            pump();
        }
        for (unsigned i = 0; i < zone_formation_moves; ++i) {
            move_zones(bots);
            const auto nextStep = vimp::Clock::now() + zone_move_interval;
            while (vimp::Clock::now() < nextStep)
                pump();
        }
        const auto formed = vimp::Clock::now() + 300ms;
        while (vimp::Clock::now() < formed)
            pump();
        verify_zone_views(bots, *zoneRadius != 0);
    }

    std::vector<std::uint64_t> pongsBeforeHold;
    pongsBeforeHold.reserve(count);
    for (const auto &bot : bots)
        pongsBeforeHold.push_back(bot->pong_count());
    const auto serverBeforeHold = server ? server->stats() : vimp::ServerStats{};
    const auto usageBeforeHold = process_usage();
    const auto holdStarted = vimp::Clock::now();
    const auto holdUntil = holdStarted + hold;
    std::vector<double> serverPolls;
    auto history = nlohmann::json::array();
    auto sampleAt = holdStarted + 1s;
    const auto sample = [&] {
        const auto usage = process_usage();
        const auto elapsed = milliseconds(vimp::Clock::now() - holdStarted);
        std::uint64_t pongs = 0, acknowledged = 0;
        double rttSum = 0;
        std::size_t reporting = 0;
        for (std::size_t i = 0; i < bots.size(); ++i) {
            const auto &bot = bots[i];
            pongs += bot->pong_count() - pongsBeforeHold[i];
            if (bot->prediction())
                acknowledged += bot->prediction()->acknowledged();
            if (const auto lag = bot->rtt_ms()) {
                ++reporting;
                rttSum += *lag;
            }
        }
        nlohmann::json row{{"ms", elapsed}, {"clients", count}, {"pongs", pongs},
                           {"acknowledged", acknowledged}, {"rtt_clients", reporting}};
        if (reporting)
            row["latest_mean_ms"] = rttSum / static_cast<double>(reporting);
        if (usage.cpuMs && usageBeforeHold.cpuMs)
            row["cpu_ms"] = *usage.cpuMs - *usageBeforeHold.cpuMs;
        if (usage.peakResidentBytes)
            row["peak_rss_bytes"] = *usage.peakResidentBytes;
        history.push_back(std::move(row));
    };
    auto nextMove = holdStarted;
    while (vimp::Clock::now() < holdUntil) {
        if (json && vimp::Clock::now() >= sampleAt) {
            sample();
            sampleAt += 1s;
        }
        if (zoneRadius && vimp::Clock::now() >= nextMove) {
            move_zones(bots);
            nextMove = vimp::Clock::now() + zone_move_interval;
        }
        const auto pollMs = pump();
        if (server)
            serverPolls.push_back(pollMs);
        if (!all_in_state(ClientState::Active) || (server && server->player_count() != count))
            throw std::runtime_error("A bot disconnected during the hold period");
    }
    const auto holdElapsedMs = milliseconds(vimp::Clock::now() - holdStarted);
    if (json)
        sample();
    const auto usageAfterHold = process_usage();
    const auto serverAfterHold = server ? server->stats() : vimp::ServerStats{};
    const auto serverPongs = serverAfterHold.pongs - serverBeforeHold.pongs;
    const auto receivedMessages = serverAfterHold.receivedMessages - serverBeforeHold.receivedMessages;
    const auto receiveCalls = serverAfterHold.receiveCalls - serverBeforeHold.receiveCalls;
    std::size_t visibleEntities = 0;
    std::uint64_t worldBytes = 0, worldFragments = 0, encodedFragments = 0, minAcknowledged = 0;
    if (zoneRadius) {
        visibleEntities = verify_zone_views(bots, *zoneRadius != 0);
        worldBytes = serverAfterHold.worldFragmentBytes - serverBeforeHold.worldFragmentBytes;
        worldFragments = serverAfterHold.worldFragmentsSent - serverBeforeHold.worldFragmentsSent;
        encodedFragments = serverAfterHold.worldFragmentsEncoded - serverBeforeHold.worldFragmentsEncoded;
        const auto leastActive = std::ranges::min_element(bots, {}, [](const auto &bot) {
            return bot->prediction()->acknowledged();
        });
        minAcknowledged = (*leastActive)->prediction()->acknowledged();
        if (minAcknowledged <= zone_formation_moves || worldFragments == 0)
            throw std::runtime_error("The zone hold did not replicate movement for every bot");
    }
    std::vector<double> rtt;
    rtt.reserve(count);
    std::uint64_t clientPongs = 0;
    for (std::size_t i = 0; i < bots.size(); ++i) {
        const auto &bot = bots[i];
        if (!bot->rtt_ms() || bot->state() != ClientState::Active ||
            bot->pong_count() == pongsBeforeHold[i])
            throw std::runtime_error("A connected bot did not report RTT during the hold period");
        clientPongs += bot->pong_count() - pongsBeforeHold[i];
        rtt.push_back(*bot->rtt_ms());
    }
    if (server && serverPongs == 0)
        throw std::runtime_error(
            "The server did not receive heartbeat responses during the hold period");
    const auto disconnectStarted = vimp::Clock::now();
    disconnectPhase = true;
    auto nextCloseBatch = disconnectStarted;
    std::size_t closing = 0;
    const auto closeDeadline = disconnectStarted + 8s;
    while (vimp::Clock::now() < closeDeadline) {
        if (closing < count && vimp::Clock::now() >= nextCloseBatch) {
            const auto remaining = count - closing;
            const auto pending = pacedDisconnect ? std::min(batch_size, remaining) : remaining;
            const auto submitStarted = vimp::Clock::now();
            for (std::size_t i = 0; i < pending; ++i)
                bots[closing++]->disconnect();
            nextCloseBatch = vimp::Clock::now() + batch_interval;
            closeSubmitMs += milliseconds(vimp::Clock::now() - submitStarted);
        }
        pump();
        if ((!server || server->player_count() == 0) && all_in_state(ClientState::Closed))
            break;
    }
    if (!all_in_state(ClientState::Closed) ||
        (server && (server->stats().disconnectRequests != count || server->player_count() != 0)))
        throw std::runtime_error("Some bots did not complete graceful disconnect");

    const auto disconnectElapsedMs = milliseconds(vimp::Clock::now() - disconnectStarted);
    const auto rttStats = distribution(rtt);
    const auto pollStats = server ? distribution(serverPolls) : Distribution{};
    const auto pollsPerSecond = static_cast<double>(pollStats.count) * 1000.0 / holdElapsedMs;
    std::optional<double> cpuMs;
    if (usageAfterHold.cpuMs && usageBeforeHold.cpuMs)
        cpuMs = *usageAfterHold.cpuMs - *usageBeforeHold.cpuMs;
    if (json) {
        const char *benchmark = "loopback_sessions";
        if (dedicatedPort)
            benchmark = "loopback_dedicated";
        else if (zoneRadius)
            benchmark = "loopback_zones";
        std::cout.imbue(std::locale::classic());
        std::cout << std::fixed << std::setprecision(3)
                  << "{\"benchmark\":\"" << benchmark
                  << "\",\"bots\":" << count
                  << ",\"hold_requested_ms\":" << hold.count()
                  << ",\"hold_elapsed_ms\":" << holdElapsedMs
                  << ",\"connect_elapsed_ms\":" << connectElapsedMs
                  << ",\"disconnect_elapsed_ms\":" << disconnectElapsedMs
                  << ",\"disconnect_submit_ms\":" << closeSubmitMs
                  << ",\"disconnect_pattern\":\"" << (pacedDisconnect ? "paced" : "burst")
                  << "\",\"graceful_disconnects\":" << count
                  << ",\"client_pongs\":" << clientPongs << ",\"rtt_ms\":";
        json_distribution(rttStats);
        std::cout << ",\"series\":" << history.dump();
        if (server) {
            std::cout << ",\"disconnect_server_poll_max_ms\":" << closeLongestPollMs
                      << ",\"server_pongs\":" << serverPongs
                      << ",\"server_received_messages\":" << receivedMessages
                      << ",\"server_receive_calls\":" << receiveCalls
                      << ",\"server_poll_ms\":";
            json_distribution(pollStats);
            std::cout << ",\"server_polls_per_second\":" << pollsPerSecond;
        }
        std::cout << ",\"process_cpu_ms\":";
        json_optional(cpuMs);
        std::cout << ",\"process_peak_resident_bytes\":";
        json_optional(usageAfterHold.peakResidentBytes);
        if (zoneRadius)
            std::cout << ",\"interest_radius\":" << *zoneRadius
                      << ",\"visible_entities_per_bot\":" << visibleEntities
                      << ",\"world_fragments_encoded\":" << encodedFragments
                      << ",\"world_fragments_sent\":" << worldFragments
                      << ",\"world_fragment_bytes\":" << worldBytes
                      << ",\"min_acknowledged_move_sequence\":" << minAcknowledged;
        std::cout << "}\n";
        return;
    }
    std::cout << count << " concurrent loopback bots for " << hold.count()
              << " ms, all disconnected cleanly. RTT median " << rttStats.median << " ms, p95 "
              << rttStats.p95 << " ms. Session and heartbeat benchmark.\n"
              << "RTT p99 " << rttStats.p99 << " ms. Hold elapsed " << holdElapsedMs << " ms.\n";
    if (server)
        std::cout << "Server poll p99 " << pollStats.p99 << " ms across " << pollStats.count
                  << " polls (" << pollsPerSecond << " polls/s).\nServer received " << receivedMessages
                  << " messages in " << receiveCalls << " transport calls during the hold period.\n";
    if (zoneRadius)
        std::cout << "Four moving zones, " << visibleEntities << " entities per observer, "
                  << worldFragments << " fragments and " << worldBytes << " fragment bytes.\n";
}
} // namespace

int main(int argc, char **argv) {
    try {
        vimp::Arguments arguments(argc, argv, {"--bots", "--hold-ms", "--disconnect", "--format",
                                              "--zones-radius", "--dedicated-port"});
        if (arguments.has("--help")) {
            std::cout << "vimp-load-bots [--bots 1..1000] [--hold-ms 2000..600000]\n"
                         "               [--disconnect burst|paced] [--format text|json]\n"
                         "               [--zones-radius 0|6 | --dedicated-port 1..65535]\n";
            return 0;
        }
        if (arguments.has("--version")) {
            std::cout << "VIMP " << vimp::version << '\n';
            return 0;
        }
        const auto count = arguments.number("--bots", default_bots, maximum_bots);
        const auto hold = arguments.number("--hold-ms", 3000, 600000);
        const auto disconnect =
            arguments.get("--disconnect", count > default_bots ? "paced" : "burst");
        const auto format = arguments.get("--format", "text");
        if (count == 0 || hold < 2000)
            throw std::invalid_argument("Expected 1..1000 bots and at least 2000 ms of hold time");
        if (disconnect != "burst" && disconnect != "paced")
            throw std::invalid_argument("Expected --disconnect burst or --disconnect paced");
        if (format != "text" && format != "json")
            throw std::invalid_argument("Expected --format text or --format json");
        std::optional<std::uint16_t> dedicatedPort;
        if (arguments.has("--dedicated-port")) {
            const auto port = arguments.number("--dedicated-port", 0, 65535);
            if (!port || arguments.has("--zones-radius"))
                throw std::invalid_argument("Dedicated sessions require a nonzero loopback port and no zones");
            dedicatedPort = static_cast<std::uint16_t>(port);
        }
        std::optional<std::uint32_t> zoneRadius;
        if (arguments.has("--zones-radius")) {
            zoneRadius = arguments.number("--zones-radius", 0, zone_interest_radius);
            if (*zoneRadius != 0 && *zoneRadius != zone_interest_radius)
                throw std::invalid_argument("Expected --zones-radius 0 or 6");
            const auto max = *zoneRadius ? zone_directions.size() * vimp::protocol::max_world_entities
                                        : vimp::protocol::max_world_entities;
            if (count % zone_directions.size() != 0 || count > max)
                throw std::invalid_argument("Zones require a multiple of four bots, up to 64 with "
                                            "radius 0 or 256 with radius 6");
        }
        run(count, std::chrono::milliseconds(hold), disconnect == "paced", format == "json",
            zoneRadius, dedicatedPort);
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "[LOAD] " << error.what() << '\n';
        return 1;
    }
}
// ROCLIC
