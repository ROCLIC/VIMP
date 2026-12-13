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

#include "client/client.hpp"
#include "engine/core/cli.hpp"
#include "server/server.hpp"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <locale>
#include <memory>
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
                                     const std::shared_ptr<spdlog::logger> &logger) {
    for (std::uint16_t port = 44120; port < 44152; ++port) {
        config.port = port;
        auto server = std::make_unique<vimp::Server>(network, config, logger);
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
void run(std::size_t count, std::chrono::milliseconds hold, bool pacedDisconnect, bool json) {
    auto logger = vimp::make_logger("load-bots", "off");
    vimp::NetworkRuntime network(logger);
    vimp::ServerConfig config;
    config.host = "127.0.0.1";
    config.maxPlayers = static_cast<std::uint32_t>(count);
    auto server = listen(network, config, logger);
    std::vector<std::unique_ptr<vimp::Client>> bots;
    bots.reserve(count);

    const vimp::ConnectOptions connection{vimp::protocol::base_capabilities,
                                          vimp::protocol::base_capabilities};
    const auto pump = [&] {
        const auto pollStarted = vimp::Clock::now();
        server->poll();
        const auto serverPollMs = milliseconds(vimp::Clock::now() - pollStarted);
        for (const auto &bot : bots) {
            bot->poll();
            if (bot->state() == ClientState::Failed)
                throw std::runtime_error("Benchmark client failed: " + bot->error());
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
        if (bots.size() == count && server->player_count() == count &&
            std::ranges::all_of(
                bots, [](const auto &bot) { return bot->state() == ClientState::Active; }))
            break;
    }
    std::set<std::uint64_t> sessions;
    for (const auto &bot : bots) {
        if (bot->state() == ClientState::Active)
            sessions.insert(bot->session());
    }
    if (sessions.size() != count || server->player_count() != count)
        throw std::runtime_error("Only " + std::to_string(sessions.size()) + " bots connected");

    std::vector<std::uint64_t> pongsBeforeHold;
    pongsBeforeHold.reserve(count);
    for (const auto &bot : bots)
        pongsBeforeHold.push_back(bot->pong_count());
    const auto serverBeforeHold = server->stats();
    const auto usageBeforeHold = process_usage();
    const auto holdStarted = vimp::Clock::now();
    const auto holdUntil = holdStarted + hold;
    std::vector<double> serverPolls;
    while (vimp::Clock::now() < holdUntil) {
        serverPolls.push_back(pump());
        if (server->player_count() != count)
            throw std::runtime_error("A bot disconnected during the hold period");
    }
    const auto holdElapsedMs = milliseconds(vimp::Clock::now() - holdStarted);
    const auto usageAfterHold = process_usage();
    const auto serverPongs = server->stats().pongs - serverBeforeHold.pongs;
    const auto receivedMessages =
        server->stats().receivedMessages - serverBeforeHold.receivedMessages;
    const auto receiveCalls = server->stats().receiveCalls - serverBeforeHold.receiveCalls;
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
    if (serverPongs == 0)
        throw std::runtime_error(
            "The server did not receive heartbeat responses during the hold period");
    const auto disconnectStarted = vimp::Clock::now();
    auto nextCloseBatch = disconnectStarted;
    std::size_t closing = 0;
    const auto closeDeadline = disconnectStarted + 8s;
    while (vimp::Clock::now() < closeDeadline) {
        if (closing < count && vimp::Clock::now() >= nextCloseBatch) {
            const auto remaining = count - closing;
            const auto pending = pacedDisconnect ? std::min(batch_size, remaining) : remaining;
            for (std::size_t i = 0; i < pending; ++i)
                bots[closing++]->disconnect();
            nextCloseBatch = vimp::Clock::now() + batch_interval;
        }
        pump();
        if (server->player_count() == 0 && std::ranges::all_of(bots, [](const auto &bot) {
                return bot->state() == ClientState::Closed;
            }))
            break;
    }
    if (server->stats().disconnectRequests != count || server->player_count() != 0 ||
        !std::ranges::all_of(bots,
                             [](const auto &bot) { return bot->state() == ClientState::Closed; }))
        throw std::runtime_error("Some bots did not complete graceful disconnect");

    const auto disconnectElapsedMs = milliseconds(vimp::Clock::now() - disconnectStarted);
    const auto rttStats = distribution(rtt);
    const auto pollStats = distribution(serverPolls);
    const auto pollsPerSecond = static_cast<double>(pollStats.count) * 1000.0 / holdElapsedMs;
    std::optional<double> cpuMs;
    if (usageAfterHold.cpuMs && usageBeforeHold.cpuMs)
        cpuMs = *usageAfterHold.cpuMs - *usageBeforeHold.cpuMs;
    if (json) {
        std::cout.imbue(std::locale::classic());
        std::cout << std::fixed << std::setprecision(3)
                  << "{\"benchmark\":\"loopback_sessions\",\"bots\":" << count
                  << ",\"hold_requested_ms\":" << hold.count()
                  << ",\"hold_elapsed_ms\":" << holdElapsedMs
                  << ",\"connect_elapsed_ms\":" << milliseconds(holdStarted - connectStarted)
                  << ",\"disconnect_elapsed_ms\":" << disconnectElapsedMs
                  << ",\"disconnect_pattern\":\"" << (pacedDisconnect ? "paced" : "burst")
                  << "\",\"graceful_disconnects\":" << server->stats().disconnectRequests
                  << ",\"client_pongs\":" << clientPongs << ",\"server_pongs\":" << serverPongs
                  << ",\"server_received_messages\":" << receivedMessages
                  << ",\"server_receive_calls\":" << receiveCalls << ",\"rtt_ms\":";
        json_distribution(rttStats);
        std::cout << ",\"server_poll_ms\":";
        json_distribution(pollStats);
        std::cout << ",\"server_polls_per_second\":" << pollsPerSecond << ",\"process_cpu_ms\":";
        json_optional(cpuMs);
        std::cout << ",\"process_peak_resident_bytes\":";
        json_optional(usageAfterHold.peakResidentBytes);
        std::cout << "}\n";
        return;
    }
    std::cout << count << " concurrent loopback bots for " << hold.count()
              << " ms, all disconnected cleanly. RTT median " << rttStats.median << " ms, p95 "
              << rttStats.p95 << " ms. Session and heartbeat benchmark.\n"
              << "RTT p99 " << rttStats.p99 << " ms. Server poll p99 " << pollStats.p99
              << " ms across " << pollStats.count << " polls (" << pollsPerSecond
              << " polls/s). Hold elapsed " << holdElapsedMs << " ms.\n"
              << "Server received " << receivedMessages << " messages in " << receiveCalls
              << " transport calls during the hold period.\n";
}
} // namespace

int main(int argc, char **argv) {
    try {
        vimp::Arguments arguments(argc, argv, {"--bots", "--hold-ms", "--disconnect", "--format"});
        if (arguments.has("--help")) {
            std::cout << "vimp-load-bots [--bots 1..1000] [--hold-ms 2000..30000]\n"
                         "               [--disconnect burst|paced] [--format text|json]\n";
            return 0;
        }
        if (arguments.has("--version")) {
            std::cout << "VIMP " << vimp::version << '\n';
            return 0;
        }
        const auto count = arguments.number("--bots", default_bots, maximum_bots);
        const auto hold = arguments.number("--hold-ms", 3000, 30000);
        const auto disconnect =
            arguments.get("--disconnect", count > default_bots ? "paced" : "burst");
        const auto format = arguments.get("--format", "text");
        if (count == 0 || hold < 2000)
            throw std::invalid_argument("Expected 1..1000 bots and at least 2000 ms of hold time");
        if (disconnect != "burst" && disconnect != "paced")
            throw std::invalid_argument("Expected --disconnect burst or --disconnect paced");
        if (format != "text" && format != "json")
            throw std::invalid_argument("Expected --format text or --format json");
        run(count, std::chrono::milliseconds(hold), disconnect == "paced", format == "json");
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "[LOAD] " << error.what() << '\n';
        return 1;
    }
}
// ROCLIC
