// ROCLIC
#include "adapters/mock/mock_game_adapter.hpp"
#include "client/client.hpp"
#include "engine/resources/resource_manager.hpp"
#include "engine/synchronization/positions.hpp"
#include "server/server.hpp"
#include <array>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <thread>

namespace {
using namespace std::chrono_literals;
using namespace vimp;
using Json = nlohmann::json;

Json run(std::string_view plan, const std::filesystem::path &root) {
    const auto request = Json::parse(plan);
    const auto &steps = request.at("steps");
    if (!steps.is_array() || steps.empty() || steps.size() > 128)
        throw std::invalid_argument("Expected 1..128 steps");
    auto log = make_logger("scenario", "off");
    NetworkRuntime network(log);
    MockGameAdapter world(false, 24);
    world.initialize();
    const auto car = world.spawn_entity({}, EntityKind::Vehicle).value();
    bool delayFault = false;
    ResourceManager scripts(world);
    if (request.value("delay_fault", false)) {
        scripts.set_line_probe("fault", [&](lua_State *, lua_Debug *) {
            if (delayFault) {
                delayFault = false;
                std::this_thread::sleep_for(8ms);
            }
        });
    }
    scripts.enable_tick_profiling();
    scripts.start(root);
    delayFault = request.value("delay_fault", false);
    ServerConfig config;
    config.snapshotRateHz = 20;
    config.maxPlayers = 3;
    std::unique_ptr<Server> server;
    for (std::uint16_t port = 45100; port < 45132; ++port) {
        config.port = port;
        server = std::make_unique<Server>(network, config, log, &world, car);
        try {
            server->start();
            break;
        } catch (const std::runtime_error &) {
            server.reset();
        }
    }
    if (!server)
        throw std::runtime_error("No free scenario port");
    std::array<std::unique_ptr<Client>, 3> bots{};
    const auto pump = [&] {
        server->poll();
        for (const auto &bot : bots) {
            if (!bot)
                continue;
            bot->poll();
            if (bot->state() == ClientState::Failed)
                throw std::runtime_error(bot->error());
        }
        std::this_thread::sleep_for(1ms);
    };
    const auto until = [&](auto ready, const char *problem) {
        const auto end = Clock::now() + 5s;
        while (!ready()) {
            if (Clock::now() >= end)
                throw std::runtime_error(problem);
            pump();
        }
    };
    constexpr auto flags = protocol::observation_capabilities |
                           protocol::player_movement_capability | protocol::vehicle_seating_capability;
    const auto join = [&](std::size_t index) {
        auto &bot = bots.at(index);
        bot = std::make_unique<Client>(network, log);
        bot->connect(config.host, config.port, "Pilot" + std::to_string(index), {flags, flags});
        until([&] { return bot->player_entity() && bot->prediction(); }, "Missing player");
    };
    for (std::size_t i = 0; i < bots.size(); ++i)
        join(i);
    using Action = protocol::VehicleActionKind;
    if (!bots[0]->request_vehicle(Action::EnterDriver, car))
        throw std::runtime_error("Driver request failed");
    until([&] { return bots[0]->vehicle() == car; }, "Missing driver");
    if (!bots[1]->request_vehicle(Action::EnterPassenger, car))
        throw std::runtime_error("Passenger request failed");
    until([&] { return bots[1]->vehicle() == car; }, "Missing passenger");

    Json frames = Json::array();
    Json replicas = Json::array();
    Json issues = Json::array();
    Json times = Json::array();
    std::array<std::uint64_t, 3> moves{}, pings{};
    auto marker = world.spawn_entity({0, 0, 2}).value();
    auto expected = quantize_position(*world.position(car)).value();
    const auto start = Clock::now();
    std::int64_t virtualMs = 0;
    // ROCLIC
    for (const auto &step : steps) {
        const auto delay = step.at("delay_ms").get<int>();
        if (!step.at("delay_ms").is_number_integer() || delay < 100 || delay > 1000)
            throw std::invalid_argument("Expected delay in 100..1000 ms");
        const auto next = Clock::now() + std::chrono::milliseconds(delay);
        while (Clock::now() < next)
            pump();
        virtualMs += delay;
        times.push_back(std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start).count());
        const auto &inputs = step.at("actions");
        if (!inputs.is_array() || inputs.size() != bots.size())
            throw std::invalid_argument("Expected three actions");
        for (std::size_t i = 0; i < bots.size(); ++i) {
            auto &bot = bots[i];
            const auto action = inputs[i].get<std::string>();
            if (action == "idle")
                continue;
            if (action == "ping") {
                if (!bot->ping())
                    throw std::runtime_error("Ping failed");
                ++pings[i];
                continue;
            }
            constexpr std::string_view keys = "NESW";
            if (action.size() != 1 || keys.find(action) == keys.npos || i == 1)
                throw std::invalid_argument("Invalid actor movement");
            const auto direction = static_cast<MoveDirection>(keys.find(action) + 1);
            if (!bot->move(direction))
                throw std::runtime_error("Move failed");
            if (i == 0)
                expected = advance_position(expected, direction, MoveMode::Drive);
            ++moves[i];
        }
        if (frames.size() + 1 == steps.size()) {
            if (!world.despawn_entity(marker))
                throw std::runtime_error("Cannot retire marker");
        } else if (!world.update_entity(marker, {static_cast<double>(frames.size() + 1), 0, 2}))
            throw std::runtime_error("Cannot move marker");
        // The scheduler may defer orbit when fault exhausts the current slice.
        // Drain pending work before capturing the frame without advancing virtual time again.
        const auto resourceDeadline = Clock::now() + 5s;
        double elapsed = delay / 1000.0;
        for (;;) {
            for (const auto &error : scripts.tick(elapsed))
                issues.push_back({{"step", frames.size()}, {"resource", error.name}, {"reason", error.reason}});
            bool pending = false;
            for (const auto &resource : scripts.resource_metrics())
                if (resource.active && resource.ticks.count <= frames.size())
                    pending = true;
            if (!pending)
                break;
            if (Clock::now() >= resourceDeadline)
                throw std::runtime_error("Scenario resource slice did not complete");
            elapsed = 0.0;
        }
        until([&] {
            for (std::size_t i = 0; i < bots.size(); ++i)
                if (moves[i] && (!bots[i]->prediction() || bots[i]->prediction()->acknowledged() < moves[i]))
                    return false;
            return true;
        }, "Input not acknowledged");
        const auto entities = world.entities();
        const auto truth = capture_positions(entities).value();
        const auto positions = [](const auto &items) {
            Json result = Json::array();
            for (const auto &item : items)
                result.push_back({{"id", item.id}, {"mm", {item.xMm, item.yMm, item.zMm}}});
            return result;
        };
        const auto deadline = Clock::now() + 5s;
        while (true) {
            std::size_t i = 0;
            for (; i < bots.size(); ++i) {
                const auto &observed = bots[i]->latest_snapshot();
                if (observed && observed->entities == truth)
                    continue;
                if (Clock::now() >= deadline) {
                    Json error{{"time_ms", virtualMs}, {"observer", i}, {"expected", positions(truth)},
                               {"observed", observed ? positions(observed->entities) : Json::array()}};
                    throw std::runtime_error("Replica differs from authoritative world " + error.dump());
                }
                break;
            }
            if (i == bots.size())
                break;
            pump();
        }
        Json views = Json::array();
        for (const auto &bot : bots)
            views.push_back(positions(bot->latest_snapshot()->entities));
        replicas.push_back(std::move(views));
        if (quantize_position(*world.position(car)) != expected)
            throw std::runtime_error("Vehicle position diverged");
        const auto snapshot = positions(truth);
        Json actors = Json::array();
        for (std::size_t i = 0; i < bots.size(); ++i)
            actors.push_back({{"id", *bots[i]->player_entity()}, {"seat", bots[i]->vehicle_seat()},
                              {"moves", moves[i]}, {"pings", pings[i]},
                              {"ack", bots[i]->prediction() ? bots[i]->prediction()->acknowledged() : 0}});
        frames.push_back({{"time_ms", virtualMs}, {"positions", snapshot}, {"actors", actors},
                          {"car", car}, {"marker", marker}, {"resources", scripts.active_resources()}});
    }
    const auto messages = server->stats().receivedMessages;
    const auto previous = bots[2]->session();
    bots[2]->disconnect();
    until([&] { return server->player_count() == 2 && bots[2]->state() == ClientState::Closed; },
          "Client did not leave");
    join(2);
    if (bots[2]->session() == previous || server->player_count() != 3)
        throw std::runtime_error("Reconnection failed");
    for (auto &bot : bots)
        bot->disconnect();
    until([&] { return server->player_count() == 0; }, "Server did not release sessions");
    server->stop();
    return {{"frames", frames}, {"replicas", replicas}, {"failures", issues}, {"observed_ms", times},
            {"messages", messages}, {"reconnected", true}};
}
} // namespace

int main(int argc, char **argv) {
    try {
        if (argc != 3)
            throw std::invalid_argument("Expected scenario.json and resource root");
        std::ifstream input(argv[1], std::ios::binary);
        std::string data(32769, '\0');
        input.read(data.data(), static_cast<std::streamsize>(data.size()));
        if (!input.eof() || input.gcount() < 1)
            throw std::invalid_argument("Invalid scenario size");
        data.resize(static_cast<std::size_t>(input.gcount()));
        std::cout << run(data, argv[2]).dump() << '\n';
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
// ROCLIC
