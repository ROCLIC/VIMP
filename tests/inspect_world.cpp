// ROCLIC
#include "adapters/mock/mock_game_adapter.hpp"
#include "client/client.hpp"
#include "engine/synchronization/positions.hpp"
#include "server/server.hpp"
#include <array>
#include <iostream>
#include <nlohmann/json.hpp>
#include <thread>

namespace {
using namespace vimp;
using namespace std::chrono_literals;
using Json = nlohmann::json;

void inspect(bool quick) {
    auto log = make_logger("inspect", "off");
    NetworkRuntime network(log);
    MockGameAdapter world(false, 24);
    world.initialize();
    const auto marker = world.spawn_entity({1, 0, 1}).value();
    const auto distant = world.spawn_entity({32, 3, 0}).value();
    ServerConfig config;
    config.maxPlayers = 2;
    config.interestRadius = 6;
    config.snapshotRateHz = 20;
    std::unique_ptr<Server> server;
    for (std::uint16_t port = 45200; port < 45232; ++port) {
        config.port = port;
        server = std::make_unique<Server>(network, config, log, &world);
        try {
            server->start();
            break;
        } catch (const std::runtime_error &) {
            server.reset();
        }
    }
    if (!server)
        throw std::runtime_error("No free inspector port");
    std::array<Client, 2> clients{Client(network, log), Client(network, log)};
    const auto pump = [&] {
        server->poll();
        for (auto &client : clients) {
            client.poll();
            if (client.state() == ClientState::Failed)
                throw std::runtime_error(client.error());
        }
        std::this_thread::sleep_for(1ms);
    };
    constexpr auto flags = protocol::observation_capabilities | protocol::player_movement_capability;
    for (std::size_t i = 0; i < clients.size(); ++i) {
        auto &client = clients[i];
        client.connect(config.host, config.port, "Inspector" + std::to_string(i), {flags, flags});
        const auto deadline = Clock::now() + 5s;
        while (!client.player_entity() || !client.prediction()) {
            if (Clock::now() >= deadline)
                throw std::runtime_error("Missing inspector player");
            pump();
        }
    }

    // ROCLIC
    WorldInterest relevance(config.interestRadius);
    std::array<std::vector<protocol::WorldEntity>, 2> previous;
    bool entered = false, left = false, distinct = false;
    const auto start = Clock::now();
    for (int frame = 0; frame < (quick ? 16 : 600); ++frame) {
        const auto next = Clock::now() + (quick ? 100ms : 200ms);
        if (frame < 8) {
            if (!clients[1].move(MoveDirection::East))
                throw std::runtime_error("Cannot move second observer");
            const auto deadline = Clock::now() + 2s;
            while (clients[1].prediction()->acknowledged() < static_cast<std::uint64_t>(frame + 1)) {
                if (Clock::now() > deadline)
                    throw std::runtime_error("Missing movement acknowledgement");
                pump();
            }
        }
        const auto x = static_cast<double>(frame % 12);
        if (!world.update_entity(marker, {x, 0, 1}) || !clients[0].ping())
            throw std::runtime_error("Cannot advance inspection");
        const auto truth = capture_world(world.entities()).value();
        relevance.rebuild(truth);
        Json entities = Json::array(), players = Json::array();
        for (const auto &item : truth) {
            const auto &pos = item.position;
            entities.push_back({{"id", pos.id}, {"kind", static_cast<int>(item.kind)},
                                {"mm", {pos.xMm, pos.yMm, pos.zMm}}});
        }
        for (std::size_t i = 0; i < clients.size(); ++i) {
            const auto &client = clients[i];
            const auto id = *client.player_entity();
            const auto center = quantize_position(world.position(id).value()).value();
            previous[i] = relevance.select(truth, center, id, previous[i], protocol::max_world_entities);
            std::vector<protocol::EntityPosition> expected;
            for (const auto &item : previous[i])
                expected.push_back(item.position);
            const auto deadline = Clock::now() + 2s;
            while (!client.latest_snapshot() || client.latest_snapshot()->entities != expected) {
                if (Clock::now() >= deadline)
                    throw std::runtime_error("Replica differs from interest selection");
                pump();
            }
            Json ids = Json::array();
            bool present = false;
            for (const auto &item : client.latest_snapshot()->entities) {
                ids.push_back(item.id);
                if (item.id == distant)
                    throw std::runtime_error("Far entity visible");
                present |= item.id == marker;
            }
            entered |= present;
            left |= !present;
            const auto stats = client.network_statistics().value();
            players.push_back({{"id", id}, {"visible", ids}, {"bytes", client.received_bytes()},
                               {"messages", client.received_messages()}, {"pongs", stats.pongs},
                               {"up", stats.sentBytesPerSecond}, {"down", stats.receivedBytesPerSecond},
                               {"upPackets", stats.sentPacketsPerSecond},
                               {"downPackets", stats.receivedPacketsPerSecond}});
        }
        distinct |= players[0]["visible"] != players[1]["visible"];
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start);
        Json sample{{"frame", frame}, {"time", ms.count()}, {"entities", entities},
                    {"players", players}, {"marker", marker}, {"radius", config.interestRadius}};
        std::cout << sample.dump() << std::endl;
        while (Clock::now() < next)
            pump();
    }
    if (!entered || !left || !distinct || clients[0].pong_count() <= clients[1].pong_count() ||
        !clients[1].received_bytes() || !clients[1].received_messages())
        throw std::runtime_error("Incomplete observation");
    for (auto &client : clients)
        client.disconnect();
    const auto end = Clock::now() + 3s;
    while (server->player_count()) {
        if (Clock::now() > end)
            throw std::runtime_error("Inspector disconnect timed out");
        pump();
    }
    server->stop();
}
} // namespace

int main(int argc, char **) {
    try {
        inspect(argc > 1);
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
// ROCLIC
