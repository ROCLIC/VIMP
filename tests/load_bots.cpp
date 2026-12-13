// ROCLIC
#include "client/client.hpp"
#include "engine/core/cli.hpp"
#include "server/server.hpp"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {
using namespace std::chrono_literals;
using vimp::ClientState;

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
void run(std::size_t count, std::chrono::milliseconds hold) {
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
        server->poll();
        for (const auto &bot : bots) {
            bot->poll();
            if (bot->state() == ClientState::Failed)
                throw std::runtime_error("Benchmark client failed: " + bot->error());
        }
        std::this_thread::sleep_for(4ms);
    };
    auto nextBatch = vimp::Clock::now();
    const auto deadline = nextBatch + 15s;
    while (vimp::Clock::now() < deadline) {
        if (vimp::Clock::now() >= nextBatch && bots.size() < count) {
            const auto pending = std::min(count - bots.size(), std::size_t{8});
            for (std::size_t i = 0; i < pending; ++i) {
                auto bot = std::make_unique<vimp::Client>(network, logger);
                bot->connect(config.host, config.port, "Bot" + std::to_string(bots.size() + 1),
                             connection);
                bots.push_back(std::move(bot));
            }
            nextBatch = vimp::Clock::now() + 20ms;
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

    const auto holdUntil = vimp::Clock::now() + hold;
    while (vimp::Clock::now() < holdUntil) {
        pump();
        if (server->player_count() != count)
            throw std::runtime_error("A bot disconnected during the hold period");
    }
    std::vector<double> rtt;
    rtt.reserve(count);
    for (const auto &bot : bots) {
        if (!bot->rtt_ms() || bot->state() != ClientState::Active)
            throw std::runtime_error("A connected bot did not report RTT");
        rtt.push_back(*bot->rtt_ms());
        bot->disconnect();
    }
    const auto closeDeadline = vimp::Clock::now() + 8s;
    while (vimp::Clock::now() < closeDeadline) {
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

    std::ranges::sort(rtt);
    const auto median = (rtt[(count - 1) / 2] + rtt[count / 2]) / 2;
    const auto p95 = rtt[(95 * count + 99) / 100 - 1];
    std::cout << count << " concurrent loopback bots for " << hold.count()
              << " ms, all disconnected cleanly. RTT median " << median << " ms, p95 " << p95
              << " ms. Session and heartbeat benchmark.\n";
}
} // namespace

int main(int argc, char **argv) {
    try {
        vimp::Arguments arguments(argc, argv, {"--bots", "--hold-ms"});
        if (arguments.has("--help")) {
            std::cout << "vimp-load-bots [--bots 1..500] [--hold-ms 2000..30000]\n";
            return 0;
        }
        if (arguments.has("--version")) {
            std::cout << "VIMP " << vimp::version << '\n';
            return 0;
        }
        const auto count = arguments.number("--bots", 500, 500);
        const auto hold = arguments.number("--hold-ms", 3000, 30000);
        if (count == 0 || hold < 2000)
            throw std::invalid_argument("Expected 1..500 bots and at least 2000 ms of hold time");
        run(count, std::chrono::milliseconds(hold));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "[LOAD] " << error.what() << '\n';
        return 1;
    }
}
// ROCLIC
