// ROCLIC
#include "adapters/mock/mock_game_adapter.hpp"
#include "adapters/mock/mock_scenario.hpp"
#include "engine/voice/device.hpp"
#include <iostream>
#include "client/client.hpp"
#include "engine/synchronization/positions.hpp"
#include "engine/scripting/script_runtime.hpp"
#include "server/server.hpp"
#include "server/world_checkpoint.hpp"
#include "tests/test_support.hpp"
#include <algorithm>
#include <array>
#include <gtest/gtest.h>
#include <stdexcept>
#include <thread>
#include <tuple>

namespace {
namespace p = vimp::protocol;
using namespace std::chrono_literals;
constexpr auto dynamicVehicleCapabilities =
    p::observation_capabilities | p::player_movement_capability | p::vehicle_seating_capability;
struct ResetServerOnExit {
    std::unique_ptr<vimp::Server> &server;
    ~ResetServerOnExit() { server.reset(); }
};

// Voice tests below use the same transport runtime as the dedicated server.
class SingleEntityWorld : public vimp::IGameAdapter {
  public:
    void initialize() override { shutdown(); }
    std::vector<vimp::Entity> entities() const override {
        if (entity_)
            return {*entity_};
        return {};
    }
    std::optional<vimp::Position> position(vimp::EntityId id) const override {
        if (!entity_ || entity_->id != id)
            return std::nullopt;
        return entity_->position;
    }
    bool update_entity(vimp::EntityId id, vimp::Position position) override {
        if (!entity_ || entity_->id != id)
            return false;
        entity_->position = position;
        return true;
    }
    std::optional<vimp::EntityId> spawn_entity(vimp::Position position, vimp::EntityKind kind) override {
        if (entity_)
            return std::nullopt;
        entity_ = vimp::Entity{nextId_++, position, kind};
        return entity_->id;
    }
    bool despawn_entity(vimp::EntityId id) override {
        if (!entity_ || entity_->id != id)
            return false;
        entity_.reset();
        return true;
    }
    void process_events(std::span<const vimp::GameEvent> events) override {
        for (const auto &event : events) {
            if (!update_entity(event.entity, event.position))
                throw std::invalid_argument("Unknown entity in the single-entity test world");
        }
    }
    void shutdown() noexcept override { entity_.reset(); }

  private:
    std::optional<vimp::Entity> entity_;
    vimp::EntityId nextId_ = 42;
};

TEST(AdapterContract, PositionOnlyProviderRejectsRotationWithoutPartialMovement) {
    SingleEntityWorld world;
    world.initialize();
    const auto car = world.spawn_entity({}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(car);
    EXPECT_FALSE(world.drive_vehicle(*car, {7, 0, 0}, 9000));
    EXPECT_EQ(world.position(*car), vimp::Position{});
    EXPECT_TRUE(world.drive_vehicle(*car, {8, 0, 0}, 0));
    EXPECT_EQ(world.position(*car), (vimp::Position{8, 0, 0}));
    world.shutdown();
    EXPECT_FALSE(world.position(*car));
}

class LifecycleWorld final : public vimp::IServerAdapter {
  public:
    LifecycleWorld(std::vector<int> &events, bool fail) : events_(events), fail_(fail) {}
    ~LifecycleWorld() override { events_.push_back(3); }
    void initialize() override {
        events_.push_back(1);
        world_.initialize();
        if (fail_)
            throw std::runtime_error("Provider initialization failed");
    }
    void shutdown() noexcept override {
        events_.push_back(2);
        world_.shutdown();
    }
    std::vector<vimp::Entity> entities() const override { return world_.entities(); }
    std::optional<vimp::Position> position(vimp::EntityId id) const override {
        return world_.position(id);
    }
    bool update_entity(vimp::EntityId id, vimp::Position point) override {
        return world_.update_entity(id, point);
    }
    std::optional<vimp::EntityId> spawn_entity(vimp::Position point, vimp::EntityKind kind) override {
        return world_.spawn_entity(point, kind);
    }
    bool despawn_entity(vimp::EntityId id) override { return world_.despawn_entity(id); }
    void process_events(std::span<const vimp::GameEvent> batch) override { world_.process_events(batch); }
    bool set_health(vimp::EntityId id, int n) override { return world_.set_health(id, n); }
    bool set_equipment(vimp::EntityId id, vimp::Equipment gear) override {
        return world_.set_equipment(id, gear);
    }
    bool set_state(vimp::EntityId id, vimp::EntityState state) override { return world_.set_state(id, state); }
    std::size_t expire(std::chrono::steady_clock::time_point now) override { return world_.expire(now); }
    bool attach(vimp::EntityId child, vimp::EntityId owner, vimp::Position offset) override {
        return world_.attach(child, owner, offset);
    }
    bool detach(vimp::EntityId id) override { return world_.detach(id); }
    bool interact_prop(vimp::EntityId actor, vimp::EntityId target, bool open) override {
        return world_.interact_prop(actor, target, open);
    }
    std::optional<vimp::VehicleState> vehicle_state(vimp::EntityId id) const override {
        return world_.vehicle_state(id);
    }
    bool set_vehicle(vimp::EntityId id, vimp::VehicleState state) override {
        return world_.set_vehicle(id, state);
    }
    bool set_light(vimp::EntityId id, unsigned n, bool on) override { return world_.set_light(id, n, on); }
    bool drive_vehicle(vimp::EntityId id, vimp::Position point, std::uint16_t yaw) override {
        // The substitute has a smaller operating area than the default provider.
        return point.x >= 0 && world_.drive_vehicle(id, point, yaw);
    }

  private:
    vimp::MockGameAdapter world_{false};
    std::vector<int> &events_;
    bool fail_;
};

TEST(Adapter, SessionReleasesFailedAndActiveProvidersExactlyOnce) {
    std::vector<int> events;
    events.reserve(3);
    using Session = vimp::AdapterSession<vimp::IServerAdapter>;
    EXPECT_THROW((void)Session(nullptr), std::invalid_argument);
    EXPECT_THROW((void)Session(std::make_unique<LifecycleWorld>(events, true)), std::runtime_error);
    EXPECT_EQ(events, (std::vector<int>{1, 2, 3}));
    events.clear();
    const auto run = [&] {
        Session session(std::make_unique<LifecycleWorld>(events, false));
        auto &adapter = session.get();
        const auto id = adapter.spawn_entity({1, 2, 3});
        EXPECT_TRUE(id.has_value());
        EXPECT_EQ(adapter.position(id.value()), (vimp::Position{1, 2, 3}));
        const auto vehicle = adapter.spawn_entity({}, vimp::EntityKind::Vehicle).value();
        EXPECT_TRUE(adapter.drive_vehicle(vehicle, {5, 1, 0}, 9000));
        EXPECT_FALSE(adapter.drive_vehicle(vehicle, {-1, 1, 0}, 18000));
        EXPECT_EQ(adapter.position(vehicle), (vimp::Position{5, 1, 0}));
        EXPECT_EQ(adapter.vehicle_state(vehicle).value().yaw, 9000);
        throw std::runtime_error("Interrupted tick");
    };
    EXPECT_THROW(run(), std::runtime_error);
    EXPECT_EQ(events, (std::vector<int>{1, 2, 3}));
}

TEST(Adapter, DedicatedProviderOwnsScenarioAndPreservesYaw) {
    vimp::AdapterSession session(vimp::make_server_adapter(4));
    auto &adapter = session.get();
    EXPECT_TRUE(adapter.entities().empty());
    EXPECT_THROW((void)vimp::make_demo_scenario(adapter, 4, {}), std::runtime_error);
    EXPECT_TRUE(adapter.entities().empty());
    const auto demo = vimp::make_demo_scenario(adapter, 2, {});
    ASSERT_NE(demo, nullptr);
    ASSERT_EQ(demo->vehicles().size(), 2u);
    const auto vehicle = demo->vehicle_for_slot(1).value();
    EXPECT_FALSE(adapter.drive_vehicle(vehicle, {}, 36000));
    EXPECT_TRUE(adapter.drive_vehicle(vehicle, {2, 3, 4}, 1234));
    demo->tick(std::chrono::seconds(1));
    EXPECT_EQ(demo->fleet_states().at(0).yaw, 1234u);
    EXPECT_EQ(demo->fleet_positions().at(0), (vimp::Position{2, 3, 4}));
}

class NetworkTest : public ::testing::Test {
  protected:
    NetworkTest() {
        config.heartbeatIntervalMs = 100;
        config.clientTimeoutMs = 600;
        config.handshakeTimeoutMs = 250;
    }

    vimp::NetworkRuntime &network = vimp::test::network();
    std::shared_ptr<spdlog::logger> logger = vimp::make_logger("integration", "off");
    vimp::ServerConfig config;
    std::unique_ptr<vimp::Server> server;
    std::vector<vimp::Client *> clients;
    void start(std::uint32_t maxPlayers = 32, vimp::IGameAdapter *world = nullptr,
               std::optional<vimp::EntityId> vehicle = {},
               std::span<const vimp::EntityId> fleet = {}) {
        config.maxPlayers = maxPlayers;
        static std::uint16_t port = 40120;
        for (int attempt = 0; attempt < 32; ++attempt) {
            config.port = port++;
            server = std::make_unique<vimp::Server>(network, config, logger, world, vehicle);
            if (!fleet.empty())
                server->set_drivable_vehicles(fleet);
            try {
                server->start();
                return;
            } catch (const std::runtime_error &) {
                server.reset();
            }
        }
        throw std::runtime_error("No test port available");
    }
    bool until(const std::function<bool()> &predicate, std::chrono::milliseconds timeout = 2500ms) {
        const auto deadline = vimp::Clock::now() + timeout;
        while (vimp::Clock::now() < deadline) {
            server->poll();
            for (auto *client : clients)
                client->poll();
            if (predicate())
                return true;
            std::this_thread::sleep_for(2ms);
        }
        return predicate();
    }
    void connect(vimp::Client &client, const char *name = "Player",
                 vimp::ConnectOptions options = {}) {
        clients.push_back(&client);
        client.connect("127.0.0.1", config.port, name, options);
    }
    ::testing::AssertionResult vehicle_action(vimp::Client &client, p::VehicleActionKind action,
                                              p::VehicleActionStatus expected,
                                              vimp::EntityId target = 0) {
        if (!client.request_vehicle(action, target))
            return ::testing::AssertionFailure() << "Vehicle action could not be sent";
        if (client.vehicle_action_result())
            return ::testing::AssertionFailure() << "Previous vehicle result was not cleared";
        if (!until([&] { return client.vehicle_action_result().has_value(); }))
            return ::testing::AssertionFailure() << "Vehicle action result timed out";
        const auto status = client.vehicle_action_result()->status;
        if (status != expected)
            return ::testing::AssertionFailure()
                   << "Vehicle action returned " << static_cast<int>(status) << ", expected "
                   << static_cast<int>(expected);
        return ::testing::AssertionSuccess();
    }
    void check_vehicle_part(bool (vimp::MockGameAdapter::*change)(vimp::EntityId, unsigned, bool),
                            std::uint8_t vimp::VehicleState::*field) {
        config.snapshotRateHz = 20;
        vimp::MockGameAdapter world(false);
        const ResetServerOnExit cleanup{server};
        world.initialize();
        const auto car = world.spawn_entity({}, vimp::EntityKind::Vehicle).value();
        const auto other = world.spawn_entity({}, vimp::EntityKind::Vehicle).value();
        const auto object = world.spawn_entity({}).value();
        start(2, &world, car);
        vimp::Client first(network, logger), late(network, logger);
        connect(first, "First");
        const auto sees = [&](auto &client, int value) {
            const auto frame = client.render_world(vimp::Clock::now());
            if (!frame || frame->entities.size() != 3)
                return false;
            const auto &entries = frame->entities;
            return entries[0].id == car && entries[0].vehicle.*field == value &&
                   entries[1].id == other && entries[1].vehicle == vimp::VehicleState{};
        };
        EXPECT_FALSE((world.*change)(object, 0, true));
        EXPECT_FALSE((world.*change)(car, 4, true));
        ASSERT_TRUE((world.*change)(car, 0, true));
        ASSERT_TRUE(until([&] { return sees(first, 1); }));
        ASSERT_TRUE((world.*change)(car, 3, true));
        connect(late, "Late");
        ASSERT_TRUE(until([&] { return sees(first, 9) && sees(late, 9); }));
        for (unsigned index : {1U, 2U}) {
            ASSERT_TRUE((world.*change)(car, index, true));
            const int expected = 9 | (1 << index);
            ASSERT_TRUE(until([&] { return sees(first, expected) && sees(late, expected); }));
            ASSERT_TRUE((world.*change)(car, index, false));
            ASSERT_TRUE(until([&] { return sees(first, 9) && sees(late, 9); }));
        }
        auto invalid = world.vehicle_state(car).value();
        invalid.*field = 16;
        EXPECT_FALSE(world.set_vehicle(car, invalid));
        ASSERT_TRUE((world.*change)(car, 0, false));
        ASSERT_TRUE(until([&] { return sees(first, 8) && sees(late, 8); }));
        ASSERT_TRUE((world.*change)(car, 3, false));
        ASSERT_TRUE(until([&] { return sees(first, 0) && sees(late, 0); }));
    }

    struct Raw {
        vimp::NetworkRuntime &network;
        HSteamNetConnection handle;
        ~Raw() { network.sockets().CloseConnection(handle, 1000, "Test cleanup", false); }
    };
    std::unique_ptr<Raw> raw() {
        SteamNetworkingIPAddr address{};
        address.ParseString("127.0.0.1");
        address.m_port = config.port;
        auto options = vimp::NetworkRuntime::connection_options();
        const auto handle = network.sockets().ConnectByIPAddress(
            address, static_cast<int>(options.size()), options.data());
        return std::unique_ptr<Raw>(new Raw{network, handle});
    }
    void raw_ready(Raw &raw) {
        ASSERT_TRUE(until([&] {
            SteamNetConnectionInfo_t info{};
            return network.sockets().GetConnectionInfo(raw.handle, &info) &&
                   info.m_eState == k_ESteamNetworkingConnectionState_Connected &&
                   server->connection_count() == 1;
        }));
    }
};
TEST_F(NetworkTest, VoiceFollowsAuthoritativeProximityAcrossRadius) {
    vimp::MockGameAdapter world;
    world.initialize();
    const ResetServerOnExit reset{server};
    start(3, &world);
    server->enable_voice(5);
    vimp::Client a(network, logger), b(network, logger);
    std::vector<vimp::voice::Frame> heard;
    b.set_voice_sink([&](const auto &frame) { heard.push_back(frame); });
    constexpr auto caps = p::observation_capabilities | p::player_movement_capability | p::extension_capability;
    connect(a, "Speaker", {caps, caps});
    connect(b, "Listener", {caps, caps});
    ASSERT_TRUE(until([&] {
        return (a.extensions() & b.extensions() & p::voice_extension) &&
               a.player_entity() && b.player_entity();
    }));
    ASSERT_TRUE(world.update_entity(*a.player_entity(), {0, 0, 0}));
    ASSERT_TRUE(world.update_entity(*b.player_entity(), {3, 4, 0}));
    using Talk = vimp::Client::Talk;
    a.press_to_talk(true);
    EXPECT_EQ(a.talk_state(), Talk::Off);
    EXPECT_FALSE(a.send_voice({}));
    a.enable_push_to_talk(true);
    EXPECT_EQ(a.talk_state(), Talk::Released);
    EXPECT_FALSE(a.send_voice({}));
    a.press_to_talk(true);
    EXPECT_EQ(a.talk_state(), Talk::Pressed);
    vimp::voice::Pcm samples{};
    for (std::size_t i = 0; i < samples.size(); ++i)
        samples[i] = static_cast<std::int16_t>(i % 2 ? 1900 : -2100);
    ASSERT_TRUE(a.send_voice(samples));
    ASSERT_TRUE(until([&] { return heard.size() == 1; }));
    EXPECT_EQ(heard[0].samples, samples);
    EXPECT_EQ(heard[0].sender, a.session());
    ASSERT_TRUE(world.update_entity(*b.player_entity(), {3, 4, 1}));
    ASSERT_TRUE(a.send_voice(samples));
    EXPECT_FALSE(until([&] { return heard.size() > 1; }, 120ms));
    ASSERT_TRUE(world.update_entity(*b.player_entity(), {1, 0, 0}));
    ASSERT_TRUE(a.send_voice(samples));
    ASSERT_TRUE(until([&] { return heard.size() == 2; }));
    a.press_to_talk(false);
    EXPECT_FALSE(a.send_voice(samples));
    a.press_to_talk(true);
    a.enable_push_to_talk(false);
    EXPECT_FALSE(a.send_voice(samples));
    a.enable_push_to_talk(true);
    a.press_to_talk(true);
    a.mute_microphone(true);
    EXPECT_FALSE(a.send_voice(samples));
    a.mute_microphone(false);
    ASSERT_TRUE(b.mute_voice(a.session(), true));
    ASSERT_TRUE(a.send_voice(samples));
    EXPECT_FALSE(until([&] { return heard.size() != 2; }, 80ms));
    ASSERT_TRUE(b.mute_voice(a.session(), false));
    EXPECT_EQ(heard.size(), 2U);
    EXPECT_EQ(heard.back().sequence, 3U);
    ASSERT_TRUE(a.send_voice(samples));
    ASSERT_TRUE(until([&] { return heard.size() == 3; }));
    ASSERT_TRUE(b.set_voice_gain(a.session(), 0.5));
    EXPECT_EQ(heard.back().sequence, 5U);
    ASSERT_TRUE(a.send_voice(samples));
    ASSERT_TRUE(until([&] { return heard.size() == 4; }));
    EXPECT_EQ(heard.back().samples[0], -1050);
    EXPECT_EQ(heard.back().samples[1], 950);
}

TEST_F(NetworkTest, VoicePrivateMembershipControlsBothDirections) {
    vimp::MockGameAdapter world;
    world.initialize();
    const ResetServerOnExit reset{server};
    start(3, &world);
    server->enable_voice(15);
    vimp::Client a(network, logger), b(network, logger), c(network, logger);
    std::array<unsigned,3> count{};
    const std::array users{&a,&b,&c};
    constexpr auto caps = p::observation_capabilities | p::player_movement_capability | p::extension_capability;
    for (std::size_t i=0; i<users.size(); ++i) {
        users[i]->set_voice_sink([&,i](auto &) { ++count[i]; });
        connect(*users[i], "Voice", {caps, caps});
    }
    ASSERT_TRUE(until([&] { return a.extensions() && b.extensions() && c.extensions(); }));
    for (auto *user : users) {
        user->enable_push_to_talk(true);
        user->press_to_talk(true);
    }
    const vimp::voice::Channel group{vimp::voice::Route::Private, 7};
    ASSERT_TRUE(server->set_voice_channel(a.session(), group));
    ASSERT_TRUE(server->set_voice_channel(b.session(), group));
    ASSERT_TRUE(a.send_voice({}, group));
    ASSERT_TRUE(until([&] { return count[1] == 1; }));
    ASSERT_TRUE(c.send_voice({}, group));
    ASSERT_TRUE(server->set_voice_channel(b.session(), {}));
    ASSERT_TRUE(a.send_voice({}, group));
    EXPECT_FALSE(until([&] { return count[0] || count[1] != 1 || count[2]; }, 120ms));
}

TEST_F(NetworkTest, VoiceRadioSelectionIsIndependentOfPrivateNumbers) {
    vimp::MockGameAdapter world;
    world.initialize();
    const ResetServerOnExit reset{server};
    start(2, &world);
    server->enable_voice(1);
    vimp::Client a(network, logger), b(network, logger);
    std::vector<vimp::voice::Channel> channels;
    b.set_voice_sink([&](auto &frame) { channels.push_back(frame.channel); });
    constexpr auto caps = p::observation_capabilities | p::player_movement_capability | p::extension_capability;
    connect(a, "Alpha", {caps, caps});
    connect(b, "Beta", {caps, caps});
    ASSERT_TRUE(until([&] { return a.extensions() && b.extensions() && b.player_entity(); }));
    ASSERT_TRUE(world.update_entity(*b.player_entity(), {100,100,100}));
    a.enable_push_to_talk(true);
    a.press_to_talk(true);
    const vimp::voice::Channel first{vimp::voice::Route::Radio, 1}, second{vimp::voice::Route::Radio, 2};
    ASSERT_TRUE(server->set_voice_channel(a.session(), first));
    ASSERT_TRUE(server->set_voice_channel(b.session(), {vimp::voice::Route::Private, 1}));
    ASSERT_TRUE(a.send_voice({}, first));
    EXPECT_FALSE(until([&] { return !channels.empty(); }, 80ms));
    ASSERT_TRUE(server->set_voice_channel(b.session(), first));
    ASSERT_TRUE(a.send_voice({}, first));
    ASSERT_TRUE(until([&] { return channels.size() == 1; }));
    ASSERT_TRUE(server->set_voice_channel(a.session(), second));
    ASSERT_TRUE(a.send_voice({}, second));
    EXPECT_FALSE(until([&] { return channels.size() != 1; }, 80ms));
    ASSERT_TRUE(server->set_voice_channel(b.session(), second));
    ASSERT_TRUE(a.send_voice({}, second));
    ASSERT_TRUE(until([&] { return channels.size() == 2; }));
    EXPECT_EQ(channels[0], first);
    EXPECT_EQ(channels[1], second);
}

TEST(VoiceMixer, GainIsScopedAndSaturates) {
    vimp::voice::Mixer mixer;
    vimp::voice::Frame a{1, 1, {-30000, 25000}}, b{2, 1, {-30000, 25000}};
    EXPECT_TRUE(mixer.set_gain(1, 2.0));
    EXPECT_FALSE(mixer.set_gain(1, -0.5));
    EXPECT_FALSE(mixer.set_gain(1, std::numeric_limits<double>::infinity()));
    mixer.apply(a);
    mixer.apply(b);
    EXPECT_EQ(a.samples[0], -32768);
    EXPECT_EQ(a.samples[1], 32767);
    EXPECT_EQ(b.samples[0], -30000);
    EXPECT_EQ(b.samples[1], 25000);
}

TEST_F(NetworkTest, VoiceCaptureThroughPlaybackMeetsLocalBudget) {
    using Device = vimp::voice::AudioDevice;
    Device microphone(Device::Direction::Input, true), speaker(Device::Direction::Output, true);
    vimp::MockGameAdapter world;
    world.initialize();
    const ResetServerOnExit reset{server};
    start(2, &world);
    server->enable_voice(100);
    vimp::Client a(network, logger), b(network, logger);
    constexpr auto caps = p::observation_capabilities | p::player_movement_capability | p::extension_capability;
    connect(a, "Source", {caps, caps});
    connect(b, "Output", {caps, caps});
    ASSERT_TRUE(until([&] { return a.extensions() && b.extensions(); }));
    a.enable_opus();
    a.enable_push_to_talk(true);
    a.press_to_talk(true);
    speaker.select(0);
    std::vector<vimp::Clock::time_point> startTimes;
    std::vector<double> latency;
    std::vector<std::uint32_t> sequences;
    bool audible = false;
    b.set_voice_sink([&](const auto &frame) {
        audible |= std::ranges::any_of(frame.samples, [](auto sample) { return sample != 0; });
        if (speaker.play(frame.samples))
            sequences.push_back(frame.sequence);
    });
    const auto started = vimp::Clock::now();
    microphone.select(0);
    ASSERT_TRUE(until([&] {
        vimp::voice::Pcm pcm;
        if (startTimes.size() < 50 && microphone.capture(pcm)) {
            // Timestamp the first sample of each 10 ms virtual capture period.
            startTimes.push_back(started + 10ms * static_cast<int>(startTimes.size()));
            for (std::size_t i = 0; i < pcm.size(); ++i)
                pcm[i] = i % 32 < 16 ? 4000 : -4000;
            EXPECT_TRUE(a.send_voice(pcm));
        }
        while (latency.size() < speaker.transferred() / 80) {
            const auto seq = sequences.at(latency.size());
            latency.push_back(std::chrono::duration<double,std::milli>(
                vimp::Clock::now() - startTimes.at(seq-1)).count());
        }
        return latency.size() == 50;
    }, 2s));
    EXPECT_TRUE(audible);
    std::ranges::sort(latency);
    std::cout << "VIMP voice local p50=" << latency[24] << " p95=" << latency[47]
              << " max=" << latency.back() << " ms\n";
    EXPECT_LT(latency[47], 120.0);
}

TEST_F(NetworkTest, VoiceRightsAreIndependentAndRevocable) {
    vimp::MockGameAdapter world;
    world.initialize();
    const ResetServerOnExit reset{server};
    start(2, &world);
    server->enable_voice(100);
    vimp::Client a(network, logger), b(network, logger);
    int heard = 0;
    b.set_voice_sink([&](auto &) { ++heard; });
    constexpr auto caps = p::observation_capabilities | p::player_movement_capability | p::extension_capability;
    connect(a, "Alpha", {caps, caps});
    connect(b, "Beta", {caps, caps});
    ASSERT_TRUE(until([&] { return a.extensions() & b.extensions() & p::voice_extension; }));
    a.enable_push_to_talk(true);
    a.press_to_talk(true);
    const vimp::voice::Channel radio{vimp::voice::Route::Radio, 7};
    EXPECT_FALSE(server->set_voice_permissions(0, {}));
    EXPECT_FALSE(server->manage_voice_channel(a.session(), b.session(), radio));
    ASSERT_TRUE(server->set_voice_permissions(a.session(), {false, true, true}));
    ASSERT_TRUE(server->manage_voice_channel(a.session(), b.session(), radio));
    ASSERT_TRUE(server->manage_voice_channel(a.session(), a.session(), radio));
    EXPECT_FALSE(server->manage_voice_channel(a.session(), b.session(), {vimp::voice::Route::Radio, 0}));
    ASSERT_TRUE(a.send_voice({}, radio));
    ASSERT_TRUE(a.send_voice({}));
    EXPECT_FALSE(until([&] { return heard; }, 100ms));
    ASSERT_TRUE(server->set_voice_permissions(a.session(), {}));
    EXPECT_FALSE(server->manage_voice_channel(a.session(), b.session(), {}));
    ASSERT_TRUE(server->set_voice_permissions(b.session(), {true, false, false}));
    ASSERT_TRUE(a.send_voice({}, radio));
    ASSERT_TRUE(a.send_voice({}));
    EXPECT_FALSE(until([&] { return heard; }, 100ms));
    ASSERT_TRUE(server->set_voice_permissions(b.session(), {}));
    ASSERT_TRUE(a.send_voice({}, radio));
    EXPECT_TRUE(until([&] { return heard == 1; }));
}

TEST_F(NetworkTest, VoiceQuotaContainsBurstsAndRecovers) {
    vimp::MockGameAdapter world;
    world.initialize();
    const ResetServerOnExit reset{server};
    start(2, &world);
    server->enable_voice(100);
    vimp::Client a(network, logger), b(network, logger);
    int heard = 0;
    b.set_voice_sink([&](auto &) { ++heard; });
    constexpr auto caps = p::observation_capabilities | p::player_movement_capability | p::extension_capability;
    connect(a, "Alpha", {caps, caps});
    connect(b, "Beta", {caps, caps});
    ASSERT_TRUE(until([&] { return a.extensions() & b.extensions() & p::voice_extension; }));
    a.enable_push_to_talk(true);
    a.press_to_talk(true);
    const vimp::voice::Channel other{vimp::voice::Route::Private, 9};
    ASSERT_TRUE(a.send_voice({}, other));
    ASSERT_TRUE(until([&] { return server->stats().voiceRejected == 1; }));
    ASSERT_TRUE(server->set_voice_permissions(a.session(), {false, true, false}));
    for (int i = 0; i < 16; ++i) {
        for (int j = 0; j < 10; ++j)
            ASSERT_TRUE(a.send_voice({}));
        until([] { return false; }, 4ms);
    }
    ASSERT_TRUE(until([&] { return server->stats().voiceLimited > 0; }));
    until([] { return false; }, 1100ms);
    EXPECT_EQ(server->stats().voiceRejected, 110u);
    EXPECT_EQ(server->stats().voiceSent, 0u);
    EXPECT_EQ(heard, 0);
    EXPECT_GT(server->stats().pongs, 0u);
    ASSERT_TRUE(server->set_voice_permissions(a.session(), {}));
    ASSERT_TRUE(a.send_voice({}));
    ASSERT_TRUE(until([&] { return heard == 1; }));
    EXPECT_EQ(server->stats().voiceSent, 1u);
}

TEST_F(NetworkTest, VoiceLoadPreservesWorldCadence) {
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world;
    world.initialize();
    const ResetServerOnExit reset{server};
    start(7, &world);
    server->enable_voice(100);
    std::array<std::unique_ptr<vimp::Client>, 7> users;
    constexpr auto caps = p::observation_capabilities | p::player_movement_capability | p::extension_capability;
    for (auto &user : users) {
        user = std::make_unique<vimp::Client>(network, logger);
        user->enable_opus();
        connect(*user, "Audio", {caps, caps});
    }
    auto &listener = *users.back();
    int mixes = 0;
    listener.set_playback_sink([&](const auto &pcm) {
        if (std::any_of(pcm.begin(), pcm.end(), [](auto value) { return value != 0; }))
            ++mixes;
    });
    ASSERT_TRUE(until([&] {
        return std::all_of(users.begin(), users.end(), [](const auto &user) {
            return user->player_entity() && user->latest_snapshot() && (user->extensions() & p::voice_extension);
        });
    }));
    for (auto &user : users) {
        user->enable_push_to_talk(true);
        user->press_to_talk(true);
    }
    vimp::voice::Pcm tone{};
    for (std::size_t i = 0; i < tone.size(); ++i)
        tone[i] = (i % 16 < 8) ? 1000 : -1000;
    for (bool active : {false, true}) {
        auto sequence = listener.latest_snapshot()->sequence;
        const auto before = server->stats();
        std::vector<double> intervals, ticks;
        auto previous = vimp::Clock::now();
        const auto end = previous + 2s;
        auto next = previous;
        int frames = 0;
        while (vimp::Clock::now() < end) {
            if (vimp::Clock::now() >= next && frames < 200) {
                next += 10ms;
                ++frames;
                ASSERT_TRUE(world.update_entity(*users.front()->player_entity(), {static_cast<double>(frames % 20), 0, 0}));
                if (active)
                    for (std::size_t i = 0; i + 1 < users.size(); ++i)
                        ASSERT_TRUE(users[i]->send_voice(tone));
            }
            const auto start = vimp::Clock::now();
            server->poll();
            ticks.push_back(std::chrono::duration<double, std::milli>(vimp::Clock::now() - start).count());
            for (auto &user : users)
                user->poll();
            ASSERT_TRUE(listener.latest_snapshot());
            if (sequence != listener.latest_snapshot()->sequence) {
                sequence = listener.latest_snapshot()->sequence;
                const auto now = vimp::Clock::now();
                intervals.push_back(std::chrono::duration<double, std::milli>(now - previous).count());
                previous = now;
            }
            std::this_thread::sleep_for(1ms);
        }
        ASSERT_GE(intervals.size(), 32u);
        const auto p95 = [](auto &data) {
            std::sort(data.begin(), data.end());
            return data[(data.size() * 95 - 1) / 100];
        };
        const auto &stats = server->stats();
        std::cout << "VIMP voice active=" << active << " frames=" << frames
                  << " worlds=" << intervals.size() << " gap95=" << p95(intervals)
                  << " poll95=" << p95(ticks) << " mixes=" << mixes
                  << " sent=" << stats.voiceSent << " skipped=" << stats.voiceSkipped << '\n';
        EXPECT_LE(p95(intervals), 100);
        EXPECT_LE(p95(ticks), 1000.0 / config.tickRate);
        EXPECT_GT(stats.pongs, before.pongs);
        for (auto &user : users)
            EXPECT_EQ(user->state(), vimp::ClientState::Active);
        if (active) {
            EXPECT_GE(frames, 180);
            EXPECT_GE(mixes, 100);
            EXPECT_GT(stats.voiceSkipped, 0u);
            EXPECT_GT(stats.voiceSent, 4000u);
        } else {
            EXPECT_EQ(stats.voiceSent, 0u);
            EXPECT_EQ(mixes, 0);
        }
    }
}

TEST_F(NetworkTest, ClientConnectsAndCompletesHandshake) {
    start();
    vimp::Client client(network, logger);
    connect(client);
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Active; }));
    EXPECT_GT(client.session(), 0);
    EXPECT_EQ(server->player_count(), 1);
    EXPECT_EQ(server->stats().sessions, 1);
}
TEST_F(NetworkTest, TwoSimultaneousClientsReceiveDistinctSessions) {
    start();
    vimp::Client one(network, logger), two(network, logger);
    connect(one, "One");
    connect(two, "Two");
    ASSERT_TRUE(until([&] {
        return one.state() == vimp::ClientState::Active && two.state() == vimp::ClientState::Active;
    }));
    EXPECT_NE(one.session(), two.session());
    EXPECT_EQ(server->player_count(), 2);
    const auto joined = server->player_roster();
    ASSERT_EQ(joined.sessions.size(), 2);
    const auto oneEntry =
        std::ranges::find(joined.sessions, one.session(), &vimp::PlayerSession::id);
    const auto twoEntry =
        std::ranges::find(joined.sessions, two.session(), &vimp::PlayerSession::id);
    ASSERT_NE(oneEntry, joined.sessions.end());
    ASSERT_NE(twoEntry, joined.sessions.end());
    EXPECT_EQ(oneEntry->name, "One");
    EXPECT_EQ(twoEntry->name, "Two");
    one.disconnect();
    ASSERT_TRUE(until([&] { return one.state() == vimp::ClientState::Closed; }));
    const auto remaining = server->player_roster();
    ASSERT_EQ(remaining.sessions.size(), 1);
    EXPECT_EQ(remaining.sessions.front().id, two.session());
    EXPECT_GT(remaining.revision, joined.revision);
}
TEST_F(NetworkTest, PingPongMeasuresBothDirections) {
    start();
    vimp::Client client(network, logger);
    connect(client);
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Active; }));
    ASSERT_TRUE(client.ping());
    ASSERT_TRUE(until([&] { return client.pong_count() > 0 && server->stats().pongs > 0; }));
    ASSERT_TRUE(client.rtt_ms());
    EXPECT_GE(*client.rtt_ms(), 0);
    const auto roster = server->player_roster();
    ASSERT_EQ(roster.sessions.size(), 1U);
    EXPECT_EQ(roster.sessions.front().id, client.session());
    EXPECT_EQ(roster.sessions.front().pingMs, server->last_rtt_ms());
    EXPECT_GE(server->last_rtt_ms(), 0);
}

TEST_F(NetworkTest, HeartbeatsMaintainAnIdleSessionAcrossTimeoutWindows) {
    start();
    vimp::Client client(network, logger);
    connect(client);
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Active; }));
    const auto session = client.session();
    const auto end = vimp::Clock::now() + std::chrono::milliseconds(2 * config.clientTimeoutMs);
    ASSERT_TRUE(until([&] { return vimp::Clock::now() >= end; }));
    EXPECT_GE(client.pong_count(), 5U);
    EXPECT_GE(server->stats().pongs, 5U);
    EXPECT_EQ(server->stats().timeouts, 0U);
    EXPECT_EQ(client.state(), vimp::ClientState::Active);
    EXPECT_EQ(client.session(), session);
    EXPECT_EQ(server->player_count(), 1U);
}

TEST_F(NetworkTest, ExplicitDisconnectIsAcknowledgedAndFreesSlot) {
    start();
    vimp::Client client(network, logger);
    connect(client);
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Active; }));
    client.disconnect();
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Closed; }));
    EXPECT_EQ(server->connection_count(), 0);
    EXPECT_EQ(server->stats().disconnectRequests, 1);
}
TEST_F(NetworkTest, ShutdownClosesClientsAndReleasesListener) {
    start();
    vimp::Client client(network, logger);
    connect(client);
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Active; }));
    server->stop();
    server->stop();
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Closed; }));
    EXPECT_FALSE(server->running());
    EXPECT_EQ(server->connection_count(), 0);
    vimp::Server replacement(network, config, logger);
    // GNS queues raw UDP socket destruction on its worker thread. A closed listener's
    // OS port can remain busy briefly, especially with epoll on Linux.
    ASSERT_TRUE(until([&] {
        try {
            replacement.start();
            return true;
        } catch (const std::runtime_error &) {
            return false;
        }
    }));
    replacement.stop();
}
TEST_F(NetworkTest, PendingConnectionsAlsoConsumeCapacity) {
    start(1);
    auto first = raw();
    raw_ready(*first);
    EXPECT_TRUE(server->player_roster().sessions.empty());
    vimp::Client second(network, logger);
    connect(second);
    ASSERT_TRUE(until([&] { return second.state() == vimp::ClientState::Failed; }));
    EXPECT_EQ(server->stats().sessions, 0);
}
TEST_F(NetworkTest, HandshakeTimeoutReleasesPendingConnection) {
    start();
    auto connection = raw();
    raw_ready(*connection);
    ASSERT_TRUE(until([&] { return server->stats().timeouts > 0; }));
    EXPECT_EQ(server->connection_count(), 0);
}
TEST_F(NetworkTest, HeartbeatTimeoutReleasesSilentSession) {
    start();
    auto connection = raw();
    raw_ready(*connection);
    ASSERT_TRUE(network.send(connection->handle, p::ClientHello{1, "Silent"}));
    ASSERT_TRUE(until([&] { return server->player_count() == 1; }));
    ASSERT_TRUE(until([&] { return server->stats().timeouts > 0; }));
    EXPECT_EQ(server->player_count(), 0);
}

TEST_F(NetworkTest, MovementOwnershipRejectsAnotherSessionsInputAndPreservesDriver) {
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const vimp::Position origin{2, 0, 0};
    const auto vehicle = world.spawn_entity(origin, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(vehicle);
    start(2, &world, vehicle);
    auto walker = raw();
    raw_ready(*walker);
    constexpr auto caps = dynamicVehicleCapabilities;
    ASSERT_TRUE(network.send(walker->handle, p::ClientHello{1, "Walker", caps, caps}));
    ASSERT_TRUE(until([&] { return server->player_count() == 1; }));
    vimp::Client driver(network, logger);
    connect(driver, "Owner", {caps, caps});
    ASSERT_TRUE(until([&] { return driver.player_entity().has_value(); }));
    ASSERT_TRUE(vehicle_action(driver, p::VehicleActionKind::EnterDriver,
                               p::VehicleActionStatus::Applied, *vehicle));
    ASSERT_TRUE(network.send(walker->handle,
                             p::MoveInput{driver.session(), 1, vimp::MoveDirection::East}));
    ASSERT_TRUE(until([&] { return server->stats().invalidPackets == 1 && server->player_count() == 1; }));
    EXPECT_EQ(world.position(*vehicle), origin);
    ASSERT_TRUE(driver.move(vimp::MoveDirection::North));
    const vimp::Position expected{2, 0.5, 0};
    ASSERT_TRUE(until([&] { return world.position(*vehicle) == expected; }));
    EXPECT_EQ(driver.vehicle(), vehicle);
}

TEST_F(NetworkTest, SilentDriverTimeoutReleasesAvatarSeatAndCapacity) {
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const vimp::Position origin{4, 0, 0};
    const auto vehicle = world.spawn_entity(origin, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(vehicle);
    start(1, &world, vehicle);
    {
        auto silent = raw();
        raw_ready(*silent);
        constexpr auto caps = p::world_capabilities | p::vehicle_seating_capability;
        ASSERT_TRUE(network.send(silent->handle, p::ClientHello{1, "SilentDriver", caps, caps}));
        ASSERT_TRUE(until([&] { return server->player_count() == 1; }));
        ASSERT_EQ(world.entities().size(), 2U);
        ASSERT_TRUE(until([&] { return server->stats().timeouts == 1; }));
        EXPECT_EQ(server->connection_count(), 0U);
        EXPECT_EQ(server->player_count(), 0U);
        EXPECT_EQ(world.entities().size(), 1U);
        EXPECT_EQ(world.position(*vehicle), origin);
    }
    vimp::Client replacement(network, logger);
    constexpr auto caps = p::world_capabilities | p::vehicle_seating_capability;
    connect(replacement, "Replacement", {caps, caps});
    ASSERT_TRUE(until([&] { return replacement.player_entity() == vehicle; }));
    EXPECT_EQ(replacement.vehicle_seat(), p::driver_seat);
    EXPECT_EQ(server->player_count(), 1U);
}
TEST_F(NetworkTest, RejectsMalformedNetworkPacket) {
    start();
    auto connection = raw();
    raw_ready(*connection);
    const std::uint8_t junk[] = {1, 2, 3};
    ASSERT_EQ(network.sockets().SendMessageToConnection(connection->handle, junk, 3,
                                                        k_nSteamNetworkingSend_Reliable, nullptr),
              k_EResultOK);
    ASSERT_TRUE(until([&] { return server->stats().invalidPackets == 1; }));
    EXPECT_EQ(server->connection_count(), 0);
}
TEST_F(NetworkTest, RejectsWrongSessionAndDirection) {
    start();
    auto connection = raw();
    raw_ready(*connection);
    ASSERT_TRUE(network.send(connection->handle, p::ClientHello{1, "Raw"}));
    ASSERT_TRUE(until([&] { return server->player_count() == 1; }));
    ASSERT_TRUE(network.send(connection->handle, p::Ping{999999, 1}));
    ASSERT_TRUE(until([&] { return server->stats().invalidPackets == 1; }));
}
TEST_F(NetworkTest, RejectsMessageBeforeHandshake) {
    start();
    auto connection = raw();
    raw_ready(*connection);
    ASSERT_TRUE(network.send(connection->handle, p::Ping{1, 1}));
    ASSERT_TRUE(until([&] { return server->stats().invalidPackets == 1; }));
}
TEST_F(NetworkTest, RejectsUnreliableHello) {
    start();
    auto connection = raw();
    raw_ready(*connection);
    const auto bytes = p::encode(p::ClientHello{1, "Raw"});
    ASSERT_EQ(network.sockets().SendMessageToConnection(connection->handle, bytes.data(),
                                                        static_cast<std::uint32_t>(bytes.size()),
                                                        k_nSteamNetworkingSend_Unreliable, nullptr),
              k_EResultOK);
    ASSERT_TRUE(until([&] { return server->stats().invalidPackets == 1; }));
}
TEST_F(NetworkTest, EnforcesTrafficLimit) {
    config.maxMessagesPerSecond = 4;
    start();
    auto connection = raw();
    raw_ready(*connection);
    ASSERT_TRUE(network.send(connection->handle, p::ClientHello{1, "Raw"}));
    ASSERT_TRUE(until([&] { return server->player_count() == 1; }));
    for (std::uint64_t i = 1; i < 10; ++i)
        ASSERT_TRUE(network.send(connection->handle, p::Ping{1, i}));
    ASSERT_TRUE(until([&] { return server->stats().rateLimited == 1; }));
    EXPECT_EQ(server->connection_count(), 0);
}
TEST_F(NetworkTest, DoesNotReuseSessionIdentifiersAfterDisconnect) {
    start();
    vimp::Client first(network, logger);
    connect(first);
    ASSERT_TRUE(until([&] { return first.state() == vimp::ClientState::Active; }));
    const auto previousSession = first.session();
    first.disconnect();
    ASSERT_TRUE(until([&] { return first.state() == vimp::ClientState::Closed; }));
    vimp::Client second(network, logger);
    connect(second);
    ASSERT_TRUE(until([&] { return second.state() == vimp::ClientState::Active; }));
    EXPECT_GT(second.session(), previousSession);
}
TEST_F(NetworkTest, RejectsAdditionalClientAtActiveCapacity) {
    start(1);
    vimp::Client first(network, logger), second(network, logger);
    connect(first);
    ASSERT_TRUE(until([&] { return first.state() == vimp::ClientState::Active; }));
    connect(second);
    ASSERT_TRUE(until([&] { return second.state() == vimp::ClientState::Failed; }));
    EXPECT_EQ(server->player_count(), 1);
    EXPECT_EQ(first.state(), vimp::ClientState::Active);
}
TEST_F(NetworkTest, RejectsDuplicateHandshake) {
    start();
    auto connection = raw();
    raw_ready(*connection);
    ASSERT_TRUE(network.send(connection->handle, p::ClientHello{1, "Raw"}));
    ASSERT_TRUE(until([&] { return server->player_count() == 1; }));
    ASSERT_TRUE(network.send(connection->handle, p::ClientHello{1, "Raw"}));
    ASSERT_TRUE(until([&] { return server->stats().invalidPackets == 1; }));
    EXPECT_EQ(server->stats().sessions, 1);
}
TEST_F(NetworkTest, EnforcesByteLimitIndependentlyOfMessageLimit) {
    config.maxBytesPerSecond = 256;
    config.maxMessagesPerSecond = 1000;
    start();
    auto connection = raw();
    raw_ready(*connection);
    ASSERT_TRUE(network.send(connection->handle, p::ClientHello{1, "Raw"}));
    ASSERT_TRUE(until([&] { return server->player_count() == 1; }));
    for (std::uint64_t i = 1; i < 16; ++i)
        ASSERT_TRUE(network.send(connection->handle, p::Ping{1, i}));
    ASSERT_TRUE(until([&] { return server->stats().rateLimited == 1; }));
}
TEST_F(NetworkTest, MissingDisconnectAcknowledgementIsFailure) {
    start();
    vimp::Client client(network, logger);
    connect(client);
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Active; }));
    client.disconnect();
    // GNS stays alive but the server application does not process or recognize the request.
    const auto deadline = vimp::Clock::now() + 2500ms;
    while (client.state() == vimp::ClientState::Disconnecting && vimp::Clock::now() < deadline) {
        client.poll();
        std::this_thread::sleep_for(2ms);
    }
    EXPECT_EQ(client.state(), vimp::ClientState::Failed);
    EXPECT_EQ(client.error(), "Disconnect acknowledgement timeout");
}
TEST_F(NetworkTest, ClosesCleanlyWithAPendingHeartbeat) {
    start();
    vimp::Client client(network, logger);
    connect(client);
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Active; }));

    // Queue a server heartbeat without polling the client, then process the close first.
    std::this_thread::sleep_for(120ms);
    server->poll();
    client.disconnect();
    const auto deadline = vimp::Clock::now() + 400ms;
    while (server->player_count() && vimp::Clock::now() < deadline) {
        server->poll();
        std::this_thread::sleep_for(2ms);
    }
    ASSERT_EQ(server->stats().disconnectRequests, 1);
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Closed; }));
}
TEST_F(NetworkTest, NegotiatesOptionalCapabilitiesAndIgnoresUnknownOptionalBits) {
    start();
    vimp::Client client(network, logger);
    connect(client, "Optional", {0x80000003U, p::heartbeat_capability});
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Active; }));
    EXPECT_EQ(client.capabilities(), p::base_capabilities);
}
TEST_F(NetworkTest, ExchangesResourceEventsOnlyWithNegotiatedSessions) {
    start();
    std::vector<p::ResourceEvent> incoming, replies;
    server->set_resource_event_sink(
        [&](const p::ResourceEvent &event) { incoming.push_back(event); });
    vimp::Client resourceClient(network, logger), observer(network, logger);
    resourceClient.set_resource_event_sink(
        [&](const p::ResourceEvent &event) { replies.push_back(event); });
    const auto capability = p::base_capabilities | p::resource_events_capability;
    connect(resourceClient, "LuaClient", {capability, capability});
    connect(observer);
    ASSERT_TRUE(until([&] {
        return resourceClient.state() == vimp::ClientState::Active &&
               observer.state() == vimp::ClientState::Active;
    }));
    EXPECT_FALSE(observer.send_resource_event("harbor", "status", true));
    EXPECT_FALSE(server->send_resource_event({observer.session(), "harbor", "status", false}));
    ASSERT_TRUE(resourceClient.send_resource_event("harbor", "status", true));
    ASSERT_TRUE(until([&] { return incoming.size() == 1; }));
    EXPECT_EQ(incoming.front(),
              (p::ResourceEvent{resourceClient.session(), "harbor", "status", true}));
    ASSERT_TRUE(server->send_resource_event({resourceClient.session(), "harbor", "status", false}));
    ASSERT_TRUE(until([&] { return replies.size() == 1; }));
    EXPECT_EQ(replies.front(),
              (p::ResourceEvent{resourceClient.session(), "harbor", "status", false}));
}
TEST_F(NetworkTest, RejectsUnsupportedRequiredCapabilitiesAndAllowsRetry) {
    start();
    vimp::Client client(network, logger);
    connect(client, "Unsupported", {0x80000003U, 0x80000003U});
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Failed; }));
    EXPECT_EQ(client.error_code(), p::ErrorCode::UnsupportedCapabilities);
    EXPECT_NE(client.error().find("Required capabilities unavailable"), std::string::npos);
    EXPECT_EQ(server->stats().handshakeRejected, 1);
    EXPECT_EQ(server->stats().sessions, 0);
    client.connect("127.0.0.1", config.port, "Retry");
    EXPECT_FALSE(client.error_code());
    EXPECT_TRUE(client.error().empty());
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Active; }));
    EXPECT_EQ(client.session(), 1);
}

TEST_F(NetworkTest, ReportsTheTransportRejectionReasonWhenTheListenerIsFull) {
    start(1);
    vimp::Client incumbent(network, logger), rejected(network, logger);
    connect(incumbent, "Incumbent");
    ASSERT_TRUE(until([&] { return incumbent.state() == vimp::ClientState::Active; }));
    connect(rejected, "Rejected");
    ASSERT_TRUE(until([&] { return rejected.state() == vimp::ClientState::Failed; }));
    EXPECT_EQ(rejected.error_code(), p::ErrorCode::ServerFull);
    EXPECT_EQ(rejected.transport_end_reason(), 1000 + static_cast<int>(p::ErrorCode::ServerFull));
    EXPECT_NE(rejected.error().find("Server full or stopping"), std::string::npos);
    EXPECT_EQ(incumbent.state(), vimp::ClientState::Active);
    EXPECT_EQ(server->player_count(), 1U);
}

TEST_F(NetworkTest, ReconnectsSameClientWithFreshSessionAndMetrics) {
    start();
    vimp::Client client(network, logger);
    connect(client);
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Active; }));
    ASSERT_TRUE(client.ping());
    ASSERT_TRUE(until([&] { return client.pong_count() > 0; }));
    const auto previous = client.session();
    client.disconnect();
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Closed; }));
    client.connect("127.0.0.1", config.port, "Reconnect");
    EXPECT_EQ(client.session(), 0);
    EXPECT_EQ(client.pong_count(), 0);
    EXPECT_FALSE(client.rtt_ms());
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Active; }));
    EXPECT_GT(client.session(), previous);
    EXPECT_THROW(client.connect("127.0.0.1", config.port, "Duplicate"), std::logic_error);
}
TEST_F(NetworkTest, TransportOnlyDisconnectWhenGracefulCapabilityNotNegotiated) {
    start();
    vimp::Client client(network, logger);
    connect(client, "Minimal", {p::heartbeat_capability, p::heartbeat_capability});
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Active; }));
    EXPECT_EQ(client.capabilities(), p::heartbeat_capability);
    client.disconnect();
    EXPECT_EQ(client.state(), vimp::ClientState::Closed);
    ASSERT_TRUE(until([&] { return server->connection_count() == 0; }));
    EXPECT_EQ(server->stats().disconnectRequests, 0);
}
TEST_F(NetworkTest, RepeatedPingCannotKeepAnIdleConnectionAlive) {
    start();
    auto connection = raw();
    raw_ready(*connection);
    ASSERT_TRUE(network.send(connection->handle, p::ClientHello{1, "Repeated"}));
    ASSERT_TRUE(until([&] { return server->player_count() == 1; }));
    const auto session = server->player_roster().sessions.front().id;
    auto next = vimp::Clock::now();
    unsigned attempts = 0;
    ASSERT_TRUE(until([&] {
        if (server->connection_count() == 0)
            return true;
        const auto now = vimp::Clock::now();
        if (now >= next) {
            EXPECT_TRUE(network.send(connection->handle, p::Ping{session, 8}));
            ++attempts;
            next = now + 75ms;
        }
        return false;
    }, 1500ms));
    EXPECT_GT(attempts, 2u);
    EXPECT_EQ(server->stats().timeouts, 1u);
    EXPECT_EQ(server->stats().invalidPackets, 0u);
    EXPECT_EQ(server->stats().rateLimited, 0u);
}

TEST_F(NetworkTest, RetainsOlderPingSamplesAcrossSubsequentHeartbeats) {
    start();
    auto connection = raw();
    raw_ready(*connection);
    ASSERT_TRUE(network.send(connection->handle, p::ClientHello{1, "Delayed"}));
    std::vector<p::Ping> pings;
    ASSERT_TRUE(until([&] {
        SteamNetworkingMessage_t *rawMessage = nullptr;
        while (network.sockets().ReceiveMessagesOnConnection(connection->handle, &rawMessage, 1) >
               0) {
            vimp::MessagePtr message(rawMessage);
            const auto packet = p::decode({static_cast<const std::uint8_t *>(message->m_pData),
                                           static_cast<std::size_t>(message->m_cbSize)});
            if (packet)
                if (const auto *ping = std::get_if<p::Ping>(&*packet))
                    pings.push_back(*ping);
        }
        return pings.size() >= 2;
    }));
    ASSERT_TRUE(network.send(connection->handle, p::Pong{pings[1].session, pings[1].sequence}));
    ASSERT_TRUE(network.send(connection->handle, p::Pong{pings[0].session, pings[0].sequence}));
    ASSERT_TRUE(until([&] { return server->stats().pongs == 2; }));
    // Duplicate and unsolicited replies do not produce additional latency samples.
    ASSERT_TRUE(network.send(connection->handle, p::Pong{pings[0].session, pings[0].sequence}));
    ASSERT_TRUE(network.send(connection->handle, p::Pong{pings[0].session, 999999}));
    const auto finish = vimp::Clock::now() + 30ms;
    ASSERT_TRUE(until([&] { return vimp::Clock::now() >= finish; }));
    EXPECT_EQ(server->stats().pongs, 2);
}
struct NetworkImpairment {
    NetworkImpairment(float lossPercent, int lagMs) {
        if (!SteamNetworkingUtils()->SetGlobalConfigValueFloat(
                k_ESteamNetworkingConfig_FakePacketLoss_Send, lossPercent))
            throw std::runtime_error("Cannot configure transport loss simulation");
        if (!SteamNetworkingUtils()->SetGlobalConfigValueInt32(
                k_ESteamNetworkingConfig_FakePacketLag_Send, lagMs)) {
            SteamNetworkingUtils()->SetGlobalConfigValueFloat(
                k_ESteamNetworkingConfig_FakePacketLoss_Send, 0);
            throw std::runtime_error("Cannot configure transport lag simulation");
        }
    }
    ~NetworkImpairment() {
        SteamNetworkingUtils()->SetGlobalConfigValueFloat(
            k_ESteamNetworkingConfig_FakePacketLoss_Send, 0);
        SteamNetworkingUtils()->SetGlobalConfigValueInt32(
            k_ESteamNetworkingConfig_FakePacketLag_Send, 0);
    }
};
TEST_F(NetworkTest, ReliableEventsKeepTheirOrderAfterPacketLoss) {
    start();
    std::vector<std::string> received;
    server->set_resource_event_sink(
        [&](const p::ResourceEvent &event) { received.push_back(event.topic); });
    vimp::Client client(network, logger);
    const auto capabilities = p::base_capabilities | p::resource_events_capability;
    connect(client, "Reliable", {capabilities, capabilities});
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Active; }));
    {
        const NetworkImpairment loss(100, 0);
        ASSERT_TRUE(client.send_resource_event("harbor", "first", true));
        const auto finish = vimp::Clock::now() + 60ms;
        ASSERT_TRUE(until([&] { return vimp::Clock::now() >= finish; }));
        EXPECT_TRUE(received.empty());
    }
    const auto restored = vimp::Clock::now();
    ASSERT_TRUE(client.send_resource_event("harbor", "second", true));
    ASSERT_TRUE(until([&] { return received.size() >= 2; }));
    EXPECT_EQ(received, (std::vector<std::string>{"first", "second"}));
    EXPECT_EQ(client.state(), vimp::ClientState::Active);
    RecordProperty("recovered_reliable_events", static_cast<int>(received.size()));
    RecordProperty("reliable_recovery_ms", std::to_string(
        std::chrono::duration<double, std::milli>(vimp::Clock::now() - restored).count()));
}

TEST_F(NetworkTest, DelayedDatagramArrivesAfterNewerOneWhileEventsStayOrdered) {
    start();
    std::vector<std::string> events;
    server->set_resource_event_sink(
        [&](const p::ResourceEvent &event) { events.push_back(event.topic); });
    auto connection = raw();
    raw_ready(*connection);
    constexpr auto capabilities = p::base_capabilities | p::resource_events_capability;
    ASSERT_TRUE(network.send(connection->handle, p::ClientHello{1, "Datagrams", capabilities,
                                                               capabilities}));
    std::uint64_t session = 0;
    std::vector<std::uint64_t> pongs;
    const auto receive = [&] {
        SteamNetworkingMessage_t *rawMessage = nullptr;
        while (network.sockets().ReceiveMessagesOnConnection(connection->handle, &rawMessage, 1) >
               0) {
            const vimp::MessagePtr message(rawMessage);
            const auto packet = p::decode({static_cast<const std::uint8_t *>(message->m_pData),
                                           static_cast<std::size_t>(message->m_cbSize)});
            EXPECT_TRUE(packet);
            if (!packet)
                continue;
            if (const auto *welcome = std::get_if<p::ServerWelcome>(&*packet))
                session = welcome->session;
            if (const auto *pong = std::get_if<p::Pong>(&*packet))
                pongs.push_back(pong->sequence);
            if (const auto *ping = std::get_if<p::Ping>(&*packet))
                EXPECT_TRUE(network.send(connection->handle, p::Pong{ping->session, ping->sequence}));
        }
    };
    ASSERT_TRUE(until([&] {
        receive();
        return session != 0;
    }));
    {
        const NetworkImpairment delay(0, 200);
        ASSERT_TRUE(network.send(connection->handle, p::Ping{session, 1}));
        ASSERT_TRUE(network.send(connection->handle,
                                 p::ResourceEvent{session, "harbor", "first", true}));
        network.sockets().FlushMessagesOnConnection(connection->handle);
        const auto finish = vimp::Clock::now() + 40ms;
        ASSERT_TRUE(until([&] {
            receive();
            return vimp::Clock::now() >= finish;
        }));
        EXPECT_TRUE(pongs.empty());
        EXPECT_TRUE(events.empty());
    }
    ASSERT_TRUE(network.send(connection->handle, p::Ping{session, 2}));
    ASSERT_TRUE(network.send(connection->handle,
                             p::ResourceEvent{session, "harbor", "second", true}));
    ASSERT_TRUE(until([&] {
        receive();
        return pongs.size() >= 2 && events.size() >= 2;
    }));
    EXPECT_EQ(pongs, (std::vector<std::uint64_t>{2, 1}));
    EXPECT_EQ(events, (std::vector<std::string>{"first", "second"}));
    EXPECT_EQ(server->player_count(), 1);

    {
        const NetworkImpairment loss(100, 0);
        ASSERT_TRUE(network.send(connection->handle, p::Ping{session, 3}));
        network.sockets().FlushMessagesOnConnection(connection->handle);
        const auto finish = vimp::Clock::now() + 60ms;
        ASSERT_TRUE(until([&] {
            receive();
            return vimp::Clock::now() >= finish;
        }));
    }
    const auto restored = vimp::Clock::now();
    ASSERT_TRUE(network.send(connection->handle, p::Ping{session, 4}));
    ASSERT_TRUE(until([&] {
        receive();
        return std::ranges::find(pongs, 4) != pongs.end();
    }));
    RecordProperty("unreliable_recovery_ms", std::to_string(
        std::chrono::duration<double, std::milli>(vimp::Clock::now() - restored).count()));
    const auto settle = vimp::Clock::now() + 180ms;
    ASSERT_TRUE(until([&] {
        receive();
        return vimp::Clock::now() >= settle;
    }));
    EXPECT_EQ(pongs, (std::vector<std::uint64_t>{2, 1, 4}));
    EXPECT_EQ(server->player_count(), 1);
    RecordProperty("unreliable_probes_missing_after_recovery", 1);
}

TEST_F(NetworkTest, CriticalTrafficContinuesWhenWorldFragmentsAreDeferred) {
    struct RestoreSendRate {
        static void reset() {
            for (const auto option : {k_ESteamNetworkingConfig_SendRateMin,
                                      k_ESteamNetworkingConfig_SendRateMax})
                SteamNetworkingUtils()->SetConfigValue(option, k_ESteamNetworkingConfig_Global, 0,
                                                       k_ESteamNetworkingConfig_Int32, nullptr);
        }
        ~RestoreSendRate() { reset(); }
    } restore;
    constexpr int sendRate = 6000;
    ASSERT_TRUE(SteamNetworkingUtils()->SetGlobalConfigValueInt32(
        k_ESteamNetworkingConfig_SendRateMin, sendRate));
    ASSERT_TRUE(SteamNetworkingUtils()->SetGlobalConfigValueInt32(
        k_ESteamNetworkingConfig_SendRateMax, sendRate));
    config.snapshotRateHz = 20;
    config.clientTimeoutMs = 4000;
    vimp::MockGameAdapter world(false, p::max_world_entities);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    for (std::size_t i = 0; i < p::max_world_entities; ++i)
        ASSERT_TRUE(world.spawn_entity({static_cast<double>(i), 0, 0}));

    start(1, &world);
    server->set_resource_event_sink([](const auto &) {});
    vimp::Client client(network, logger);
    std::vector<p::ResourceEvent> received;
    client.set_resource_event_sink([&](const auto &event) { received.push_back(event); });
    const auto capabilities = (p::observation_capabilities & ~p::idle_world_capability) |
                              p::resource_events_capability;
    connect(client, "Observer", {capabilities, capabilities});
    ASSERT_TRUE(until([&] {
        const auto &stats = server->stats();
        return client.state() == vimp::ClientState::Active && stats.worldFragmentsSent > 0 &&
               stats.worldFragmentsEncoded > stats.worldFragmentsSent;
    })) << "sent=" << server->stats().worldFragmentsSent
        << " encoded=" << server->stats().worldFragmentsEncoded
        << " timeouts=" << server->stats().timeouts << " error=" << client.error();

    const auto before = server->stats();
    const auto pongs = client.pong_count();
    const p::ResourceEvent critical{client.session(), "harbor", "control", true};
    ASSERT_TRUE(server->send_resource_event(critical));
    ASSERT_TRUE(client.ping());
    const auto started = vimp::Clock::now();
    ASSERT_TRUE(until([&] {
        return received.size() == 1 && client.pong_count() > pongs &&
               server->stats().worldFragmentsEncoded > before.worldFragmentsEncoded;
    }, 450ms)) << "events=" << received.size() << " new pongs=" << client.pong_count() - pongs
               << " error=" << client.error();
    EXPECT_EQ(received.front(), critical);
    EXPECT_GT(server->stats().worldTransportDeferred, 0U);
    EXPECT_EQ(client.state(), vimp::ClientState::Active);
    RecordProperty("completion_ms", std::to_string(
        std::chrono::duration<double, std::milli>(vimp::Clock::now() - started).count()));

    const auto entity = world.entities().front().id;
    ASSERT_TRUE(world.update_entity(entity, {42, 0, 0}));
    const auto beforeRecovery = vimp::Clock::now();
    constexpr int recoveredSendRate = 256000;
    ASSERT_TRUE(SteamNetworkingUtils()->SetGlobalConfigValueInt32(
        k_ESteamNetworkingConfig_SendRateMax, recoveredSendRate));
    ASSERT_TRUE(SteamNetworkingUtils()->SetGlobalConfigValueInt32(
        k_ESteamNetworkingConfig_SendRateMin, recoveredSendRate));
    ASSERT_TRUE(until([&] {
        const auto &snapshot = client.latest_snapshot();
        return snapshot && snapshot->entities.size() == p::max_world_entities &&
               std::ranges::any_of(snapshot->entities, [&](const auto &position) {
                   return position.id == entity && position.xMm == 42000;
               });
    })) << "sent=" << server->stats().worldFragmentsSent
        << " encoded=" << server->stats().worldFragmentsEncoded
        << " timeouts=" << server->stats().timeouts << " error=" << client.error();
    EXPECT_EQ(client.session(), critical.session);
    EXPECT_EQ(server->player_count(), 1);
    RecordProperty("recovery_ms", std::to_string(
        std::chrono::duration<double, std::milli>(vimp::Clock::now() - beforeRecovery).count()));
}

TEST_F(NetworkTest, BudgetsCompleteWorldViewsWithoutDelayingCriticalMessages) {
    config.snapshotRateHz = 20;
    config.worldBytesPerSecond = 2048;
    vimp::MockGameAdapter world(false, p::max_world_entities);
    world.initialize();
    const ResetServerOnExit cleanup{server};
    for (std::size_t index = 0; index < p::max_world_entities; ++index)
        ASSERT_TRUE(world.spawn_entity({static_cast<double>(index), 0, 0}));
    start(2, &world);
    server->set_resource_event_sink([](const auto &) {});
    vimp::Client client(network, logger);
    std::vector<p::ResourceEvent> events;
    client.set_resource_event_sink([&](const auto &event) { events.push_back(event); });
    constexpr auto capabilities = p::observation_capabilities | p::resource_events_capability;
    connect(client, "Budgeted", {capabilities, capabilities});
    ASSERT_TRUE(until([&] { return client.latest_snapshot().has_value(); }));
    const auto first = *client.latest_snapshot();
    const auto before = server->stats();
    ASSERT_EQ(first.entities.size(), p::max_world_entities);
    EXPECT_EQ(before.worldBudgetReservedBytes, before.worldFragmentBytes);
    EXPECT_LE(before.worldBudgetReservedBytes, config.worldBytesPerSecond);
    ASSERT_GT(2 * before.worldBudgetReservedBytes, config.worldBytesPerSecond);

    const auto id = first.entities.front().id;
    ASSERT_TRUE(world.update_entity(id, {42, 0, 0}));
    ASSERT_TRUE(until([&] { return server->stats().worldBudgetDeferred > before.worldBudgetDeferred; }));
    EXPECT_EQ(server->stats().worldFragmentsSent, before.worldFragmentsSent);
    const p::ResourceEvent critical{client.session(), "harbor", "control", true};
    const auto pongs = client.pong_count();
    ASSERT_TRUE(server->send_resource_event(critical));
    ASSERT_TRUE(client.ping());
    const auto started = vimp::Clock::now();
    ASSERT_TRUE(until([&] { return events.size() == 1 && client.pong_count() > pongs; }, 450ms));
    EXPECT_EQ(events.front(), critical);
    EXPECT_EQ(client.latest_snapshot()->sequence, first.sequence);
    const auto completion = std::chrono::duration_cast<std::chrono::milliseconds>(
        vimp::Clock::now() - started);
    ASSERT_TRUE(until([&] {
        return client.latest_snapshot()->entities.front() == p::EntityPosition{id, 42000, 0, 0};
    }));
    const auto after = server->stats();
    EXPECT_EQ(client.state(), vimp::ClientState::Active);
    EXPECT_EQ(client.session(), first.session);
    EXPECT_EQ(after.worldBudgetReservedBytes, 2 * before.worldBudgetReservedBytes);
    EXPECT_EQ(after.worldFragmentsSent, 2 * before.worldFragmentsSent);
    RecordProperty("world_bytes_per_view", std::to_string(before.worldBudgetReservedBytes));
    RecordProperty("critical_ms", std::to_string(completion.count()));
    RecordProperty("deferred_views", std::to_string(after.worldBudgetDeferred));
}

TEST_F(NetworkTest, BudgetsCompactViewsAndDeltasPerConnection) {
    config.snapshotRateHz = 20;
    config.worldBytesPerSecond = 2048;
    vimp::MockGameAdapter world(false, 24);
    world.initialize();
    const ResetServerOnExit cleanup{server};
    for (int index = 0; index < 24; ++index)
        ASSERT_TRUE(world.spawn_entity({index + 0.125, -2.25, 3.75}, vimp::EntityKind::Object));
    start(2, &world);
    vimp::Client compact(network, logger), modern(network, logger);
    constexpr auto compatible = p::base_capabilities | p::position_snapshot_capability |
                                p::world_catalog_capability;
    connect(compact, "Compact", {compatible, compatible});
    ASSERT_TRUE(until([&] { return compact.latest_snapshot() && server->stats().worldBudgetDeferred; }));
    const auto initial = *compact.latest_snapshot();
    ASSERT_EQ(initial.entities.size(), p::max_snapshot_entities);
    const auto compactBytes = p::encode(initial).size();
    const auto reserved = server->stats().worldBudgetReservedBytes;
    EXPECT_LE(reserved, config.worldBytesPerSecond);
    EXPECT_GT(reserved + compactBytes, config.worldBytesPerSecond);

    connect(modern, "Modern");
    ASSERT_TRUE(until([&] { return modern.latest_snapshot().has_value(); }));
    const auto &first = modern.latest_snapshot()->entities.front();
    const auto moving = first.id;
    const auto modernBaseline = server->stats();
    ASSERT_GT(modernBaseline.worldBudgetReservedBytes, reserved);
    ASSERT_EQ(modern.latest_snapshot()->entities.size(), 24U);
    ASSERT_TRUE(world.update_entity(moving, {1.125, -2.25, 3.75}));
    ASSERT_TRUE(until([&] {
        return modern.latest_snapshot()->entities.front().xMm == 1125;
    }));
    const auto deltaBytes = server->stats().worldDeltaBytes - modernBaseline.worldDeltaBytes;
    EXPECT_GT(deltaBytes, 0U);
    EXPECT_EQ(server->stats().worldBudgetReservedBytes - modernBaseline.worldBudgetReservedBytes,
              deltaBytes);
    EXPECT_EQ(compact.latest_snapshot()->sequence, initial.sequence);
    ASSERT_TRUE(until([&] {
        return compact.latest_snapshot()->entities.front().xMm == 1125;
    }));
}

TEST_F(NetworkTest, DefersHeartbeatsWhenTheTransportQueueIsFull) {
    Raw sender{network, k_HSteamNetConnection_Invalid};
    Raw receiver{network, k_HSteamNetConnection_Invalid};
    auto &sockets = network.sockets();
    ASSERT_TRUE(sockets.CreateSocketPair(&sender.handle, &receiver.handle, true, nullptr, nullptr));
    constexpr std::int32_t bufferBytes = 4096;
    ASSERT_TRUE(SteamNetworkingUtils()->SetConfigValue(
        k_ESteamNetworkingConfig_SendBufferSize, k_ESteamNetworkingConfig_Connection,
        sender.handle, k_ESteamNetworkingConfig_Int32, &bufferBytes));
    constexpr std::int32_t sendRate = 2500;
    for (const auto option : {k_ESteamNetworkingConfig_SendRateMin,
                              k_ESteamNetworkingConfig_SendRateMax}) {
        ASSERT_TRUE(SteamNetworkingUtils()->SetConfigValue(
            option, k_ESteamNetworkingConfig_Connection, sender.handle,
            k_ESteamNetworkingConfig_Int32, &sendRate));
    }
    const NetworkImpairment loss(100, 0);
    // A large message can fail while the queue still has room for a heartbeat.
    auto result = vimp::HeartbeatSend::Queued;
    for (std::uint64_t sequence = 1; sequence <= 1000 && result == vimp::HeartbeatSend::Queued;
         ++sequence) {
        result = network.send_heartbeat(sender.handle, p::Ping{1, sequence});
    }
    ASSERT_EQ(result, vimp::HeartbeatSend::Deferred);
    EXPECT_EQ(network.send_heartbeat(k_HSteamNetConnection_Invalid, p::Ping{1, 2}),
              vimp::HeartbeatSend::Failed);
}

TEST_F(NetworkTest, MeasuresLatencyWhenRepliesCrossMultipleHeartbeatIntervals) {
    start();
    vimp::Client client(network, logger);
    connect(client);
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Active; }));
    NetworkImpairment impairment(0, 80);
    ASSERT_TRUE(client.ping());
    ASSERT_TRUE(until([&] { return client.pong_count() > 0 && server->stats().pongs > 0; }));
    ASSERT_TRUE(client.rtt_ms());
    EXPECT_GE(*client.rtt_ms(), 120.0);
    EXPECT_EQ(client.state(), vimp::ClientState::Active);
}

TEST_F(NetworkTest, EstimatesClockOffsetWithNegotiatedHeartbeatsUnderDelay) {
    start();
    vimp::Client client(network, logger);
    connect(client);
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Active; }));
    ASSERT_NE(client.capabilities() & p::clock_sync_capability, 0U);
    EXPECT_FALSE(client.clock_offset());
    {
        const NetworkImpairment delay(0, 35);
        ASSERT_TRUE(until([&] { return client.pong_count() >= 6; }));
    }
    const auto estimate = client.clock_offset();
    ASSERT_TRUE(estimate);
    EXPECT_GE(estimate->roundTripUs, 50'000U);
    EXPECT_LE(std::abs(estimate->offsetUs), static_cast<std::int64_t>(estimate->uncertaintyUs));
    EXPECT_EQ(client.state(), vimp::ClientState::Active);
    client.disconnect();
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Closed; }));
    client.connect("127.0.0.1", config.port, "NewClock");
    EXPECT_FALSE(client.clock_offset());
    RecordProperty("offset_us", std::to_string(estimate->offsetUs));
    RecordProperty("uncertainty_us", std::to_string(estimate->uncertaintyUs));
}

TEST_F(NetworkTest, AdjustsInterpolationDelayUnderSustainedLatency) {
    vimp::MockGameAdapter world;
    world.initialize();
    const ResetServerOnExit cleanup{server};
    start(32, &world);
    vimp::Client client(network, logger);
    connect(client);
    ASSERT_TRUE(until([&] { return client.pong_count() >= 5 && client.latest_snapshot(); }));
    const auto session = client.session();
    const auto initial = client.interpolation_delay();
    ASSERT_TRUE(client.render_buffered_world(vimp::Clock::now()));
    const auto delayedPongs = client.pong_count() + 16;
    {
        const NetworkImpairment delay(0, 60);
        ASSERT_TRUE(until([&] { return client.pong_count() >= delayedPongs; }, 3500ms));
    }
    const auto delayed = client.interpolation_delay();
    EXPECT_GT(delayed - initial, 45ms);
    EXPECT_LE(delayed, 300ms);
    const auto recoveredPongs = client.pong_count() + 24;
    ASSERT_TRUE(until([&] { return client.pong_count() >= recoveredPongs; }, 4000ms));
    const auto recovered = client.interpolation_delay();
    EXPECT_GT(delayed - recovered, 35ms);
    EXPECT_LT(recovered - initial, 30ms);
    EXPECT_EQ(client.state(), vimp::ClientState::Active);
    EXPECT_EQ(client.session(), session);
    EXPECT_TRUE(client.render_buffered_world(vimp::Clock::now()));
    RecordProperty("initial_us",
                   std::to_string(std::chrono::duration_cast<std::chrono::microseconds>(initial).count()));
    RecordProperty("delayed_us",
                   std::to_string(std::chrono::duration_cast<std::chrono::microseconds>(delayed).count()));
    RecordProperty("recovered_us",
                   std::to_string(std::chrono::duration_cast<std::chrono::microseconds>(recovered).count()));
}

TEST_F(NetworkTest, ReportsLiveNetworkStatisticsAlongsideServerCounters) {
    vimp::MockGameAdapter world;
    world.initialize();
    const ResetServerOnExit cleanup{server};
    start(2, &world);
    vimp::Client client(network, logger);
    EXPECT_FALSE(client.network_statistics());
    connect(client);
    ASSERT_TRUE(until([&] { return client.pong_count() > 0 && client.latest_snapshot(); }));
    const auto initial = client.network_statistics();
    ASSERT_TRUE(initial);
    const auto serverReceived = server->stats().receivedMessages;
    {
        const NetworkImpairment delay(0, 35);
        ASSERT_TRUE(until([&] { return client.pong_count() >= initial->pongs + 6; }));
    }
    const auto stats = client.network_statistics();
    ASSERT_TRUE(stats && stats->applicationRttMs);
    EXPECT_EQ(stats->session, initial->session);
    EXPECT_EQ(stats->pongs, client.pong_count());
    EXPECT_EQ(stats->snapshotSequence, client.latest_snapshot()->sequence);
    EXPECT_GT(stats->snapshotSequence, initial->snapshotSequence);
    EXPECT_GE(server->stats().receivedMessages - serverReceived, stats->pongs - initial->pongs);
    EXPECT_GE(*stats->applicationRttMs, 50.0);
    EXPECT_GE(stats->transportRttMs, 0);
    EXPECT_GE(stats->pendingReliableBytes, 0);
    EXPECT_GE(stats->pendingUnreliableBytes, 0);
    ASSERT_TRUE(until([&] {
        const auto traffic = client.network_statistics();
        return traffic && traffic->sentBytesPerSecond > 0.0f && traffic->receivedBytesPerSecond > 0.0f;
    }, 6500ms));
    client.disconnect();
    EXPECT_FALSE(client.network_statistics());
}

TEST_F(NetworkTest, CompleteTransportPacketLossTriggersApplicationTimeout) {
    start();
    vimp::Client client(network, logger);
    connect(client);
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Active; }));
    NetworkImpairment impairment(100, 0);
    ASSERT_TRUE(until([&] {
        return server->stats().timeouts == 1 && client.state() == vimp::ClientState::Failed;
    }));
    EXPECT_EQ(server->connection_count(), 0);
    EXPECT_EQ(client.error(), "Server heartbeat timeout");
    EXPECT_EQ(client.error_code(), p::ErrorCode::Timeout);
}

TEST_F(NetworkTest, RetriesAnInterruptedPublicSessionAndCanCancelTheNextRetry) {
    start();
    vimp::Client client(network, logger);
    vimp::ConnectOptions options;
    options.reconnectAttempts = 2;
    connect(client, "Reconnect", options);
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Active; }));
    const auto before = client.session();
    {
        const NetworkImpairment loss(100, 0);
        ASSERT_TRUE(until([&] {
            return client.state() == vimp::ClientState::WaitingToReconnect &&
                   server->connection_count() == 0;
        }));
    }
    const auto restoredAt = vimp::Clock::now();
    EXPECT_EQ(server->player_count(), 1);
    ASSERT_TRUE(until([&] {
        return client.state() == vimp::ClientState::Active;
    }));
    const auto retry = vimp::Clock::now() - restoredAt;
    RecordProperty("resume_after_loss_us", std::to_string(
        std::chrono::duration_cast<std::chrono::microseconds>(retry).count()));
    EXPECT_EQ(client.session(), before);
    EXPECT_EQ(server->player_count(), 1);
    ASSERT_TRUE(client.ping());
    EXPECT_TRUE(until([&] { return client.pong_count() > 0; }));
    {
        const NetworkImpairment loss(100, 0);
        ASSERT_TRUE(until([&] {
            return client.state() == vimp::ClientState::WaitingToReconnect;
        }));
        client.disconnect();
    }
    EXPECT_EQ(client.state(), vimp::ClientState::Closed);
    const auto end = vimp::Clock::now() + 550ms;
    ASSERT_TRUE(until([&] { return vimp::Clock::now() >= end; }));
    EXPECT_EQ(client.state(), vimp::ClientState::Closed);
    EXPECT_EQ(server->connection_count(), 0);
}

TEST_F(NetworkTest, VoiceRoomChangesAreAtomicAndSurviveReconnectWithoutRestoringRevokedAccess) {
    vimp::MockGameAdapter world;
    world.initialize();
    const ResetServerOnExit reset{server};
    start(3, &world);
    server->enable_voice(15);
    vimp::Client a(network, logger), b(network, logger), moderator(network, logger);
    unsigned heard = 0;
    b.set_voice_sink([&](const auto &) { ++heard; });
    constexpr auto caps = p::observation_capabilities | p::player_movement_capability | p::extension_capability;
    connect(a, "Alpha", {caps, caps, {}, 2});
    connect(b, "Beta", {caps, caps, {}, 2});
    connect(moderator, "Mod", {caps, caps, {}, 2});
    const auto ready = [&] {
        return a.extensions() & b.extensions() & moderator.extensions() & p::voice_extension;
    };
    ASSERT_TRUE(until(ready));
    const std::array members{a.session(), b.session()};
    const auto admin = moderator.session();
    const vimp::voice::Channel room{vimp::voice::Route::Private, 7};
    ASSERT_TRUE(server->set_voice_permissions(admin, {true, true, true}));
    ASSERT_TRUE(server->set_private_voice_room(7, members));
    EXPECT_FALSE(server->set_private_voice_room(0, members));
    EXPECT_FALSE(server->set_private_voice_room(7, std::array{admin, admin}));
    EXPECT_FALSE(server->set_private_voice_room(7, std::array{admin, UINT64_MAX}));
    EXPECT_FALSE(server->manage_voice_channel(admin, admin, room));
    EXPECT_FALSE(server->manage_voice_channel(admin, members[1], {}));
    EXPECT_TRUE(server->manage_voice_channel(admin, admin, {vimp::voice::Route::Radio, 7}));
    EXPECT_EQ(server->private_voice_members(7), std::set<std::uint64_t>(members.begin(), members.end()));
    a.enable_push_to_talk(true);
    a.press_to_talk(true);
    ASSERT_TRUE(a.send_voice({}, room));
    ASSERT_TRUE(until([&] { return heard == 1; }));
    {
        const NetworkImpairment loss(100, 0);
        ASSERT_TRUE(until([&] { return server->connection_count() == 0 &&
            a.state() == vimp::ClientState::WaitingToReconnect &&
            b.state() == vimp::ClientState::WaitingToReconnect &&
            moderator.state() == vimp::ClientState::WaitingToReconnect; }));
        EXPECT_FALSE(server->set_private_voice_room(7, std::array{admin}));
        ASSERT_TRUE(server->set_private_voice_room(7, std::array{members[0]}));
    }
    ASSERT_TRUE(until([&] { return ready() && a.state() == vimp::ClientState::Active &&
        b.state() == vimp::ClientState::Active && moderator.state() == vimp::ClientState::Active; }));
    EXPECT_EQ(server->private_voice_members(7), std::set<std::uint64_t>{members[0]});
    b.enable_push_to_talk(true);
    b.press_to_talk(true);
    ASSERT_TRUE(b.send_voice({}, room));
    ASSERT_TRUE(until([&] { return server->stats().voiceRejected == 1; }));
    ASSERT_TRUE(server->set_private_voice_room(7, {}));
    EXPECT_FALSE(server->manage_voice_channel(admin, admin, room));
    EXPECT_TRUE(server->release_private_voice_room(7));
    EXPECT_FALSE(server->release_private_voice_room(7));
    EXPECT_TRUE(server->manage_voice_channel(admin, admin, room));
}

TEST_F(NetworkTest, VoiceResumeRetainsModerationMembershipAndSequence) {
    vimp::MockGameAdapter world;
    world.initialize();
    const ResetServerOnExit reset{server};
    start(2, &world);
    server->enable_voice(100);
    vimp::Client a(network, logger), b(network, logger);
    int heard = 0;
    b.set_voice_sink([&](auto &) { ++heard; });
    constexpr auto caps = p::observation_capabilities | p::player_movement_capability | p::extension_capability;
    connect(a, "Alpha", {caps, caps, {}, 2});
    connect(b, "Beta", {caps, caps, {}, 2});
    ASSERT_TRUE(until([&] { return a.extensions() & b.extensions() & p::voice_extension; }));
    a.enable_push_to_talk(true);
    a.press_to_talk(true);
    const auto first = a.session(), second = b.session();
    const vimp::voice::Channel radio{vimp::voice::Route::Radio, 12};
    ASSERT_TRUE(server->set_voice_channel(first, radio));
    ASSERT_TRUE(server->set_voice_channel(second, radio));
    vimp::voice::Pcm samples{};
    samples[0] = 1000;
    ASSERT_TRUE(a.send_voice(samples, radio));
    ASSERT_TRUE(until([&] { return heard == 1; }));
    ASSERT_TRUE(b.mute_voice(first, true));
    ASSERT_TRUE(b.set_voice_gain(first, 0.5));
    ASSERT_TRUE(server->set_voice_permissions(first, {false, true, false}));
    ASSERT_TRUE(server->set_voice_permissions(second, {true, false, true}));
    {
        const NetworkImpairment loss(100, 0);
        ASSERT_TRUE(until([&] {
            return a.state() == vimp::ClientState::WaitingToReconnect &&
                   b.state() == vimp::ClientState::WaitingToReconnect &&
                   server->connection_count() == 0;
        }));
    }
    ASSERT_TRUE(until([&] { return a.extensions() & b.extensions() & p::voice_extension &&
                                    a.state() == vimp::ClientState::Active &&
                                    b.state() == vimp::ClientState::Active; }));
    ASSERT_EQ(a.session(), first);
    ASSERT_EQ(b.session(), second);
    EXPECT_FALSE(a.send_voice(samples, radio));
    a.enable_push_to_talk(true);
    a.press_to_talk(true);
    EXPECT_FALSE(server->manage_voice_channel(first, second, {}));
    EXPECT_TRUE(server->manage_voice_channel(second, second, radio));
    ASSERT_TRUE(a.send_voice(samples, radio));
    ASSERT_TRUE(until([&] { return server->stats().voiceRejected == 1; }));
    ASSERT_TRUE(server->set_voice_permissions(first, {}));
    ASSERT_TRUE(a.send_voice(samples, radio));
    until([] { return false; }, 100ms);
    EXPECT_EQ(server->stats().voiceSent, 1u);
    ASSERT_TRUE(server->set_voice_permissions(second, {}));
    ASSERT_TRUE(a.send_voice(samples, radio));
    ASSERT_TRUE(until([&] { return server->stats().voiceSent == 2; }));
    EXPECT_FALSE(until([&] { return heard > 1; }, 100ms));
    ASSERT_TRUE(b.mute_voice(first, false));
    b.set_voice_sink([&](const auto &frame) {
        EXPECT_EQ(frame.sequence, 5u);
        EXPECT_EQ(frame.samples[0], 500);
        ++heard;
    });
    ASSERT_TRUE(a.send_voice(samples, radio));
    EXPECT_TRUE(until([&] { return heard == 2; }));
}

TEST_F(NetworkTest, ResumePreservesTheAuthoritativeDriverAndRestartsInputSequencing) {
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto vehicle = world.spawn_entity({1, 0, 0}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(vehicle);
    start(1, &world, vehicle);
    vimp::Client driver(network, logger);
    const auto capabilities = p::world_capabilities | p::vehicle_seating_capability;
    connect(driver, "Driver", {capabilities, capabilities, {}, 2});
    ASSERT_TRUE(until([&] { return driver.player_entity() == vehicle; }));
    const auto session = driver.session();
    const auto rosterRevision = server->player_roster().revision;
    ASSERT_TRUE(driver.move(vimp::MoveDirection::East));
    ASSERT_TRUE(until([&] {
        return driver.prediction() && driver.prediction()->acknowledged() == 1;
    }));
    const auto position = world.position(*vehicle);
    ASSERT_TRUE(position);
    {
        const NetworkImpairment loss(100, 0);
        ASSERT_TRUE(until([&] {
            return driver.state() == vimp::ClientState::WaitingToReconnect &&
                   server->connection_count() == 0;
        }));
    }
    ASSERT_TRUE(until([&] { return driver.state() == vimp::ClientState::Active; }));
    EXPECT_EQ(driver.session(), session);
    EXPECT_EQ(server->stats().sessions, 1U);
    EXPECT_EQ(server->player_roster().revision, rosterRevision);
    EXPECT_EQ(driver.vehicle(), vehicle);
    EXPECT_EQ(driver.vehicle_seat(), p::driver_seat);
    EXPECT_EQ(world.position(*vehicle), position);
    ASSERT_TRUE(driver.prediction());
    EXPECT_EQ(driver.prediction()->acknowledged(), 0U);
    ASSERT_TRUE(driver.move(vimp::MoveDirection::East));
    ASSERT_TRUE(until([&] { return driver.prediction()->acknowledged() == 1; }));
    EXPECT_NE(world.position(*vehicle), position);
    EXPECT_EQ(world.entities().size(), 2U);
    driver.disconnect();
    ASSERT_TRUE(until([&] { return driver.state() == vimp::ClientState::Closed; }));
    EXPECT_EQ(server->player_count(), 0U);
    EXPECT_EQ(world.entities().size(), 1U);
}

TEST_F(NetworkTest, ResumeRejectsWrongAndReplayedCredentialsAndExpiresReservations) {
    start(1);
    const auto answer = [&](Raw &connection) -> std::optional<p::Packet> {
        std::optional<p::Packet> result;
        EXPECT_TRUE(until([&] {
            SteamNetworkingMessage_t *rawMessage = nullptr;
            while (network.sockets().ReceiveMessagesOnConnection(connection.handle, &rawMessage, 1) >
                   0) {
                const vimp::MessagePtr message(rawMessage);
                const auto packet = p::decode({static_cast<const std::uint8_t *>(message->m_pData),
                                               static_cast<std::size_t>(message->m_cbSize)});
                if (packet && (std::holds_alternative<p::ServerWelcome>(*packet) ||
                               std::holds_alternative<p::Error>(*packet))) {
                    result = *packet;
                    return true;
                }
            }
            return false;
        }));
        return result;
    };
    auto original = raw();
    raw_ready(*original);
    constexpr auto caps = p::base_capabilities | p::resume_session_capability;
    ASSERT_TRUE(network.send(original->handle, p::ClientHello{1, "Resume", caps, caps}));
    const auto initial = answer(*original);
    ASSERT_TRUE(initial && std::holds_alternative<p::ServerWelcome>(*initial));
    const auto welcome = std::get<p::ServerWelcome>(*initial);
    ASSERT_TRUE(welcome.resumeToken);
    original.reset();
    ASSERT_TRUE(until([&] { return server->connection_count() == 0; }));
    EXPECT_EQ(server->player_count(), 1U);

    const auto denied = [&](const p::ResumeToken &token, std::uint64_t nonce) {
        auto candidate = raw();
        raw_ready(*candidate);
        EXPECT_TRUE(network.send(candidate->handle, p::ClientResume{welcome.session, nonce, token}));
        const auto result = answer(*candidate);
        ASSERT_TRUE(result && std::holds_alternative<p::Error>(*result));
        EXPECT_EQ(std::get<p::Error>(*result).code, p::ErrorCode::ResumeUnavailable);
        EXPECT_EQ(server->connection_count(), 0U);
        EXPECT_EQ(server->player_count(), 1U);
    };
    auto wrong = *welcome.resumeToken;
    wrong.front() ^= 1;
    denied(wrong, 2);

    auto replacement = raw();
    raw_ready(*replacement);
    ASSERT_TRUE(network.send(replacement->handle, p::ClientResume{welcome.session, 3, *welcome.resumeToken}));
    const auto resumed = answer(*replacement);
    ASSERT_TRUE(resumed && std::holds_alternative<p::ServerWelcome>(*resumed));
    const auto renewed = std::get<p::ServerWelcome>(*resumed);
    EXPECT_EQ(renewed.session, welcome.session);
    EXPECT_EQ(renewed.nonce, 3U);
    ASSERT_TRUE(renewed.resumeToken);
    EXPECT_TRUE(renewed.resumeToken != welcome.resumeToken);
    replacement.reset();
    ASSERT_TRUE(until([&] { return server->connection_count() == 0; }));

    // The previous credential still works if the replacement welcome was never confirmed.
    replacement = raw();
    raw_ready(*replacement);
    ASSERT_TRUE(network.send(replacement->handle, p::ClientResume{welcome.session, 4, *welcome.resumeToken}));
    const auto recovered = answer(*replacement);
    ASSERT_TRUE(recovered && std::holds_alternative<p::ServerWelcome>(*recovered));
    const auto messages = server->stats().receivedMessages;
    ASSERT_TRUE(network.send(replacement->handle, p::Ping{welcome.session, 1}));
    ASSERT_TRUE(until([&] { return server->stats().receivedMessages > messages; }));
    replacement.reset();
    ASSERT_TRUE(until([&] { return server->connection_count() == 0; }));
    denied(*welcome.resumeToken, 5);
    ASSERT_TRUE(until([&] { return server->player_count() == 0; }, 9s));
    EXPECT_EQ(server->stats().disconnections, 1U);
}
TEST_F(NetworkTest, VehicleSeatsAndMovementRecoverAfterABriefTransportOutage) {
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto vehicle = world.spawn_entity({1, 0, 0}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(vehicle);
    start(4, &world, vehicle);
    vimp::Client driver(network, logger), passenger(network, logger), observer(network, logger);
    constexpr auto capabilities = dynamicVehicleCapabilities;
    connect(driver, "Driver", {capabilities, capabilities});
    connect(passenger, "Passenger", {capabilities, capabilities});
    connect(observer, "Observer");
    ASSERT_TRUE(until([&] { return driver.prediction() && passenger.prediction() && observer.latest_snapshot(); }));
    ASSERT_TRUE(vehicle_action(driver, p::VehicleActionKind::EnterDriver,
                               p::VehicleActionStatus::Applied, *vehicle));
    const auto driverSession = driver.session();
    const auto passengerSession = passenger.session();
    const auto observerSession = observer.session();
    const auto avatar = passenger.player_entity();
    ASSERT_TRUE(avatar);
    const auto observesVehicleAt = [&](double x) {
        const auto view = observer.render_world(vimp::Clock::now());
        if (!view)
            return false;
        const auto entry = std::ranges::find(view->entities, *vehicle, &vimp::Entity::id);
        return entry != view->entities.end() && entry->kind == vimp::EntityKind::Vehicle &&
               entry->position == vimp::Position{x, 0, 0};
    };
    ASSERT_TRUE(observesVehicleAt(1.0));

    {
        NetworkImpairment outage(100, 0);
        ASSERT_TRUE(passenger.request_vehicle(p::VehicleActionKind::EnterPassenger, *vehicle));
        ASSERT_TRUE(driver.move(vimp::MoveDirection::East));
        const auto end = vimp::Clock::now() + 120ms;
        ASSERT_TRUE(until([&] { return vimp::Clock::now() >= end; }));
        EXPECT_FALSE(passenger.vehicle_action_result());
        EXPECT_EQ(world.position(*vehicle), (vimp::Position{1, 0, 0}));
        EXPECT_TRUE(observesVehicleAt(1.0));
    }

    NetworkImpairment delayed(0, 40);
    ASSERT_TRUE(until([&] {
        const auto &view = passenger.latest_snapshot();
        return passenger.vehicle() == vehicle && driver.prediction() &&
               driver.prediction()->authoritative() == vimp::MotionPoint{1500, 0, 0} && view &&
               std::ranges::find(view->entities, p::EntityPosition{*avatar, 1500, 0, 0}) !=
                   view->entities.end() && observesVehicleAt(1.5);
    }));
    EXPECT_EQ(passenger.vehicle_seat(), p::driver_seat + 1);
    ASSERT_TRUE(vehicle_action(passenger, p::VehicleActionKind::Exit, p::VehicleActionStatus::Applied));
    ASSERT_TRUE(passenger.move(vimp::MoveDirection::North));
    ASSERT_TRUE(until([&] {
        return passenger.prediction() &&
               passenger.prediction()->authoritative() == vimp::MotionPoint{2500, 250, 0};
    }));
    EXPECT_EQ(world.position(*vehicle), (vimp::Position{1.5, 0, 0}));
    EXPECT_EQ(passenger.player_entity(), avatar);
    EXPECT_EQ(driver.session(), driverSession);
    EXPECT_EQ(passenger.session(), passengerSession);
    EXPECT_EQ(observer.session(), observerSession);
    EXPECT_EQ(server->player_count(), 3);
}
TEST_F(NetworkTest, TwoClientsReceiveTheSameAuthoritativeUpdates) {
    vimp::MockGameAdapter world;
    world.initialize();
    start(32, &world);
    vimp::Client one(network, logger), two(network, logger);
    connect(one, "One");
    connect(two, "Two");
    ASSERT_TRUE(until([&] { return one.latest_snapshot() && two.latest_snapshot(); }));
    EXPECT_NE(one.session(), two.session());
    EXPECT_EQ(one.latest_snapshot()->session, one.session());
    EXPECT_EQ(two.latest_snapshot()->session, two.session());
    const auto initial = one.latest_snapshot()->sequence;
    ASSERT_TRUE(world.update_entity(1, {-1.5, 2.25, 3.5}));
    const std::vector<p::EntityPosition> expected{{1, -1500, 2250, 3500}};
    ASSERT_TRUE(until([&] {
        return one.latest_snapshot()->entities == expected &&
               two.latest_snapshot()->entities == expected;
    }));
    EXPECT_GT(one.latest_snapshot()->sequence, initial);
    one.disconnect();
    ASSERT_TRUE(until([&] { return one.state() == vimp::ClientState::Closed; }));
    one.connect("127.0.0.1", config.port, "OneAgain");
    EXPECT_FALSE(one.latest_snapshot());
    ASSERT_TRUE(until([&] { return one.latest_snapshot().has_value(); }));
    EXPECT_EQ(one.latest_snapshot()->entities, expected);
}

TEST_F(NetworkTest, StaticWorldSendsFewerFramesAndSharesEncodingWithOlderClients) {
    vimp::MockGameAdapter world(false, p::max_world_entities);
    world.initialize();
    for (std::size_t i = 0; i < p::max_world_entities; ++i)
        ASSERT_TRUE(world.spawn_entity({static_cast<double>(i), 0, 0}));
    start(32, &world);
    vimp::Client current(network, logger), previous(network, logger);
    connect(current, "Current", {p::observation_capabilities, p::base_capabilities});
    constexpr auto previousCapabilities = p::observation_capabilities & ~p::idle_world_capability;
    connect(previous, "Previous", {previousCapabilities, previousCapabilities});
    ASSERT_TRUE(until([&] { return current.latest_snapshot() && previous.latest_snapshot(); }));
    ASSERT_EQ(current.latest_snapshot()->entities.size(), p::max_world_entities);
    ASSERT_NE(current.capabilities() & p::idle_world_capability, 0U);
    ASSERT_EQ(previous.capabilities() & p::idle_world_capability, 0U);

    const auto baseline = server->stats();
    auto currentSequence = current.latest_snapshot()->sequence;
    auto previousSequence = previous.latest_snapshot()->sequence;
    int currentFrames = 0, previousFrames = 0;
    ASSERT_TRUE(until(
        [&] {
            if (current.latest_snapshot()->sequence != currentSequence) {
                currentSequence = current.latest_snapshot()->sequence;
                ++currentFrames;
            }
            if (previous.latest_snapshot()->sequence != previousSequence) {
                previousSequence = previous.latest_snapshot()->sequence;
                ++previousFrames;
            }
            return previousFrames == 10;
        },
        4000ms));
    EXPECT_GE(currentFrames, 1);
    EXPECT_LE(currentFrames, 3);
    const auto &active = server->stats();
    constexpr auto fragmentsPerWorld =
        (p::max_world_entities + p::world_fragment_capacity - 1) / p::world_fragment_capacity;
    constexpr auto bytesPerWorld =
        fragmentsPerWorld * (p::header_size + p::world_fragment_header_size) +
        p::max_world_entities * p::world_entity_size;
    EXPECT_GE(active.worldFragmentsEncoded - baseline.worldFragmentsEncoded,
              10 * fragmentsPerWorld);
    EXPECT_GE(active.worldFragmentsSent - baseline.worldFragmentsSent, 11 * fragmentsPerWorld);
    EXPECT_LT(active.worldFragmentsEncoded - baseline.worldFragmentsEncoded,
              active.worldFragmentsSent - baseline.worldFragmentsSent);
    EXPECT_GE(active.worldFragmentBytes - baseline.worldFragmentBytes, 11 * bytesPerWorld);

    ASSERT_TRUE(world.update_entity(1, {7.5, 0, 0}));
    ASSERT_TRUE(until([&] { return previous.latest_snapshot()->entities.front().xMm == 7500; }));
    const auto changed = previous.latest_snapshot()->sequence;
    ASSERT_TRUE(until([&] { return current.latest_snapshot()->entities.front().xMm == 7500; }));
    EXPECT_EQ(current.latest_snapshot()->sequence, changed);
}

TEST_F(NetworkTest, CompressesFragmentsForNegotiatedClientsOnly) {
    config.snapshotRateHz = 1;
    vimp::MockGameAdapter world;
    world.initialize();
    const auto firstFrame = [&](vimp::ConnectOptions options) {
        start(32, &world);
        vimp::Client observer(network, logger);
        connect(observer, "Observer", options);
        EXPECT_TRUE(until([&] { return observer.latest_snapshot().has_value(); }));
        const auto positions = observer.latest_snapshot()
                                   ? observer.latest_snapshot()->entities
                                   : std::vector<p::EntityPosition>{};
        const auto bytes = server->stats().worldFragmentBytes;
        const auto negotiated = observer.capabilities();
        observer.disconnect();
        EXPECT_TRUE(until([&] { return observer.state() == vimp::ClientState::Closed; }));
        clients.clear();
        server->stop();
        return std::tuple{positions, bytes, negotiated};
    };
    const auto [originalPositions, originalBytes, originalCapabilities] =
        firstFrame({p::observation_capabilities, p::base_capabilities});
    const auto [compressedPositions, compressedBytes, compressedCapabilities] = firstFrame({});
    ASSERT_FALSE(originalPositions.empty());
    EXPECT_EQ(compressedPositions, originalPositions);
    EXPECT_EQ(originalCapabilities & p::compressed_world_capability, 0U);
    EXPECT_NE(compressedCapabilities & p::compressed_world_capability, 0U);
    EXPECT_LT(compressedBytes, originalBytes);
    RecordProperty("original_bytes", std::to_string(originalBytes));
    RecordProperty("compressed_bytes", std::to_string(compressedBytes));
}

TEST_F(NetworkTest, LateObserverReceivesAnEmptyWorldAtTheNextScheduledTick) {
    vimp::MockGameAdapter world(false);
    world.initialize();
    start(32, &world);
    vimp::Client current(network, logger), late(network, logger);
    connect(current, "Current");
    ASSERT_TRUE(until([&] { return current.latest_snapshot().has_value(); }));
    EXPECT_TRUE(current.latest_snapshot()->entities.empty());
    const auto initial = current.latest_snapshot()->sequence;
    connect(late, "Late");
    ASSERT_TRUE(until([&] { return late.latest_snapshot().has_value(); }));
    EXPECT_TRUE(late.latest_snapshot()->entities.empty());
    EXPECT_GT(late.latest_snapshot()->sequence, initial);
    EXPECT_LT(late.latest_snapshot()->sequence, initial + 5);
    EXPECT_EQ(current.latest_snapshot()->sequence, initial);
}
// ROCLIC

TEST_F(NetworkTest, SavesWorldBytesAndRecoversFromALostDeltaBaseline) {
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false, 24);
    world.initialize();
    const ResetServerOnExit cleanup{server};
    std::vector<vimp::EntityId> ids;
    for (int index = 0; index < 24; ++index) {
        const auto id = world.spawn_entity({index + 0.123, -2.369, 5.021}, vimp::EntityKind::Object);
        ASSERT_TRUE(id);
        ids.push_back(*id);
    }
    start(32, &world);
    vimp::Client client(network, logger);
    connect(client);
    ASSERT_TRUE(until([&] { return client.latest_snapshot().has_value(); }));
    ASSERT_NE(client.capabilities() & p::world_delta_capability, 0U);
    const auto session = client.session();
    const auto hasPosition = [&](std::size_t index, std::int32_t xMm) {
        const auto &entities = client.latest_snapshot()->entities;
        const auto position = std::ranges::find(entities, ids[index], &p::EntityPosition::id);
        return position != entities.end() && position->xMm == xMm;
    };
    ASSERT_TRUE(world.update_entity(ids.front(), {30.125, -2.369, 5.021}));
    ASSERT_TRUE(until([&] { return hasPosition(0, 30125); }));
    const auto measured = server->stats();
    ASSERT_EQ(measured.worldDeltasSent, 1U);
    EXPECT_EQ(measured.worldDeltaBytes, p::world_delta_header_size + p::world_delta_update_size);
    EXPECT_LT(measured.worldDeltaBytes, measured.worldDeltaFullBytes);
    RecordProperty("delta_bytes", std::to_string(measured.worldDeltaBytes));
    RecordProperty("full_bytes", std::to_string(measured.worldDeltaFullBytes));

    const auto prior = client.latest_snapshot()->sequence;
    {
        const NetworkImpairment loss(100, 0);
        // Eleven changed positions exceed a delta's packet budget and force a new full frame.
        for (std::size_t index = 1; index <= 11; ++index)
            ASSERT_TRUE(world.update_entity(ids[index], {40.125, -2.369, 5.021}));
        ASSERT_TRUE(until([&] {
            return server->stats().worldFragmentsSent >= measured.worldFragmentsSent + 3;
        }));
        // The transport can send enqueued fragments asynchronously after server.poll().
        const auto dropUntil = vimp::Clock::now() + 120ms;
        ASSERT_TRUE(until([&] { return vimp::Clock::now() >= dropUntil; }));
        ASSERT_EQ(client.latest_snapshot()->sequence, prior);
    }
    const auto deltasBeforeRecovery = server->stats().worldDeltasSent;
    const auto restoredAt = vimp::Clock::now();
    ASSERT_TRUE(world.update_entity(ids.back(), {50.125, -2.369, 5.021}));
    ASSERT_TRUE(until([&] { return client.missing_world_baselines() >= 1; }))
        << "new deltas=" << server->stats().worldDeltasSent - deltasBeforeRecovery
        << " latest sequence=" << client.latest_snapshot()->sequence << " error=" << client.error();
    ASSERT_EQ(client.latest_snapshot()->sequence, prior);
    ASSERT_TRUE(until([&] { return hasPosition(1, 40125) && hasPosition(23, 50125); }));
    EXPECT_EQ(client.state(), vimp::ClientState::Active);
    EXPECT_EQ(client.session(), session);
    EXPECT_EQ(client.latest_snapshot()->entities.size(), ids.size());
    const auto recovery = std::chrono::duration_cast<std::chrono::milliseconds>(
        vimp::Clock::now() - restoredAt);
    RecordProperty("recovery_ms", std::to_string(recovery.count()));
}

TEST_F(NetworkTest, UsesDeltasOnlyForNegotiatedClientsWithinTheSameInterestView) {
    config.interestRadius = 20;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false, 24);
    world.initialize();
    const ResetServerOnExit cleanup{server};
    const auto moving = world.spawn_entity({2, 0, 0}, vimp::EntityKind::Vehicle);
    const auto distant = world.spawn_entity({100, 0, 0}, vimp::EntityKind::Object);
    ASSERT_TRUE(moving && distant);
    for (int index = 0; index < 12; ++index)
        ASSERT_TRUE(world.spawn_entity({4.68 + index, -1.37, 0.75}, vimp::EntityKind::Object));
    start(32, &world);
    vimp::Client current(network, logger), compatible(network, logger);
    connect(current, "Current");
    constexpr auto oldCapabilities = p::observation_capabilities | p::compressed_world_capability;
    connect(compatible, "Compatible", {oldCapabilities, oldCapabilities});
    ASSERT_TRUE(until([&] { return current.latest_snapshot() && compatible.latest_snapshot(); }));
    ASSERT_NE(current.capabilities() & p::world_delta_capability, 0U);
    ASSERT_EQ(compatible.capabilities() & p::world_delta_capability, 0U);
    ASSERT_EQ(current.latest_snapshot()->entities.size(), 13U);
    EXPECT_EQ(current.latest_snapshot()->entities, compatible.latest_snapshot()->entities);
    const auto before = server->stats();
    EXPECT_TRUE(world.update_entity(*moving, {3, 0, 0}));
    EXPECT_TRUE(world.update_entity(*distant, {101, 0, 0}));
    ASSERT_TRUE(until([&] {
        const auto moved = p::EntityPosition{*moving, 3000, 0, 0};
        return std::ranges::find(current.latest_snapshot()->entities, moved) !=
                   current.latest_snapshot()->entities.end() &&
               std::ranges::find(compatible.latest_snapshot()->entities, moved) !=
                   compatible.latest_snapshot()->entities.end();
    }));
    EXPECT_EQ(current.latest_snapshot()->entities, compatible.latest_snapshot()->entities);
    EXPECT_EQ(server->stats().worldDeltasSent - before.worldDeltasSent, 1U);
    EXPECT_GT(server->stats().worldFragmentsSent, before.worldFragmentsSent);
}

TEST_F(NetworkTest, LegacyCapabilitiesConnectWithoutReceivingSnapshots) {
    vimp::MockGameAdapter world;
    world.initialize();
    start(32, &world);
    vimp::Client legacy(network, logger), current(network, logger);
    connect(legacy, "Legacy", {p::base_capabilities, p::base_capabilities});
    connect(current, "Current");
    ASSERT_TRUE(until([&] { return current.latest_snapshot().has_value(); }));
    const auto initial = current.latest_snapshot()->sequence;
    ASSERT_TRUE(until([&] { return current.latest_snapshot()->sequence >= initial + 2; }));
    EXPECT_EQ(legacy.state(), vimp::ClientState::Active);
    EXPECT_EQ(legacy.capabilities(), p::base_capabilities);
    EXPECT_FALSE(legacy.latest_snapshot());
}

TEST_F(NetworkTest, ClientCannotPublishWorldPositions) {
    start();
    auto connection = raw();
    raw_ready(*connection);
    ASSERT_TRUE(network.send(connection->handle, p::ClientHello{1, "Raw"}));
    ASSERT_TRUE(until([&] { return server->player_count() == 1; }));
    const auto packet = p::encode(p::PositionSnapshot{1, 1000, {{1, 250, 0, 0}}});
    ASSERT_EQ(network.sockets().SendMessageToConnection(
                  connection->handle, packet.data(), static_cast<std::uint32_t>(packet.size()),
                  k_nSteamNetworkingSend_UnreliableNoNagle, nullptr),
              k_EResultOK);
    ASSERT_TRUE(until([&] { return server->stats().invalidPackets == 1; }));
    EXPECT_EQ(server->player_count(), 0);
}

TEST_F(NetworkTest, MixedClientsRecoverAuthoritativePositionsAfterReplacementDuringLoss) {
    config.snapshotRateHz = 20;
    config.interestRadius = 20;
    vimp::MockGameAdapter world(false, 24);
    world.initialize();
    const ResetServerOnExit cleanup{server};
    const auto moving = world.spawn_entity({1, 0, 0}, vimp::EntityKind::Object);
    const auto removed = world.spawn_entity({2, 0, 0}, vimp::EntityKind::Object);
    ASSERT_TRUE(moving && removed);
    for (int i = 0; i < 12; ++i)
        ASSERT_TRUE(world.spawn_entity({3.0 + i, 0, 0}, vimp::EntityKind::Object));
    start(32, &world);
    vimp::Client current(network, logger), compatible(network, logger);
    connect(current, "Current");
    constexpr auto legacy = p::observation_capabilities | p::compressed_world_capability;
    connect(compatible, "Compatible", {legacy, legacy});
    const auto truth = [&] {
        std::vector<p::EntityPosition> positions;
        const auto entities = vimp::capture_world(world.entities()).value();
        for (const auto &entity : entities)
            positions.push_back(entity.position);
        return positions;
    };
    const auto matches = [&](const auto &expected) {
        return current.latest_snapshot() && compatible.latest_snapshot() &&
               current.latest_snapshot()->entities == expected &&
               compatible.latest_snapshot()->entities == expected;
    };
    const auto before = truth();
    ASSERT_TRUE(until([&] { return matches(before); }));
    ASSERT_NE(current.capabilities() & p::world_delta_capability, 0U);
    ASSERT_EQ(compatible.capabilities() & p::world_delta_capability, 0U);
    const auto sent = server->stats().worldDeltasSent;
    {
        NetworkImpairment outage(100, 0);
        ASSERT_TRUE(world.update_entity(*moving, {-1.25, 2.5, 0}));
        ASSERT_TRUE(world.despawn_entity(*removed));
        const auto replacement = world.spawn_entity({-3, 1, 0}, vimp::EntityKind::Object);
        ASSERT_TRUE(replacement);
        ASSERT_NE(*removed, *replacement);
        const auto end = vimp::Clock::now() + 180ms;
        ASSERT_TRUE(until([&] { return vimp::Clock::now() >= end; }));
        ASSERT_TRUE(matches(before));
    }
    const auto after = truth();
    ASSERT_NE(before, after);
    ASSERT_TRUE(until([&] { return matches(after); }));
    ASSERT_TRUE(world.update_entity(*moving, {-2, 3, 0}));
    const auto next = truth();
    ASSERT_TRUE(until([&] { return matches(next); }));
    EXPECT_GT(server->stats().worldDeltasSent, sent);
    EXPECT_EQ(server->player_count(), 2U);
}

TEST_F(NetworkTest, ResolvesSnapshotLossWithTheNextFullUpdate) {
    vimp::MockGameAdapter world;
    world.initialize();
    start(32, &world);
    vimp::Client client(network, logger);
    connect(client);
    ASSERT_TRUE(until([&] { return client.latest_snapshot().has_value(); }));
    const auto initial = client.latest_snapshot()->sequence;
    {
        NetworkImpairment impairment(100, 0);
        ASSERT_TRUE(world.update_entity(1, {7.5, 0, 0}));
        const auto resume = vimp::Clock::now() + 260ms;
        ASSERT_TRUE(until([&] { return vimp::Clock::now() >= resume; }));
        EXPECT_EQ(client.latest_snapshot()->entities.front().xMm, 0);
    }
    const auto restored = vimp::Clock::now();
    ASSERT_TRUE(until([&] { return client.latest_snapshot()->entities.front().xMm == 7500; }));
    RecordProperty("world_recovery_ms", std::to_string(
        std::chrono::duration<double, std::milli>(vimp::Clock::now() - restored).count()));
    EXPECT_GT(client.latest_snapshot()->sequence, initial + 1);
    EXPECT_EQ(client.state(), vimp::ClientState::Active);
}

TEST_F(NetworkTest, ClientsFollowEntityCreationDestructionAndSlotReuse) {
    vimp::MockGameAdapter world;
    world.initialize();
    start(32, &world);
    vimp::Client client(network, logger);
    connect(client);
    const auto sees = [&client](vimp::EntityId id) {
        const auto &latest = client.latest_snapshot();
        return latest && std::ranges::any_of(latest->entities,
                                             [id](const auto &entry) { return entry.id == id; });
    };
    const auto initial = world.spawn_entity({3, 0, 0});
    ASSERT_TRUE(initial);
    ASSERT_TRUE(until([&] { return sees(*initial); }));
    ASSERT_TRUE(world.despawn_entity(*initial));
    ASSERT_TRUE(until([&] { return !sees(*initial); }));
    const auto replacement = world.spawn_entity({-6, 0, 0});
    ASSERT_TRUE(replacement);
    EXPECT_NE(*initial, *replacement);
    ASSERT_TRUE(until([&] { return sees(*replacement); }));
    EXPECT_FALSE(sees(*initial));
}

TEST_F(NetworkTest, PredictsLocallyAndConvergesToTheAuthoritativePlayerPosition) {
    vimp::MockGameAdapter world;
    world.initialize();
    start(32, &world);
    vimp::Client player(network, logger), observer(network, logger);
    const auto options = p::observation_capabilities | p::player_movement_capability;
    connect(player, "Player", {options, options});
    connect(observer, "Observer");
    ASSERT_TRUE(until([&] {
        const auto scene = player.render_buffered_world(vimp::Clock::now());
        return player.player_entity() && observer.latest_snapshot() && scene &&
               std::ranges::find(scene->entities, *player.player_entity(), &vimp::Entity::id) !=
                   scene->entities.end();
    }));
    const auto id = *player.player_entity();
    ASSERT_TRUE(player.move(vimp::MoveDirection::East));
    ASSERT_TRUE(player.move(vimp::MoveDirection::North));
    EXPECT_EQ(player.prediction()->predicted(), (vimp::MotionPoint{250, 250, 0}));
    EXPECT_EQ(player.prediction()->acknowledged(), 0U);
    const auto predictedScene = player.render_buffered_world(vimp::Clock::now());
    ASSERT_TRUE(predictedScene);
    const auto local = std::ranges::find(predictedScene->entities, id, &vimp::Entity::id);
    ASSERT_NE(local, predictedScene->entities.end());
    EXPECT_EQ(local->position, (vimp::Position{0.25, 0.25, 0}));
    EXPECT_EQ(world.position(id), vimp::Position{});
    ASSERT_TRUE(until([&] { return player.prediction()->acknowledged() == 2; }));
    EXPECT_EQ(player.prediction()->predicted(), player.prediction()->authoritative());
    EXPECT_EQ(world.position(id), (vimp::Position{0.25, 0.25, 0}));
    ASSERT_TRUE(until([&] {
        return std::ranges::find(observer.latest_snapshot()->entities,
                                 p::EntityPosition{id, 250, 250, 0}) !=
               observer.latest_snapshot()->entities.end();
    }));
    player.disconnect();
    ASSERT_TRUE(until([&] { return player.state() == vimp::ClientState::Closed; }));
    EXPECT_FALSE(world.position(id));
}

TEST(ClientAdapter, LocalCameraAndListenerTargetIsOwnedAndRejectsAmbiguousViews) {
    std::array entities{vimp::Entity{5, {1, 2, 3}, vimp::EntityKind::Player},
                        vimp::Entity{7, {4, 5, 6}, vimp::EntityKind::Vehicle}};
    vimp::ClientFrame view{1, entities, 5, {}, p::no_vehicle_seat, {}, {}, {}};
    const auto walker = view.local_target();
    ASSERT_TRUE(walker);
    entities[0].position.x = 9;
    EXPECT_EQ(walker->position.x, 1);
    view.vehicle = 7;
    EXPECT_FALSE(view.local_target());
    for (const auto seat : {p::driver_seat, p::max_passenger_seats}) {
        view.seat = seat;
        const auto target = view.local_target();
        ASSERT_TRUE(target);
        EXPECT_EQ(target->id, 7u);
        EXPECT_EQ(target->position, entities[1].position);
    }
    entities[1].vehicle.yaw = 36000;
    EXPECT_FALSE(view.local_target());
    entities[1].vehicle.yaw = 0;
    entities[1].position.x = std::numeric_limits<double>::infinity();
    EXPECT_FALSE(view.local_target());
    entities[1].position.x = 4;
    entities[0] = entities[1];
    EXPECT_FALSE(view.local_target());
    view.entities = view.entities.first(1);
    view.vehicle = 9;
    EXPECT_FALSE(view.local_target());
    view.vehicle.reset();
    view.player = 7;
    view.seat = p::no_vehicle_seat;
    EXPECT_FALSE(view.local_target());
    view.player.reset();
    EXPECT_FALSE(view.local_target());
}

TEST_F(NetworkTest, ClientAdapterReceivesBoundedViewsAndSubmitsOnlyValidIntent) {
    struct Display final : vimp::IClientAdapter {
        vimp::MoveDirection direction = static_cast<vimp::MoveDirection>(255);
        unsigned reads = 0;
        bool ready = false;
        std::optional<vimp::MoveDirection> movement() override {
            ++reads;
            return direction;
        }
        void present(const vimp::ClientFrame &frame) override {
            ASSERT_LE(frame.entities.size(), p::max_world_entities);
            const auto target = frame.local_target();
            ready = target && target->id == frame.player &&
                    frame.sequence && frame.player && !frame.vehicle && frame.dayMs == 1234 &&
                    frame.weather == (p::Weather{p::WeatherKind::Rain, 25}) &&
                    frame.environment == p::Environment{} &&
                    std::ranges::any_of(frame.entities, [&](const auto &entity) {
                        return frame.player == entity.id && entity.kind == vimp::EntityKind::Player;
                    });
        }
    } display;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit cleanup{server};
    start(1, &world);
    ASSERT_TRUE(server->set_world_clock(1234, 0));
    ASSERT_TRUE(server->set_weather({p::WeatherKind::Rain, 25}));
    vimp::Client player(network, logger);
    EXPECT_FALSE(player.sample_movement(display));
    EXPECT_FALSE(player.present(display, vimp::Clock::now()));
    EXPECT_EQ(display.reads, 0u);
    vimp::ConnectOptions options;
    options.requestedCapabilities |= p::player_movement_capability;
    connect(player, "Player", options);
    ASSERT_TRUE(until([&] { return player.present(display, vimp::Clock::now()) && display.ready; }));
    EXPECT_FALSE(player.sample_movement(display));
    EXPECT_EQ(display.reads, 1u);
    EXPECT_EQ(player.prediction()->next_sequence(), 1u);
    display.direction = vimp::MoveDirection::East;
    ASSERT_TRUE(player.sample_movement(display));
    ASSERT_TRUE(until([&] { return player.prediction()->acknowledged() == 1; }));
    EXPECT_EQ(world.position(*player.player_entity()), (vimp::Position{0.25, 0, 0}));
}

TEST_F(NetworkTest, ReplicatesAuthoritativeMovementThroughAnAlternateWorldAdapter) {
    SingleEntityWorld world;
    world.initialize();
    const ResetServerOnExit cleanup{server};
    start(2, &world);
    vimp::Client player(network, logger), observer(network, logger);
    constexpr auto movement = p::observation_capabilities | p::player_movement_capability;
    connect(player, "Player", {movement, movement});
    connect(observer, "Observer");
    ASSERT_TRUE(until([&] { return player.player_entity() && observer.latest_snapshot(); }));
    const auto id = *player.player_entity();
    ASSERT_EQ(id, 42U);
    EXPECT_EQ(world.position(id), vimp::Position{});

    ASSERT_TRUE(player.move(vimp::MoveDirection::East));
    ASSERT_TRUE(until([&] {
        return player.prediction()->acknowledged() == 1 &&
               std::ranges::find(observer.latest_snapshot()->entities,
                                 p::EntityPosition{id, 250, 0, 0}) !=
                   observer.latest_snapshot()->entities.end();
    }));
    EXPECT_EQ(world.position(id), (vimp::Position{0.25, 0, 0}));

    player.disconnect();
    ASSERT_TRUE(until([&] {
        return player.state() == vimp::ClientState::Closed &&
               observer.latest_snapshot()->entities.empty();
    }));
    EXPECT_TRUE(world.entities().empty());
}

TEST_F(NetworkTest, ObserverCannotSendMovementWithoutAPlayerAssignment) {
    vimp::MockGameAdapter world;
    world.initialize();
    start(32, &world);
    auto connection = raw();
    raw_ready(*connection);
    ASSERT_TRUE(network.send(connection->handle, p::ClientHello{1, "Observer"}));
    ASSERT_TRUE(until([&] { return server->player_count() == 1; }));
    ASSERT_TRUE(network.send(connection->handle, p::MoveInput{1, 1, vimp::MoveDirection::East}));
    ASSERT_TRUE(until([&] { return server->stats().invalidPackets == 1; }));
    EXPECT_EQ(world.position(1), vimp::Position{});
}
TEST_F(NetworkTest, VehicleControlIsExclusiveAndKeepsServerPositionAcrossDrivers) {
    vimp::MockGameAdapter world;
    world.initialize();
    const auto vehicle = world.spawn_entity({-4, 3, 0}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(vehicle);
    start(32, &world, vehicle);
    vimp::Client driver(network, logger), other(network, logger);
    constexpr auto vehicleCapabilities = p::world_capabilities;
    connect(driver, "FirstDriver", {vehicleCapabilities, vehicleCapabilities});
    ASSERT_TRUE(until([&] { return driver.player_entity().has_value(); }));
    EXPECT_EQ(driver.player_entity(), vehicle);
    connect(other, "SecondDriver", {vehicleCapabilities, vehicleCapabilities});
    ASSERT_TRUE(until([&] { return other.state() == vimp::ClientState::Failed; }));
    EXPECT_EQ(other.error_code(), p::ErrorCode::ServerFull);
    ASSERT_TRUE(driver.move(vimp::MoveDirection::East));
    EXPECT_EQ(driver.prediction()->predicted(), (vimp::MotionPoint{-3500, 3000, 0}));
    ASSERT_TRUE(until([&] { return driver.prediction()->acknowledged() == 1; }));
    EXPECT_EQ(world.position(*vehicle), (vimp::Position{-3.5, 3, 0}));
    driver.disconnect();
    ASSERT_TRUE(until([&] { return driver.state() == vimp::ClientState::Closed; }));
    other.connect("127.0.0.1", config.port, "SecondDriver",
                  {vehicleCapabilities, vehicleCapabilities});
    ASSERT_TRUE(until([&] { return other.prediction().has_value(); }));
    EXPECT_EQ(other.player_entity(), vehicle);
    EXPECT_EQ(other.prediction()->authoritative(), (vimp::MotionPoint{-3500, 3000, 0}));
    other.disconnect();
    ASSERT_TRUE(until([&] { return other.state() == vimp::ClientState::Closed; }));
}

TEST_F(NetworkTest, VehicleFleetKeepsDriversIndependentAndReassignsAnOpenSeat) {
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto first = world.spawn_entity({-4, 3, 0}, vimp::EntityKind::Vehicle);
    const auto second = world.spawn_entity({8, 5, 0}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(first && second);
    const std::array fleet{*first, *second};
    start(8, &world, {}, fleet);
    vimp::Client one(network, logger), two(network, logger), waiting(network, logger);
    constexpr auto drive = p::world_capabilities;
    connect(one, "First", {drive, drive});
    ASSERT_TRUE(until([&] { return one.player_entity() == first; }));
    connect(two, "Second", {drive, drive});
    ASSERT_TRUE(until([&] { return two.player_entity() == second; }));
    connect(waiting, "Waiting", {drive, drive});
    ASSERT_TRUE(until([&] { return waiting.state() == vimp::ClientState::Failed; }));
    EXPECT_EQ(waiting.error_code(), p::ErrorCode::ServerFull);

    ASSERT_TRUE(one.move(vimp::MoveDirection::East));
    ASSERT_TRUE(two.move(vimp::MoveDirection::North));
    ASSERT_TRUE(until([&] {
        return one.prediction()->acknowledged() == 1 && two.prediction()->acknowledged() == 1;
    }));
    EXPECT_EQ(world.position(*first), (vimp::Position{-3.5, 3, 0}));
    EXPECT_EQ(world.position(*second), (vimp::Position{8, 5.5, 0}));
    one.disconnect();
    ASSERT_TRUE(until([&] { return one.state() == vimp::ClientState::Closed; }));
    waiting.connect("127.0.0.1", config.port, "Waiting", {drive, drive});
    ASSERT_TRUE(until([&] { return waiting.player_entity() == first; }));
    EXPECT_EQ(waiting.prediction()->authoritative(), (vimp::MotionPoint{-3500, 3000, 0}));
    EXPECT_EQ(two.player_entity(), second);
}

TEST_F(NetworkTest, DynamicDriverCanDriveExitWalkAndHandOffTheVehicle) {
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto vehicle = world.spawn_entity({3, 4, 0}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(vehicle);
    start(8, &world, vehicle);
    vimp::Client driver(network, logger), nextDriver(network, logger);
    connect(driver, "Driver", {dynamicVehicleCapabilities, dynamicVehicleCapabilities});
    connect(nextDriver, "NextDriver", {dynamicVehicleCapabilities, dynamicVehicleCapabilities});
    ASSERT_TRUE(until([&] { return driver.player_entity() && nextDriver.player_entity(); }));
    const auto avatar = driver.player_entity();
    const auto session = driver.session();
    const auto nextSession = nextDriver.session();
    EXPECT_NE(avatar, vehicle);
    EXPECT_FALSE(driver.vehicle());
    EXPECT_EQ(driver.vehicle_seat(), p::no_vehicle_seat);

    ASSERT_TRUE(driver.move(vimp::MoveDirection::East));
    ASSERT_TRUE(until([&] {
        return driver.prediction() &&
               driver.prediction()->authoritative() == vimp::MotionPoint{250, 0, 0};
    }));
    ASSERT_TRUE(vehicle_action(driver, p::VehicleActionKind::EnterDriver,
                               p::VehicleActionStatus::Applied, *vehicle));
    EXPECT_EQ(driver.vehicle(), vehicle);
    EXPECT_EQ(driver.vehicle_seat(), p::driver_seat);
    ASSERT_TRUE(vehicle_action(nextDriver, p::VehicleActionKind::EnterDriver,
                               p::VehicleActionStatus::Occupied, *vehicle));
    EXPECT_FALSE(nextDriver.vehicle());
    EXPECT_EQ(nextDriver.state(), vimp::ClientState::Active);

    ASSERT_TRUE(driver.move(vimp::MoveDirection::East));
    ASSERT_TRUE(until([&] {
        return driver.prediction() &&
               driver.prediction()->authoritative() == vimp::MotionPoint{3500, 4000, 0};
    }));
    EXPECT_EQ(world.position(*vehicle), (vimp::Position{3.5, 4, 0}));
    ASSERT_TRUE(vehicle_action(driver, p::VehicleActionKind::Exit,
                               p::VehicleActionStatus::Applied));
    EXPECT_EQ(driver.player_entity(), avatar);
    EXPECT_FALSE(driver.vehicle());
    EXPECT_EQ(driver.vehicle_seat(), p::no_vehicle_seat);
    EXPECT_EQ(world.position(*avatar), (vimp::Position{4.5, 4, 0}));
    ASSERT_TRUE(driver.move(vimp::MoveDirection::East));
    ASSERT_TRUE(until([&] {
        return driver.prediction() &&
               driver.prediction()->authoritative() == vimp::MotionPoint{4750, 4000, 0};
    }));
    EXPECT_EQ(world.position(*avatar), (vimp::Position{4.75, 4, 0}));

    ASSERT_TRUE(vehicle_action(nextDriver, p::VehicleActionKind::EnterDriver,
                               p::VehicleActionStatus::Applied, *vehicle));
    EXPECT_EQ(nextDriver.vehicle(), vehicle);
    EXPECT_EQ(nextDriver.vehicle_seat(), p::driver_seat);
    ASSERT_TRUE(nextDriver.move(vimp::MoveDirection::North));
    ASSERT_TRUE(until([&] {
        return nextDriver.prediction() &&
               nextDriver.prediction()->authoritative() == vimp::MotionPoint{3500, 4500, 0};
    }));
    EXPECT_EQ(world.position(*vehicle), (vimp::Position{3.5, 4.5, 0}));
    EXPECT_EQ(driver.session(), session);
    EXPECT_EQ(nextDriver.session(), nextSession);
    EXPECT_EQ(server->stats().sessions, 2U);
}

TEST_F(NetworkTest, SeatChangeAcknowledgesPendingWalkingInputsWithoutDrivingWithThem) {
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto vehicle = world.spawn_entity({1, 0, 0}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(vehicle);
    start(2, &world, vehicle);
    vimp::Client driver(network, logger);
    connect(driver, "Driver", {dynamicVehicleCapabilities, dynamicVehicleCapabilities});
    ASSERT_TRUE(until([&] { return driver.prediction().has_value(); }));

    ASSERT_TRUE(driver.move(vimp::MoveDirection::North));
    ASSERT_TRUE(driver.move(vimp::MoveDirection::North));
    ASSERT_TRUE(driver.move(vimp::MoveDirection::North));
    ASSERT_TRUE(vehicle_action(driver, p::VehicleActionKind::EnterDriver,
                               p::VehicleActionStatus::Applied, *vehicle));
    ASSERT_TRUE(driver.prediction());
    EXPECT_EQ(driver.prediction()->acknowledged(), 3U);
    EXPECT_EQ(driver.prediction()->predicted(), (vimp::MotionPoint{1000, 0, 0}));
    EXPECT_EQ(world.position(*vehicle), (vimp::Position{1, 0, 0}));

    ASSERT_TRUE(driver.move(vimp::MoveDirection::East));
    ASSERT_TRUE(until([&] { return driver.prediction()->acknowledged() == 4U; }));
    EXPECT_EQ(driver.prediction()->authoritative(), (vimp::MotionPoint{1500, 0, 0}));
    EXPECT_EQ(world.position(*vehicle), (vimp::Position{1.5, 0, 0}));
}

TEST_F(NetworkTest, InitialDriverWithSeatSupportCanExitToTheReservedAvatar) {
    vimp::MockGameAdapter world(false, 2);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto vehicle = world.spawn_entity({2, 1, 0}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(vehicle);
    start(2, &world, vehicle);
    vimp::Client driver(network, logger);
    constexpr auto capabilities = dynamicVehicleCapabilities | p::vehicle_control_capability;
    connect(driver, "Driver", {capabilities, capabilities});
    ASSERT_TRUE(until([&] { return driver.vehicle() == vehicle; }));
    EXPECT_EQ(driver.player_entity(), vehicle);
    EXPECT_EQ(driver.vehicle_seat(), p::driver_seat);
    ASSERT_EQ(world.entities().size(), 2U);
    const auto session = driver.session();

    ASSERT_TRUE(vehicle_action(driver, p::VehicleActionKind::Exit, p::VehicleActionStatus::Applied));
    ASSERT_TRUE(driver.player_entity());
    EXPECT_NE(driver.player_entity(), vehicle);
    EXPECT_EQ(driver.session(), session);
    EXPECT_EQ(world.position(*driver.player_entity()), (vimp::Position{3, 1, 0}));
    EXPECT_EQ(world.position(*vehicle), (vimp::Position{2, 1, 0}));
}

TEST_F(NetworkTest, DynamicPassengersFollowTheCarAndAConnectionDropFreesTheirSeat) {
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto vehicle = world.spawn_entity({2, 0, 1}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(vehicle);
    start(8, &world, vehicle);
    vimp::Client driver(network, logger), front(network, logger), backTwo(network, logger),
        waiting(network, logger);
    auto backOne = std::make_unique<vimp::Client>(network, logger);
    connect(driver, "Driver", {dynamicVehicleCapabilities, dynamicVehicleCapabilities});
    connect(front, "Front", {dynamicVehicleCapabilities, dynamicVehicleCapabilities});
    connect(*backOne, "BackOne", {dynamicVehicleCapabilities, dynamicVehicleCapabilities});
    connect(backTwo, "BackTwo", {dynamicVehicleCapabilities, dynamicVehicleCapabilities});
    connect(waiting, "Waiting", {dynamicVehicleCapabilities, dynamicVehicleCapabilities});
    ASSERT_TRUE(until([&] {
        return driver.player_entity() && front.player_entity() && backOne->player_entity() &&
               backTwo.player_entity() && waiting.player_entity();
    }));
    const auto frontAvatar = *front.player_entity();
    const auto backAvatar = *backOne->player_entity();
    const auto waitingAvatar = *waiting.player_entity();
    ASSERT_TRUE(vehicle_action(driver, p::VehicleActionKind::EnterDriver,
                               p::VehicleActionStatus::Applied, *vehicle));
    const std::array passengers{&front, backOne.get(), &backTwo};
    for (std::size_t index = 0; index < passengers.size(); ++index) {
        SCOPED_TRACE(index);
        auto &passenger = *passengers[index];
        ASSERT_TRUE(vehicle_action(passenger, p::VehicleActionKind::EnterPassenger,
                                   p::VehicleActionStatus::Applied, *vehicle));
        EXPECT_EQ(passenger.vehicle(), vehicle);
        EXPECT_EQ(passenger.vehicle_seat(), static_cast<std::uint8_t>(index + 1));
    }
    ASSERT_TRUE(vehicle_action(waiting, p::VehicleActionKind::EnterPassenger,
                               p::VehicleActionStatus::Occupied, *vehicle));
    EXPECT_EQ(waiting.state(), vimp::ClientState::Active);
    EXPECT_FALSE(waiting.vehicle());
    EXPECT_EQ(world.position(waitingAvatar), vimp::Position{});

    EXPECT_EQ(front.player_entity(), frontAvatar);
    EXPECT_FALSE(front.move(vimp::MoveDirection::North));
    ASSERT_TRUE(driver.move(vimp::MoveDirection::North));
    ASSERT_TRUE(until([&] {
        const auto &snapshot = front.latest_snapshot();
        const p::EntityPosition expected{frontAvatar, 2000, 500, 1000};
        return snapshot &&
               std::ranges::find(snapshot->entities, expected) != snapshot->entities.end();
    }));
    EXPECT_EQ(world.position(frontAvatar), world.position(*vehicle));
    EXPECT_EQ(world.position(backAvatar), world.position(*vehicle));

    std::erase(clients, backOne.get());
    backOne.reset();
    ASSERT_TRUE(until([&] { return server->player_count() == 4 && !world.position(backAvatar); }));
    EXPECT_EQ(server->stats().disconnectRequests, 0U);
    ASSERT_TRUE(vehicle_action(waiting, p::VehicleActionKind::EnterPassenger,
                               p::VehicleActionStatus::Applied, *vehicle));
    EXPECT_EQ(waiting.player_entity(), waitingAvatar);
    EXPECT_EQ(waiting.vehicle_seat(), 2);
    EXPECT_EQ(world.position(waitingAvatar), world.position(*vehicle));

    ASSERT_TRUE(vehicle_action(driver, p::VehicleActionKind::Exit,
                               p::VehicleActionStatus::Applied));
    EXPECT_EQ(front.vehicle(), vehicle);
    EXPECT_EQ(front.vehicle_seat(), 1);
    EXPECT_FALSE(front.move(vimp::MoveDirection::East));
    EXPECT_EQ(world.position(frontAvatar), world.position(*vehicle));
}

TEST_F(NetworkTest, DynamicVehicleEntryChecksDistanceInThreeDimensionsAndKeepsSessionActive) {
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto beyond = world.spawn_entity({0, 0, 7}, vimp::EntityKind::Vehicle);
    const auto atLimit = world.spawn_entity({0, 0, 6}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(beyond && atLimit);
    const std::array fleet{*beyond, *atLimit};
    start(8, &world, {}, fleet);
    vimp::Client walker(network, logger);
    connect(walker, "Walker", {dynamicVehicleCapabilities, dynamicVehicleCapabilities});
    ASSERT_TRUE(until([&] { return walker.player_entity().has_value(); }));
    const auto avatar = *walker.player_entity();
    const auto session = walker.session();

    ASSERT_TRUE(vehicle_action(walker, p::VehicleActionKind::EnterDriver,
                               p::VehicleActionStatus::TooFar, *beyond));
    EXPECT_FALSE(walker.vehicle());
    EXPECT_EQ(walker.vehicle_seat(), p::no_vehicle_seat);
    EXPECT_EQ(world.position(avatar), vimp::Position{});
    EXPECT_EQ(walker.state(), vimp::ClientState::Active);
    ASSERT_TRUE(vehicle_action(walker, p::VehicleActionKind::EnterDriver,
                               p::VehicleActionStatus::Applied));
    EXPECT_EQ(walker.vehicle(), atLimit);
    EXPECT_EQ(walker.vehicle_seat(), p::driver_seat);
    ASSERT_TRUE(vehicle_action(walker, p::VehicleActionKind::EnterPassenger,
                               p::VehicleActionStatus::AlreadySeated, *atLimit));
    EXPECT_EQ(walker.vehicle(), atLimit);
    EXPECT_EQ(walker.vehicle_seat(), p::driver_seat);
    EXPECT_EQ(walker.state(), vimp::ClientState::Active);
    EXPECT_EQ(walker.session(), session);
}

TEST_F(NetworkTest, NarrowSnapshotKeepsPassengerAndVehicleBeyondTheLowestIds) {
    vimp::MockGameAdapter world(false, 32);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    for (std::size_t index = 0; index < p::max_snapshot_entities; ++index)
        ASSERT_TRUE(world.spawn_entity({}));
    const auto vehicle = world.spawn_entity({2, 0, 0}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(vehicle);
    start(2, &world, vehicle);
    vimp::Client passenger(network, logger);
    constexpr auto capabilities =
        dynamicVehicleCapabilities & ~(p::fragmented_world_capability | p::idle_world_capability);
    connect(passenger, "Passenger", {capabilities, capabilities});
    ASSERT_TRUE(until([&] { return passenger.player_entity().has_value(); }));
    const auto avatar = *passenger.player_entity();
    ASSERT_TRUE(vehicle_action(passenger, p::VehicleActionKind::EnterPassenger,
                               p::VehicleActionStatus::Applied, *vehicle));
    ASSERT_TRUE(until([&] {
        const auto &snapshot = passenger.latest_snapshot();
        if (!snapshot || snapshot->entities.size() != p::max_snapshot_entities)
            return false;
        return std::ranges::find(snapshot->entities, p::EntityPosition{avatar, 2000, 0, 0}) !=
                   snapshot->entities.end() &&
               std::ranges::find(snapshot->entities, p::EntityPosition{*vehicle, 2000, 0, 0}) !=
                   snapshot->entities.end();
    }));
}

TEST_F(NetworkTest, InterestSeparatesPlayersAndSupportsLegacyObservers) {
    config.interestRadius = 6;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false, vimp::max_simulated_entities);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto near = world.spawn_entity({-4, 0, 0});
    const auto outside = world.spawn_entity({-6.5, 0, 0});
    const auto vehicle = world.spawn_entity({80, 0, 0}, vimp::EntityKind::Vehicle);
    const auto other = world.spawn_entity({84, 0, 0});
    ASSERT_TRUE(near && outside && vehicle && other);
    for (int i = 0; i < 130; ++i)
        ASSERT_TRUE(world.spawn_entity({300.0 + i, 0, 0}));
    start(32, &world, vehicle);
    vimp::Client walker(network, logger), driver(network, logger), legacy(network, logger);
    constexpr auto walk = p::observation_capabilities | p::player_movement_capability;
    constexpr auto drive = walk | p::vehicle_control_capability;
    constexpr auto oldObservation =
        p::observation_capabilities & ~(p::fragmented_world_capability | p::idle_world_capability);
    connect(walker, "Walker", {walk, walk});
    connect(driver, "Driver", {drive, drive});
    connect(legacy, "Legacy", {oldObservation, p::base_capabilities});

    const auto sees = [](const vimp::Client &client, vimp::EntityId id) {
        const auto &frame = client.latest_snapshot();
        return frame && std::ranges::find(frame->entities, id, &p::EntityPosition::id) !=
                            frame->entities.end();
    };
    ASSERT_TRUE(until([&] {
        return walker.player_entity() && sees(walker, *near) && sees(driver, *other) &&
               sees(legacy, *near);
    }));
    EXPECT_TRUE(sees(walker, *walker.player_entity()));
    EXPECT_TRUE(sees(driver, *vehicle));
    EXPECT_FALSE(sees(walker, *vehicle));
    EXPECT_FALSE(sees(walker, *outside));
    EXPECT_FALSE(sees(driver, *near));
    EXPECT_FALSE(sees(legacy, *vehicle));

    const auto otherView = driver.latest_snapshot()->sequence;
    ASSERT_TRUE(world.update_entity(*near, {-6.5, 0, 0}));
    ASSERT_TRUE(until([&] {
        const auto &frame = walker.latest_snapshot();
        if (!frame)
            return false;
        const auto found = std::ranges::find(frame->entities, *near, &p::EntityPosition::id);
        return found != frame->entities.end() && found->xMm == -6500;
    }));
    EXPECT_EQ(driver.latest_snapshot()->sequence, otherView);
    EXPECT_FALSE(sees(driver, *near));
    ASSERT_TRUE(world.update_entity(*near, {-7, 0, 0}));
    ASSERT_TRUE(until([&] { return !sees(walker, *near) && !sees(legacy, *near); }));
    ASSERT_TRUE(world.update_entity(*near, {-4, 0, 0}));
    ASSERT_TRUE(until([&] { return sees(walker, *near) && sees(legacy, *near); }));
}

auto rendered_entity(const vimp::Client &viewer, vimp::EntityId id) -> std::optional<vimp::Entity> {
    const auto scene = viewer.render_world(vimp::Clock::now());
    if (!scene)
        return std::nullopt;
    const auto entity = std::ranges::find(scene->entities, id, &vimp::Entity::id);
    if (entity == scene->entities.end())
        return std::nullopt;
    return *entity;
}

bool has_state(const vimp::Client &viewer, vimp::EntityId id, vimp::EntityKind kind,
               vimp::EntityState state) {
    const auto entity = rendered_entity(viewer, id);
    return entity && entity->kind == kind && entity->state == state;
}

TEST_F(NetworkTest, WorldEventsReachSubscribedObserversOfTheirSource) {
    config.interestRadius = 6;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit reset{server};
    const auto local = world.spawn_entity({1, 0, 0});
    const auto car = world.spawn_entity({60, 0, 0}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(local && car);
    start(4, &world, car);
    std::array<std::vector<p::WorldEvent>, 4> received;
    vimp::Client a(network, logger), b(network, logger), c(network, logger), old(network, logger);
    const std::array viewers{&a, &b, &c, &old};
    for (std::size_t i = 0; i < viewers.size(); ++i)
        viewers[i]->set_world_event_sink([&, i](const auto &event) { received[i].push_back(event); });
    constexpr auto driving = p::world_capabilities | p::extension_capability;
    connect(a, "First");
    vimp::ConnectOptions options;
    options.requestedExtensions = p::world_events_extension | 0x80000000U;
    connect(b, "Second", options);
    connect(c, "Remote", {driving, driving});
    connect(old, "Old", {p::observation_capabilities, p::observation_capabilities});
    ASSERT_TRUE(until([&] {
        return a.extensions() && b.extensions() && c.extensions() && rendered_entity(a, *local) &&
               rendered_entity(b, *local) && rendered_entity(c, *car) && rendered_entity(old, *local);
    }));
    EXPECT_EQ(b.extensions(), p::world_events_extension);
    EXPECT_EQ(old.extensions(), 0U);
    EXPECT_EQ(server->publish_world_event(*local, "invalid topic", true), 0U);
    ASSERT_EQ(server->publish_world_event(*local, "market", true), 2U);
    ASSERT_EQ(server->publish_world_event(*car, "arrival", 3.0), 1U);
    ASSERT_EQ(server->publish_world_event(0, "notice", std::string("welcome")), 3U);
    ASSERT_TRUE(until([&] {
        return received[0].size() == 2 && received[1].size() == 2 && received[2].size() == 2;
    }));
    for (std::size_t i = 0; i < 3; ++i) {
        const auto session = viewers[i]->session();
        const auto scoped = i == 2 ? p::WorldEvent{session, *car, "arrival", 3.0}
                                   : p::WorldEvent{session, *local, "market", true};
        EXPECT_EQ(received[i][0], scoped);
        EXPECT_EQ(received[i][1], (p::WorldEvent{session, 0, "notice", std::string("welcome")}));
    }
    ASSERT_TRUE(world.despawn_entity(*local));
    EXPECT_EQ(server->publish_world_event(*local, "removed", false), 0U);
    EXPECT_TRUE(received[3].empty());
    EXPECT_EQ(old.state(), vimp::ClientState::Active);
}

TEST_F(NetworkTest, InteractionIdentifiesBothParticipantsOnlyInTheirSharedView) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    config.interestRadius = 6;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit reset{server};
    const auto prop = world.spawn_entity({2, 0, 0}, Prop);
    const auto distant = world.spawn_entity({4, 0, 0}, Prop);
    const auto vehicle = world.spawn_entity({8, 0, 0}, Vehicle);
    ASSERT_TRUE(prop && distant && vehicle);
    start(3, &world, vehicle);
    server->set_prop_handler([&](auto actor, auto target, bool open) {
        return world.interact_prop(actor, target, open);
    });
    std::array<std::vector<p::PropInteraction>, 3> events;
    vimp::Client player(network, logger), nearby(network, logger), partial(network, logger);
    player.set_interaction_sink([&](const auto &event) { events[0].push_back(event); });
    nearby.set_interaction_sink([&](const auto &event) { events[1].push_back(event); });
    partial.set_interaction_sink([&](const auto &event) { events[2].push_back(event); });
    constexpr auto base = p::observation_capabilities | p::prop_state_capability | p::interaction_capability;
    constexpr auto playing = base | p::player_movement_capability;
    constexpr auto driving = playing | p::vehicle_control_capability;
    connect(player, "Player", {playing, playing});
    connect(nearby, "Nearby", {base, base});
    connect(partial, "Partial", {driving, driving});
    const auto allSee = [&](vimp::EntityState state) {
        return has_state(player, *prop, Prop, state) && has_state(nearby, *prop, Prop, state) &&
               has_state(partial, *prop, Prop, state);
    };
    ASSERT_TRUE(until([&] {
        return player.player_entity() && allSee(Idle) && partial.player_entity() == vehicle &&
               rendered_entity(nearby, *player.player_entity());
    }));
    const auto avatar = *player.player_entity();
    EXPECT_FALSE(rendered_entity(partial, avatar));
    EXPECT_FALSE(nearby.request_prop(*prop, true));
    ASSERT_TRUE(player.request_prop(*distant, true));
    ASSERT_TRUE(until([&] { return server->stats().interactionsRejected == 1; }));
    ASSERT_TRUE(player.request_prop(*prop, true));
    ASSERT_TRUE(until([&] { return allSee(Open) && events[0].size() == 1 && events[1].size() == 1; }));
    ASSERT_TRUE(player.request_prop(*prop, false));
    ASSERT_TRUE(until([&] { return allSee(Idle) && events[0].size() == 2 && events[1].size() == 2; }));
    for (std::size_t index = 0; index < 2; ++index) {
        const auto session = index ? nearby.session() : player.session();
        EXPECT_EQ(events[index][0], (p::PropInteraction{session, avatar, *prop, true}));
        EXPECT_EQ(events[index][1], (p::PropInteraction{session, avatar, *prop, false}));
    }
    EXPECT_TRUE(events[2].empty());
    EXPECT_EQ(server->stats().interactionsAccepted, 2U);
    EXPECT_EQ(server->stats().interactionsSkipped, 0U);
    EXPECT_TRUE(has_state(nearby, *distant, Prop, Idle));
}

TEST_F(NetworkTest, WeatherConvergesAfterConcurrentChangesAndLateJoin) {
    using enum p::WeatherKind;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit reset{server};
    start(3, &world);
    vimp::Client a(network, logger), b(network, logger), late(network, logger);
    connect(a, "First");
    connect(b, "Second");
    const auto sees = [](const vimp::Client &viewer, std::uint64_t revision, p::Weather value) {
        return viewer.weather() && *viewer.weather() == p::WeatherUpdate{viewer.session(), revision, value};
    };
    ASSERT_TRUE(until([&] { return sees(a, 1, {}) && sees(b, 1, {}); }));
    EXPECT_FALSE(server->set_weather({Clear, 50}));
    EXPECT_FALSE(server->set_weather({Fog, 101}));
    EXPECT_FALSE(server->set_weather({Rain, 0}));
    ASSERT_TRUE(server->set_weather({Cloudy, 65}));
    ASSERT_TRUE(until([&] { return sees(a, 2, {Cloudy, 65}) && sees(b, 2, {Cloudy, 65}); }));
    ASSERT_TRUE(server->set_weather({Rain, 10}));
    ASSERT_TRUE(server->set_weather({Rain, 80}));
    ASSERT_TRUE(server->set_weather({Rain, 80}));
    connect(late, "Late");
    ASSERT_TRUE(until([&] {
        return sees(a, 4, {Rain, 80}) && sees(b, 4, {Rain, 80}) && sees(late, 4, {Rain, 80});
    }));
    ASSERT_TRUE(server->set_weather({Fog, 40}));
    ASSERT_TRUE(until([&] {
        return sees(a, 5, {Fog, 40}) && sees(b, 5, {Fog, 40}) && sees(late, 5, {Fog, 40});
    }));
    ASSERT_TRUE(server->set_weather({}));
    ASSERT_TRUE(until([&] { return sees(a, 6, {}) && sees(b, 6, {}) && sees(late, 6, {}); }));
    ASSERT_TRUE(a.environment());
    EXPECT_EQ(a.environment()->revision, 1U);
}

TEST_F(NetworkTest, WorldClockConvergesAcrossMidnightForStaggeredJoinsAndPause) {
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit reset{server};
    start(3, &world);
    vimp::Client first(network, logger), late(network, logger), old(network, logger);
    ASSERT_TRUE(server->set_world_clock(p::day_ms - 500, 1));
    EXPECT_FALSE(server->set_world_clock(p::day_ms, 1));
    EXPECT_FALSE(server->set_world_clock(0, 61));
    connect(first, "First");
    connect(old, "Old", {p::observation_capabilities, p::observation_capabilities});
    ASSERT_TRUE(until([&] {
        const auto now = vimp::Clock::now();
        return first.world_millis(now) && server->world_millis(now) < 1500 && old.latest_snapshot();
    }));
    connect(late, "Late");
    const auto synchronized = [&] {
        const auto now = vimp::Clock::now();
        const auto reference = server->world_millis(now);
        for (const auto *viewer : {&first, &late}) {
            const auto value = viewer->world_millis(now);
            if (!value)
                return false;
            const auto gap = std::max(*value, reference) - std::min(*value, reference);
            if (std::min(gap, p::day_ms - gap) > 50)
                return false;
        }
        return true;
    };
    ASSERT_TRUE(until(synchronized));
    EXPECT_FALSE(old.world_millis(vimp::Clock::now()));
    ASSERT_TRUE(server->set_world_clock(12345, 0));
    ASSERT_TRUE(until([&] {
        const auto future = vimp::Clock::now() + 10s;
        return first.world_millis(future) == 12345U && late.world_millis(future) == 12345U;
    }));
    ASSERT_TRUE(server->set_world_clock(43200000, 2));
    ASSERT_TRUE(until(synchronized));
    const auto now = vimp::Clock::now();
    const auto value = first.world_millis(now);
    ASSERT_TRUE(value);
    EXPECT_EQ(first.world_millis(now + 1s), *value + 2000U);
}

TEST_F(NetworkTest, EnvironmentChangesReachBothZonesAndLateClientsWithoutPositionChanges) {
    config.interestRadius = 5;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit reset{server};
    const auto car = world.spawn_entity({80, 0, 0}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(car);
    start(4, &world, car);
    vimp::Client a(network, logger), b(network, logger), late(network, logger), old(network, logger);
    constexpr auto driving = p::world_capabilities | p::environment_capability;
    connect(a, "Local");
    connect(b, "Remote", {driving, driving});
    connect(old, "Old", {p::observation_capabilities, p::observation_capabilities});
    const auto sees = [](const vimp::Client &viewer, std::uint64_t revision, p::Environment value) {
        return viewer.environment() &&
               *viewer.environment() == p::EnvironmentUpdate{viewer.session(), revision, value};
    };
    ASSERT_TRUE(until([&] {
        return sees(a, 1, {}) && sees(b, 1, {}) && b.player_entity() == car && old.latest_snapshot();
    }));
    EXPECT_FALSE(server->set_environment({0, 20, 10}));
    EXPECT_FALSE(server->set_environment({1000, 10001, 0}));
    EXPECT_FALSE(server->set_environment({1000, 20, 360}));
    const p::Environment breeze{8000, 500, 270};
    ASSERT_TRUE(server->set_environment(breeze));
    ASSERT_TRUE(server->set_environment(breeze));
    ASSERT_TRUE(until([&] { return sees(a, 2, breeze) && sees(b, 2, breeze); }));
    connect(late, "Late");
    ASSERT_TRUE(until([&] { return sees(late, 2, breeze); }));
    const p::Environment fog{150, 50, 359};
    ASSERT_TRUE(server->set_environment(fog));
    ASSERT_TRUE(until([&] { return sees(a, 3, fog) && sees(b, 3, fog) && sees(late, 3, fog); }));
    EXPECT_FALSE(old.environment());
    EXPECT_EQ(old.state(), vimp::ClientState::Active);
}

TEST_F(NetworkTest, ValidatedDamageReplicatesOnlyTheResultAndNeverUnderflows) {
    using enum vimp::EntityKind;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit reset{server};
    const auto actor = world.spawn_entity({2, 0, 0}, Npc);
    const auto neighbor = world.spawn_entity({}, Npc);
    const auto item = world.spawn_entity({}, Object);
    ASSERT_TRUE(actor && neighbor && item);
    ASSERT_TRUE(world.set_equipment(*actor, vimp::Equipment::Radio));
    start(3, &world);
    vimp::Client first(network, logger), second(network, logger), late(network, logger);
    connect(first, "First");
    connect(second, "Second");
    const auto sees = [&](const auto &viewer, int value) {
        const auto target = rendered_entity(viewer, *actor);
        const auto other = rendered_entity(viewer, *neighbor);
        return target && other && other->status.health == 100 && target->status.health == value &&
               target->status.equipment == vimp::Equipment::Radio && target->position.x == 2;
    };
    ASSERT_TRUE(until([&] { return sees(first, 100) && sees(second, 100); }));
    EXPECT_EQ(world.apply_damage(*actor, 35), 65);
    ASSERT_TRUE(until([&] { return sees(first, 65) && sees(second, 65); }));
    for (auto amount : {-1, 0, 101, 256})
        EXPECT_FALSE(world.apply_damage(*actor, amount));
    EXPECT_FALSE(world.apply_damage(*item, 10));
    EXPECT_EQ(world.apply_damage(*actor, 5), 60);
    ASSERT_TRUE(until([&] { return sees(first, 60) && sees(second, 60); }));
    EXPECT_EQ(world.apply_damage(*actor, 99), 0);
    EXPECT_FALSE(world.apply_damage(*actor, 1));
    connect(late, "Late");
    ASSERT_TRUE(until([&] { return sees(first, 0) && sees(second, 0) && sees(late, 0); }));
    ASSERT_TRUE(world.despawn_entity(*actor));
    const auto replacement = world.spawn_entity({}, Npc);
    ASSERT_TRUE(replacement && replacement != actor);
    EXPECT_FALSE(world.apply_damage(*actor, 10));
    ASSERT_TRUE(until([&] {
        const auto fresh = rendered_entity(first, *replacement);
        return fresh && fresh->status == vimp::ActorStatus{} && !rendered_entity(first, *actor);
    }));
}

TEST_F(NetworkTest, ActorActionsRequireAnAssignedPlayerOnTheServer) {
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit reset{server};
    start(1, &world);
    auto observer = raw();
    raw_ready(*observer);
    constexpr auto caps = p::observation_capabilities | p::actor_action_capability;
    ASSERT_TRUE(network.send(observer->handle, p::ClientHello{1, "Observer", caps, caps}));
    ASSERT_TRUE(until([&] { return server->player_count() == 1; }));
    const auto session = server->player_roster().sessions.front().id;
    ASSERT_TRUE(network.send(observer->handle, p::ActionRequest{session, p::ActionKind::Wave}));
    ASSERT_TRUE(until([&] { return server->stats().actionsRejected == 1; }));
    EXPECT_EQ(server->stats().actionsAccepted, 0U);
    EXPECT_EQ(server->stats().actionsSent, 0U);
}

TEST_F(NetworkTest, ActorActionsArriveInOrderOnlyInsideThePublishedView) {
    using enum p::ActionKind;
    config.snapshotRateHz = 20;
    config.interestRadius = 6;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit reset{server};
    const auto car = world.spawn_entity({50, 0, 0}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(car);
    start(3, &world, car);
    std::vector<p::ActorAction> sent, seen, distant;
    vimp::Client actor(network, logger), viewer(network, logger), remote(network, logger);
    actor.set_action_sink([&](const auto &event) { sent.push_back(event); });
    viewer.set_action_sink([&](const auto &event) { seen.push_back(event); });
    remote.set_action_sink([&](const auto &event) { distant.push_back(event); });
    constexpr auto playing = dynamicVehicleCapabilities | p::actor_action_capability;
    constexpr auto driving = p::world_capabilities | p::actor_action_capability;
    connect(actor, "Actor", {playing, playing});
    connect(viewer, "Viewer");
    connect(remote, "Remote", {driving, driving});
    ASSERT_TRUE(until([&] {
        return actor.player_entity() && rendered_entity(viewer, *actor.player_entity()) &&
               remote.player_entity() == car && remote.latest_snapshot() && actor.latest_snapshot();
    }));
    EXPECT_FALSE(viewer.request_action(Nod));
    EXPECT_FALSE(remote.request_action(Clap));
    EXPECT_FALSE(actor.request_action(static_cast<p::ActionKind>(99)));
    const std::array order{Nod, Wave, Clap, Wave, Nod, Nod, Clap, Wave};
    for (const auto action : order)
        ASSERT_TRUE(actor.request_action(action));
    ASSERT_TRUE(actor.request_action(Clap));
    ASSERT_TRUE(until([&] {
        return seen.size() == order.size() && sent.size() == order.size() &&
               server->stats().actionsRejected == 1;
    }));
    for (std::size_t i = 0; i < order.size(); ++i) {
        EXPECT_EQ(seen[i], (p::ActorAction{viewer.session(), i + 1, *actor.player_entity(), order[i]}));
        EXPECT_EQ(sent[i], (p::ActorAction{actor.session(), i + 1, *actor.player_entity(), order[i]}));
    }
    EXPECT_EQ(server->stats().actionsAccepted, 8U);
    EXPECT_EQ(server->stats().actionsSent, 16U);
    EXPECT_EQ(server->stats().actionsSkipped, 0U);
    EXPECT_TRUE(distant.empty());
}

TEST_F(NetworkTest, EquipmentTracksRelevanceAndPreservesActorHealth) {
    using enum vimp::EntityKind;
    using enum vimp::Equipment;
    config.interestRadius = 6;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit reset{server};
    const auto actor = world.spawn_entity({}, Npc);
    const auto car = world.spawn_entity({40, 0, 0}, Vehicle);
    ASSERT_TRUE(actor && car);
    ASSERT_TRUE(world.set_health(*actor, 82));
    ASSERT_TRUE(world.set_animation(*actor, {vimp::Clip::Wave, 9}));
    EXPECT_FALSE(world.set_equipment(*car, Radio));
    EXPECT_FALSE(world.set_equipment(*actor, static_cast<vimp::Equipment>(4)));
    start(3, &world, car);
    vimp::Client local(network, logger), prior(network, logger), remote(network, logger);
    constexpr auto older = p::observation_capabilities | p::health_capability |
                           p::animation_capability | p::npc_state_capability;
    constexpr auto driver = p::world_capabilities | p::entity_capabilities;
    connect(local, "Local");
    connect(prior, "Prior", {older, older});
    connect(remote, "Remote", {driver, driver});
    const auto sees = [&](const vimp::Client &viewer, vimp::Equipment equipment) {
        const auto item = rendered_entity(viewer, *actor);
        return item && item->status.health == 82 && item->status.equipment == equipment &&
               item->animation == vimp::Animation{vimp::Clip::Wave, 9};
    };
    ASSERT_TRUE(until([&] { return remote.player_entity() == car && sees(local, None) && sees(prior, None); }));
    for (auto gear : {Backpack, BackpackAndRadio, Radio}) {
        ASSERT_TRUE(world.set_equipment(*actor, gear));
        ASSERT_TRUE(until([&] { return sees(local, gear) && sees(prior, None); }));
        EXPECT_FALSE(rendered_entity(remote, *actor));
    }
    ASSERT_TRUE(world.update_entity(*actor, {41, 0, 0}));
    ASSERT_TRUE(until([&] {
        return sees(remote, Radio) && !rendered_entity(local, *actor) && !rendered_entity(prior, *actor);
    }));
    ASSERT_TRUE(world.set_equipment(*actor, None));
    ASSERT_TRUE(until([&] { return sees(remote, None); }));
    ASSERT_TRUE(world.update_entity(*actor, {}));
    ASSERT_TRUE(until([&] { return sees(local, None) && !rendered_entity(remote, *actor); }));
}

TEST_F(NetworkTest, HealthChangesAreValidatedAndPreserveAnimations) {
    using enum vimp::EntityKind;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit reset{server};
    const auto actor = world.spawn_entity({}, Npc);
    const auto object = world.spawn_entity({}, Object);
    ASSERT_TRUE(actor && object);
    const vimp::Animation gesture{vimp::Clip::Wave, 32};
    ASSERT_TRUE(world.set_animation(*actor, gesture));
    EXPECT_FALSE(world.set_health(*object, 50));
    start(3, &world);
    vimp::Client first(network, logger), late(network, logger), old(network, logger);
    constexpr auto prior = p::observation_capabilities | p::npc_state_capability | p::animation_capability;
    connect(first, "First");
    connect(old, "Old", {prior, prior});
    const auto sees = [&](const vimp::Client &viewer, int health) {
        const auto item = rendered_entity(viewer, *actor);
        return item && item->status.health == health && item->animation == gesture;
    };
    ASSERT_TRUE(until([&] { return sees(first, 100) && sees(old, 100); }));
    ASSERT_TRUE(world.set_health(*actor, 62));
    ASSERT_TRUE(until([&] { return sees(first, 62) && sees(old, 100); }));
    EXPECT_FALSE(world.set_health(*actor, -1));
    EXPECT_FALSE(world.set_health(*actor, 101));
    EXPECT_FALSE(world.set_health(*actor, 256));
    connect(late, "Late");
    ASSERT_TRUE(until([&] { return sees(late, 62); }));
    for (const auto health : {0, 99, 100}) {
        ASSERT_TRUE(world.set_health(*actor, health));
        ASSERT_TRUE(until([&] { return sees(first, health) && sees(late, health) && sees(old, 100); }));
    }
    ASSERT_TRUE(world.despawn_entity(*actor));
    EXPECT_FALSE(world.set_health(*actor, 15));
}

TEST_F(NetworkTest, ObserversFollowPlayerLocomotionThroughSeatChanges) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    using enum p::VehicleActionKind;
    config.snapshotRateHz = 20;
    config.interestRadius = 8;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit reset{server};
    const auto vehicle = world.spawn_entity({1, 0, 0}, Vehicle);
    ASSERT_TRUE(vehicle);
    start(3, &world, vehicle);
    vimp::Client actor(network, logger), viewer(network, logger), old(network, logger);
    connect(actor, "Actor", {dynamicVehicleCapabilities, dynamicVehicleCapabilities});
    connect(viewer, "Viewer");
    connect(old, "Previous", {p::observation_capabilities, p::observation_capabilities});
    ASSERT_TRUE(until([&] { return actor.player_entity().has_value(); }));
    const auto id = *actor.player_entity();
    const auto both = [&](vimp::EntityState state) {
        return has_state(viewer, id, Player, state) && has_state(old, id, Player, Idle);
    };
    ASSERT_TRUE(until([&] { return both(Idle); }));
    ASSERT_TRUE(actor.move(vimp::MoveDirection::East));
    ASSERT_TRUE(until([&] { return both(Walking); }));
    ASSERT_TRUE(until([&] { return both(Idle); }));
    EXPECT_EQ(rendered_entity(viewer, id)->position.x, 0.25);
    constexpr auto applied = p::VehicleActionStatus::Applied;
    ASSERT_TRUE(vehicle_action(actor, EnterDriver, applied, *vehicle));
    ASSERT_TRUE(until([&] { return both(Driving); }));
    ASSERT_TRUE(vehicle_action(actor, Exit, applied));
    ASSERT_TRUE(until([&] { return both(Idle); }));
    ASSERT_TRUE(vehicle_action(actor, EnterPassenger, applied, *vehicle));
    ASSERT_TRUE(until([&] { return both(Riding); }));
    ASSERT_TRUE(vehicle_action(actor, Exit, applied));
    ASSERT_TRUE(until([&] { return both(Idle); }));
    ASSERT_TRUE(actor.move(vimp::MoveDirection::North));
    ASSERT_TRUE(until([&] { return both(Walking); }));
    EXPECT_EQ(actor.player_entity(), id);
}

TEST_F(NetworkTest, AnimationCacheSeparatesMixedCapabilitiesWithinOneZone) {
    using enum vimp::EntityKind;
    using enum vimp::Clip;
    config.interestRadius = 6;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit reset{server};
    start(2, &world);
    vimp::Client first(network, logger), second(network, logger);
    constexpr auto basic = p::observation_capabilities | p::pedestrian_state_capability;
    constexpr auto animated = basic | p::animation_capability;
    connect(first, "Animated", {animated, animated});
    connect(second, "Basic", {basic, basic});
    ASSERT_TRUE(until([&] { return first.latest_snapshot() && second.latest_snapshot(); }));
    const auto npc = world.spawn_entity({}, Npc);
    const auto walker = world.spawn_entity({}, Pedestrian);
    ASSERT_TRUE(npc && walker);
    ASSERT_TRUE(world.set_animation(*npc, {Wave, 50}));
    ASSERT_TRUE(world.set_animation(*walker, {Nod, 100}));
    ASSERT_TRUE(until([&] {
        const auto a = rendered_entity(first, *walker);
        const auto b = rendered_entity(second, *walker);
        return a && b && a->animation == vimp::Animation{Nod, 100} &&
               b->animation == vimp::Animation{} &&
               has_state(first, *npc, Object, vimp::EntityState::Idle) &&
               has_state(second, *npc, Object, vimp::EntityState::Idle);
    }));
}

TEST_F(NetworkTest, AnimationConvergesAtCurrentPhaseForLateAndExistingObservers) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    using enum vimp::Clip;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false, p::max_world_entities);
    world.initialize();
    const ResetServerOnExit reset{server};
    for (std::size_t i = 1; i < p::max_world_entities; ++i)
        ASSERT_TRUE(world.spawn_entity({}));
    const auto actor = world.spawn_entity({}, Npc);
    ASSERT_TRUE(actor);
    ASSERT_TRUE(world.set_state(*actor, Talking));
    EXPECT_FALSE(world.set_animation(*actor, {None, 1}));
    start(3, &world);
    vimp::Client first(network, logger), late(network, logger), prior(network, logger);
    constexpr auto previous = p::observation_capabilities | p::npc_state_capability;
    connect(first, "First");
    connect(prior, "Prior", {previous, previous});
    const auto sees = [&](const vimp::Client &viewer, vimp::Animation animation) {
        const auto entity = rendered_entity(viewer, *actor);
        return entity && entity->kind == Npc && entity->state == Talking &&
               entity->animation == animation && viewer.latest_snapshot() &&
               viewer.latest_snapshot()->entities.size() == p::max_world_entities;
    };
    ASSERT_TRUE(until([&] { return sees(first, {}) && sees(prior, {}); }));
    ASSERT_TRUE(world.set_animation(*actor, {Wave, 0}));
    ASSERT_TRUE(until([&] { return sees(first, {Wave, 0}); }));
    ASSERT_TRUE(world.set_animation(*actor, {Wave, 128}));
    ASSERT_TRUE(until([&] { return sees(first, {Wave, 128}); }));
    connect(late, "Late");
    ASSERT_TRUE(until([&] { return sees(late, {Wave, 128}); }));
    for (const auto value : {vimp::Animation{Wave, 255}, vimp::Animation{Nod, 32}, vimp::Animation{}}) {
        ASSERT_TRUE(world.set_animation(*actor, value));
        ASSERT_TRUE(until([&] { return sees(first, value) && sees(late, value) && sees(prior, {}); }));
    }
    EXPECT_GT(server->stats().worldDeltasSent, 0U);
}

TEST_F(NetworkTest, TemporaryEntitiesExpireAtDeadlineWithoutTouchingReplacement) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false, 2);
    world.initialize();
    const ResetServerOnExit reset{server};
    start(1, &world);
    vimp::Client viewer(network, logger);
    connect(viewer, "Observer");
    ASSERT_TRUE(until([&] { return viewer.latest_snapshot().has_value(); }));
    const auto now = vimp::Clock::now();
    EXPECT_THROW(world.spawn_temporary({}, Object, 0ms, now), std::invalid_argument);
    EXPECT_THROW(world.spawn_temporary({}, Object, 1s, vimp::Clock::time_point::max()),
                 std::invalid_argument);
    const auto item = world.spawn_temporary({}, Prop, 200ms, now);
    const auto other = world.spawn_temporary({}, Object, 100ms, now);
    ASSERT_TRUE(item && other);
    EXPECT_FALSE(world.spawn_temporary({}, Object, 20ms, now));
    ASSERT_TRUE(world.set_state(*item, Open));
    ASSERT_TRUE(until([&] {
        return has_state(viewer, *item, Prop, Open) && has_state(viewer, *other, Object, Idle);
    }));
    ASSERT_TRUE(world.despawn_entity(*other));
    const auto replacement = world.spawn_entity({}, Npc);
    ASSERT_TRUE(replacement && replacement != other);
    EXPECT_EQ(world.expire(now + 199ms), 0U);
    ASSERT_TRUE(until([&] {
        return has_state(viewer, *item, Prop, Open) && has_state(viewer, *replacement, Npc, Idle);
    }));
    EXPECT_EQ(world.expire(now + 200ms), 1U);
    EXPECT_EQ(world.expire(now + 200ms), 0U);
    ASSERT_TRUE(until([&] {
        return !rendered_entity(viewer, *item) && has_state(viewer, *replacement, Npc, Idle);
    }));
    EXPECT_FALSE(world.position(*item));
    EXPECT_TRUE(world.spawn_entity({}, Object));
}

TEST_F(NetworkTest, PersistentStateSurvivesRestartAndRejectedSaves) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    namespace fs = std::filesystem;
    const auto root = fs::temp_directory_path() /
                      ("vimp-checkpoint-" + std::to_string(vimp::Clock::now().time_since_epoch().count()));
    ASSERT_TRUE(fs::create_directory(root));
    struct Cleanup {
        fs::path root;
        ~Cleanup() {
            std::error_code ec;
            for (const auto *name : {"world.sqlite", "world.sqlite-journal"})
                fs::remove(root / name, ec);
            fs::remove(root, ec);
        }
    } cleanup{root};
    const auto path = root / "world.sqlite";
    vimp::EntityId original{};
    {
        vimp::MockGameAdapter world(false);
        world.initialize();
        const ResetServerOnExit reset{server};
        const auto door = world.spawn_entity({1, 0, 0}, Prop);
        const auto worker = world.spawn_entity({3, 2, 0}, Npc);
        ASSERT_TRUE(door && worker);
        original = *door;
        start(1, &world);
        vimp::Client first(network, logger);
        connect(first, "First");
        ASSERT_TRUE(until([&] { return has_state(first, *door, Prop, Idle); }));
        ASSERT_TRUE(world.set_state(*door, Open));
        ASSERT_TRUE(world.set_state(*worker, Working));
        ASSERT_TRUE(world.set_health(*worker, 68));
        ASSERT_TRUE(world.update_entity(*worker, {-4.5, 2, 1}));
        ASSERT_TRUE(until([&] {
            return has_state(first, *door, Prop, Open) && has_state(first, *worker, Npc, Working);
        }));
        first.disconnect();
        ASSERT_TRUE(until([&] { return first.state() == vimp::ClientState::Closed; }));
        clients.clear();
        server.reset();
        vimp::save_checkpoint(path, world, {{70, *door}, {90, *worker}});
        const auto item = world.spawn_temporary({}, Prop, 1s, vimp::Clock::now());
        ASSERT_TRUE(item);
        EXPECT_THROW(vimp::save_checkpoint(path, world, {{70, *item}}), std::invalid_argument);
        ASSERT_TRUE(world.set_state(*door, Idle));
        EXPECT_THROW(vimp::save_checkpoint(path, world, {{70, *door}, {90, *door}}), std::invalid_argument);
    }
    vimp::MockGameAdapter small(true, 2);
    small.initialize();
    const auto existing = small.entities().front().id;
    EXPECT_THROW(vimp::restore_checkpoint(path, small), std::runtime_error);
    ASSERT_EQ(small.entities().size(), 1U);
    EXPECT_TRUE(small.position(existing));

    vimp::MockGameAdapter restored(true);
    restored.initialize();
    const ResetServerOnExit reset{server};
    const auto ids = vimp::restore_checkpoint(path, restored);
    ASSERT_EQ(ids.size(), 2U);
    EXPECT_NE(ids.at(70), original);
    start(1, &restored);
    vimp::Client late(network, logger);
    connect(late, "Restored");
    ASSERT_TRUE(until([&] {
        const auto worker = rendered_entity(late, ids.at(90));
        return worker && worker->position == vimp::Position{-4.5, 2, 1} &&
               worker->kind == Npc && worker->state == Working && worker->status.health == 68 &&
               has_state(late, ids.at(70), Prop, Open);
    }));
    const auto expired = ids.at(70);
    ASSERT_TRUE(restored.despawn_entity(expired));
    const auto replacement = restored.spawn_entity({1, 2, 3}, Prop);
    ASSERT_TRUE(replacement);
    EXPECT_NE(*replacement, expired);
    EXPECT_FALSE(restored.update_entity(expired, {}));
    EXPECT_FALSE(restored.despawn_entity(expired));
    EXPECT_EQ(restored.position(*replacement), (vimp::Position{1, 2, 3}));
    EXPECT_TRUE(until([&] {
        return !rendered_entity(late, expired) && rendered_entity(late, *replacement);
    }));
}

TEST_F(NetworkTest, StaticEntitiesMatchForExistingAndJoiningClientsAcrossFragments) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false, p::max_world_entities);
    world.initialize();
    const ResetServerOnExit cleanup{server};
    start(2, &world);
    vimp::Client existing(network, logger), joining(network, logger);
    connect(existing, "Existing");
    ASSERT_TRUE(until([&] { return existing.latest_snapshot().has_value(); }));
    std::vector<vimp::Entity> expected;
    for (int i = 0; i < 21; ++i) {
        const vimp::Position position{static_cast<double>(i), 2, 0.25};
        const auto kind = i % 2 ? Object : Prop;
        const auto id = world.spawn_entity(position, kind);
        ASSERT_TRUE(id);
        const auto state = i == 10 ? Open : Idle;
        if (state == Open)
            ASSERT_TRUE(world.set_state(*id, state));
        expected.push_back({*id, position, kind, state});
    }
    const auto matches = [&](const vimp::Client &viewer) {
        const auto scene = viewer.render_world(vimp::Clock::now());
        if (!scene || scene->entities.size() != expected.size())
            return false;
        for (const auto &item : expected) {
            const auto found = std::ranges::find(scene->entities, item.id, &vimp::Entity::id);
            if (found == scene->entities.end() || found->position != item.position ||
                found->kind != item.kind || found->state != item.state)
                return false;
        }
        return true;
    };
    ASSERT_TRUE(until([&] { return matches(existing); }));
    connect(joining, "Joining");
    ASSERT_TRUE(until([&] { return matches(existing) && matches(joining); }));
    const auto last = world.spawn_entity({-1, 0, 0}, Object);
    ASSERT_TRUE(last);
    expected.push_back({*last, {-1, 0, 0}, Object, Idle});
    ASSERT_TRUE(until([&] { return matches(existing) && matches(joining); }));
    const auto before = existing.latest_snapshot()->sequence;
    const auto other = joining.latest_snapshot()->sequence;
    ASSERT_TRUE(until([&] {
        return existing.latest_snapshot() && joining.latest_snapshot() &&
               existing.latest_snapshot()->sequence > before && joining.latest_snapshot()->sequence > other;
    }));
    EXPECT_TRUE(matches(existing));
    EXPECT_TRUE(matches(joining));
}

TEST_F(NetworkTest, PropInteractionsTargetOnlyTheReachableInstance) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit cleanup{server};
    const auto left = world.spawn_entity({-2, 0, 0}, Prop);
    const auto right = world.spawn_entity({2, 0, 0}, Prop);
    const auto distant = world.spawn_entity({0, 0, 2.01}, Prop);
    ASSERT_TRUE(left && right && distant);
    start(2, &world);
    vimp::Client actor(network, logger), watcher(network, logger);
    constexpr auto playing = p::observation_capabilities | p::player_movement_capability |
                             p::prop_state_capability;
    connect(actor, "Actor", {playing, playing});
    connect(watcher, "Watcher");
    const auto both = [&](vimp::EntityState state) {
        for (const auto *viewer : {&actor, &watcher})
            if (!has_state(*viewer, *left, Prop, state) || !has_state(*viewer, *right, Prop, Idle) ||
                !has_state(*viewer, *distant, Prop, Idle))
                return false;
        return true;
    };
    ASSERT_TRUE(until([&] { return actor.player_entity() && both(Idle); }));
    const auto player = *actor.player_entity();
    EXPECT_FALSE(world.interact_prop(*left, *right, true));
    EXPECT_FALSE(world.interact_prop(player, player, true));
    EXPECT_FALSE(world.interact_prop(player, *distant, true));
    ASSERT_TRUE(world.interact_prop(player, *left, true));
    ASSERT_TRUE(world.interact_prop(player, *left, true));
    ASSERT_TRUE(until([&] { return both(Open); }));
    ASSERT_TRUE(world.interact_prop(player, *left, false));
    ASSERT_TRUE(until([&] { return both(Idle); }));
    ASSERT_TRUE(world.despawn_entity(*left));
    const auto replacement = world.spawn_entity({-2, 0, 0}, Prop);
    ASSERT_TRUE(replacement && replacement != left);
    EXPECT_FALSE(world.interact_prop(player, *left, true));
    ASSERT_TRUE(until([&] {
        return !rendered_entity(watcher, *left) && has_state(watcher, *replacement, Prop, Idle);
    }));
}

TEST_F(NetworkTest, ObjectStateAndPositionStayInsideTheRelevantView) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    config.snapshotRateHz = 20;
    config.interestRadius = 6;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit cleanup{server};
    const auto object = world.spawn_entity({1, 0, 0});
    const auto vehicle = world.spawn_entity({60, 0, 0}, Vehicle);
    ASSERT_TRUE(object && vehicle);
    start(4, &world, vehicle);
    vimp::Client a(network, logger), b(network, logger), old(network, logger), farViewer(network, logger);
    constexpr auto driving = p::world_capabilities | p::object_state_capability;
    connect(a, "First");
    connect(b, "Second");
    connect(old, "Previous", {p::observation_capabilities, p::observation_capabilities});
    connect(farViewer, "Far", {driving, driving});
    const auto nearby = [&](double x, vimp::EntityState state) {
        for (const auto *viewer : {&a, &b, &old}) {
            const auto item = rendered_entity(*viewer, *object);
            if (!item || item->position.x != x || item->kind != Object ||
                item->state != (viewer == &old ? Idle : state))
                return false;
        }
        return farViewer.player_entity() == vehicle && !rendered_entity(farViewer, *object);
    };
    ASSERT_TRUE(until([&] { return nearby(1, Idle); }));
    ASSERT_TRUE(world.set_state(*object, Active));
    ASSERT_TRUE(world.update_entity(*object, {3, 0, 0}));
    ASSERT_TRUE(until([&] { return nearby(3, Active); }));
    ASSERT_TRUE(world.update_entity(*object, {61, 0, 0}));
    ASSERT_TRUE(until([&] {
        return has_state(farViewer, *object, Object, Active) && !rendered_entity(a, *object) &&
               !rendered_entity(b, *object) && !rendered_entity(old, *object);
    }));
    ASSERT_TRUE(world.set_state(*object, Idle));
    ASSERT_TRUE(until([&] { return has_state(farViewer, *object, Object, Idle); }));
    ASSERT_TRUE(world.update_entity(*object, {-2, 0, 0}));
    ASSERT_TRUE(until([&] { return nearby(-2, Idle); }));
}

TEST_F(NetworkTest, AnimalsReplicateMovementAndIndependentActivities) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit cleanup{server};
    const auto moving = world.spawn_entity({1, 0, 0}, Animal);
    const auto resting = world.spawn_entity({0, -1, 0}, Animal);
    ASSERT_TRUE(moving && resting);
    ASSERT_TRUE(world.set_state(*moving, Grazing));
    EXPECT_FALSE(world.set_state(*resting, Driving));
    start(2, &world);
    vimp::Client a(network, logger), b(network, logger);
    connect(a, "First");
    constexpr auto plain = p::observation_capabilities | p::animal_state_capability;
    connect(b, "Second", {plain, plain});
    const auto both = [&](vimp::EntityState state, vimp::Position position) {
        for (const auto *viewer : {&a, &b}) {
            const auto actor = rendered_entity(*viewer, *moving);
            if (!actor || actor->kind != Animal || actor->state != state ||
                actor->position != position || !has_state(*viewer, *resting, Animal, Idle))
                return false;
        }
        return true;
    };
    ASSERT_TRUE(until([&] { return both(Grazing, {1, 0, 0}); }));
    ASSERT_TRUE(world.set_state(*moving, Walking));
    ASSERT_TRUE(world.update_entity(*moving, {1.5, 0, 0}));
    ASSERT_TRUE(until([&] { return both(Walking, {1.5, 0, 0}); }));
    ASSERT_TRUE(world.set_state(*moving, Running));
    ASSERT_TRUE(world.update_entity(*moving, {4, 1, 0.25}));
    ASSERT_TRUE(until([&] { return both(Running, {4, 1, 0.25}); }));
    ASSERT_TRUE(world.set_state(*moving, Idle));
    ASSERT_TRUE(until([&] { return both(Idle, {4, 1, 0.25}); }));
}

TEST_F(NetworkTest, OfficersFollowEachObserversAreaOfInterest) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    config.interestRadius = 6;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit cleanup{server};
    const auto vehicle = world.spawn_entity({80, 0, 0}, Vehicle);
    const auto first = world.spawn_entity({2, 0, 0}, Officer);
    const auto second = world.spawn_entity({78, 0, 0}, Officer);
    ASSERT_TRUE(vehicle && first && second);
    ASSERT_TRUE(world.set_state(*first, Patrolling));
    ASSERT_TRUE(world.set_state(*second, Assisting));
    EXPECT_FALSE(world.set_state(*first, Driving));
    start(2, &world, vehicle);
    vimp::Client local(network, logger), remote(network, logger);
    constexpr auto driving = p::world_capabilities | p::officer_state_capability;
    connect(local, "Local");
    connect(remote, "Remote", {driving, driving});
    const auto isolated = [&](vimp::EntityState a, vimp::EntityState b) {
        return has_state(local, *first, Officer, a) && !rendered_entity(local, *second) &&
               has_state(remote, *second, Officer, b) && !rendered_entity(remote, *first);
    };
    ASSERT_TRUE(until([&] { return isolated(Patrolling, Assisting); }));
    ASSERT_TRUE(world.set_state(*first, Assisting));
    ASSERT_TRUE(world.set_state(*second, Idle));
    ASSERT_TRUE(until([&] { return isolated(Assisting, Idle); }));
    ASSERT_TRUE(world.update_entity(*first, {81, 0, 0}));
    ASSERT_TRUE(until([&] {
        return !rendered_entity(local, *first) && !rendered_entity(local, *second) &&
               has_state(remote, *first, Officer, Assisting) && has_state(remote, *second, Officer, Idle);
    }));
    ASSERT_TRUE(world.set_state(*first, Patrolling));
    ASSERT_TRUE(until([&] { return has_state(remote, *first, Officer, Patrolling); }));
    EXPECT_FALSE(rendered_entity(local, *first));
    ASSERT_TRUE(world.update_entity(*first, {-2, 0, 0}));
    ASSERT_TRUE(until([&] { return isolated(Patrolling, Idle); }));
    EXPECT_EQ(remote.player_entity(), vehicle);
}

TEST_F(NetworkTest, TrafficTripsReplicateFromSpawnToRetirement) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit cleanup{server};
    start(2, &world);
    vimp::Client a(network, logger), b(network, logger);
    connect(a, "First");
    connect(b, "Second");
    ASSERT_TRUE(until([&] { return a.latest_snapshot() && b.latest_snapshot(); }));
    vimp::EntityId remaining{};
    {
        vimp::MockTraffic traffic(world);
        EXPECT_THROW(traffic.spawn({}, {1, 0, 0}, 0ms), std::invalid_argument);
        EXPECT_THROW(traffic.spawn({}, {2e6, 0, 0}, 2s), std::invalid_argument);
        EXPECT_THROW(traffic.advance(-1ms), std::invalid_argument);
        EXPECT_TRUE(world.entities().empty());
        const auto east = traffic.spawn({-4, 1, 0}, {4, 1, 0}, 2s);
        const auto west = traffic.spawn({4, -1, 0}, {-4, -1, 0}, 4s);
        ASSERT_TRUE(east && west);
        remaining = *west;
        const auto at = [&](vimp::EntityId id, vimp::Position position) {
            for (const auto *client : {&a, &b}) {
                const auto car = rendered_entity(*client, id);
                if (!car || car->kind != Traffic || car->state != Driving || car->position != position)
                    return false;
            }
            return true;
        };
        ASSERT_TRUE(until([&] { return at(*east, {-4, 1, 0}) && at(*west, {4, -1, 0}); }));
        traffic.advance(1s);
        ASSERT_TRUE(until([&] { return at(*east, {0, 1, 0}) && at(*west, {2, -1, 0}); }));
        traffic.advance(1s);
        ASSERT_TRUE(until([&] {
            return !rendered_entity(a, *east) && !rendered_entity(b, *east) && at(*west, {0, -1, 0});
        }));
        EXPECT_FALSE(world.position(*east));
    }
    ASSERT_TRUE(until([&] { return !rendered_entity(a, remaining) && !rendered_entity(b, remaining); }));
    EXPECT_TRUE(world.entities().empty());
    EXPECT_EQ(a.state(), vimp::ClientState::Active);
    EXPECT_EQ(b.state(), vimp::ClientState::Active);
}

TEST_F(NetworkTest, NpcStatesRemainIndependentInMixedViews) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    config.snapshotRateHz = 20;
    config.interestRadius = 10;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit cleanup{server};
    const auto clerk = world.spawn_entity({1, 0, 0}, Npc);
    const auto guest = world.spawn_entity({2, 0, 0}, Npc);
    const auto walker = world.spawn_entity({3, 0, 0}, Pedestrian);
    ASSERT_TRUE(clerk && guest && walker);
    ASSERT_TRUE(world.set_state(*clerk, Working));
    ASSERT_TRUE(world.set_state(*walker, Walking));
    EXPECT_FALSE(world.set_state(*clerk, Walking));
    EXPECT_FALSE(world.set_state(*walker, Talking));
    start(4, &world);
    vimp::Client all(network, logger), actors(network, logger), walkers(network, logger),
        late(network, logger);
    constexpr auto npc = p::observation_capabilities | p::npc_state_capability;
    constexpr auto ped = p::observation_capabilities | p::pedestrian_state_capability;
    connect(all, "All");
    connect(actors, "Actors", {npc, npc});
    connect(walkers, "Walkers", {ped, ped});
    const auto matches = [&](vimp::EntityState a, vimp::EntityState b) {
        for (const auto *viewer : {&all, &actors})
            if (!has_state(*viewer, *clerk, Npc, a) || !has_state(*viewer, *guest, Npc, b))
                return false;
        return has_state(actors, *walker, Object, Idle) &&
               has_state(walkers, *walker, Pedestrian, Walking) &&
               has_state(all, *walker, Pedestrian, Walking) &&
               has_state(walkers, *clerk, Object, Idle) && has_state(walkers, *guest, Object, Idle);
    };
    ASSERT_TRUE(until([&] { return matches(Working, Idle); }));
    ASSERT_TRUE(world.set_state(*guest, Talking));
    ASSERT_TRUE(until([&] { return matches(Working, Talking); }));
    ASSERT_TRUE(world.set_state(*clerk, Talking));
    ASSERT_TRUE(until([&] { return matches(Talking, Talking); }));
    connect(late, "Late");
    ASSERT_TRUE(until([&] {
        return has_state(late, *clerk, Npc, Talking) && has_state(late, *guest, Npc, Talking);
    }));
    ASSERT_TRUE(world.set_state(*guest, Idle));
    ASSERT_TRUE(world.set_state(*clerk, Working));
    ASSERT_TRUE(until([&] {
        return matches(Working, Idle) && has_state(late, *clerk, Npc, Working) &&
               has_state(late, *guest, Npc, Idle);
    }));
}

TEST_F(NetworkTest, GlobalPedestrianStateDeltaKeepsLegacyViewCompatible) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit cleanup{server};
    const auto id = world.spawn_entity({}, Pedestrian);
    ASSERT_TRUE(id);
    for (int i = 0; i < 8; ++i)
        ASSERT_TRUE(world.spawn_entity({0, 1, 0}, Object));
    start(2, &world);
    vimp::Client current(network, logger), previous(network, logger);
    constexpr auto old = p::observation_capabilities | p::world_delta_capability;
    connect(previous, "Previous", {old, old});
    connect(current, "Current", {old | p::pedestrian_state_capability, old});
    const auto visible = [&](vimp::EntityState state) {
        const auto actor = rendered_entity(current, *id);
        const auto compatible = rendered_entity(previous, *id);
        return actor && actor->kind == Pedestrian && actor->state == state &&
               compatible && compatible->kind == Object && compatible->state == Idle;
    };
    ASSERT_TRUE(until([&] { return visible(Idle); }));
    ASSERT_TRUE(world.set_state(*id, Walking));
    ASSERT_TRUE(until([&] { return visible(Walking); }));
    EXPECT_GT(server->stats().worldDeltasSent, 0U);
    ASSERT_TRUE(world.set_state(*id, Idle));
    ASSERT_TRUE(until([&] { return visible(Idle); }));
}

TEST_F(NetworkTest, PedestrianKeepsIdentityAndCurrentStateAcrossZones) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    config.interestRadius = 6;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit cleanup{server};
    const auto id = world.spawn_entity({2, 0, 0}, Pedestrian);
    ASSERT_TRUE(id);
    for (int i = 0; i < 8; ++i)
        ASSERT_TRUE(world.spawn_entity({0, 1, 0}, Object));
    start(3, &world);
    vimp::Client current(network, logger), previous(network, logger), compact(network, logger);
    constexpr auto old = p::observation_capabilities | p::world_delta_capability;
    constexpr auto narrow = p::base_capabilities | p::position_snapshot_capability |
                            p::world_catalog_capability;
    connect(current, "Current");
    connect(previous, "Previous", {old, old});
    connect(compact, "Compact", {narrow, narrow});
    const auto visible = [&](double x, vimp::EntityState state) {
        for (const auto *viewer : {&current, &previous, &compact}) {
            const auto entity = rendered_entity(*viewer, *id);
            if (!entity || entity->position.x != x ||
                entity->kind != (viewer == &current ? Pedestrian : Object) ||
                entity->state != (viewer == &current ? state : Idle))
                return false;
        }
        return true;
    };
    ASSERT_TRUE(until([&] { return visible(2, Idle); }));
    EXPECT_FALSE(world.set_state(*id, static_cast<vimp::EntityState>(255)));
    ASSERT_TRUE(world.set_state(*id, Walking));
    ASSERT_TRUE(until([&] { return visible(2, Walking); }));
    ASSERT_TRUE(world.update_entity(*id, {3, 0, 0}));
    ASSERT_TRUE(until([&] { return visible(3, Walking); }));
    ASSERT_TRUE(world.update_entity(*id, {40, 0, 0}));
    const auto hidden = [&] {
        return !rendered_entity(current, *id) && !rendered_entity(previous, *id) &&
               !rendered_entity(compact, *id);
    };
    ASSERT_TRUE(until(hidden));
    ASSERT_TRUE(world.set_state(*id, Idle));
    ASSERT_TRUE(world.update_entity(*id, {-3, 0, 0}));
    ASSERT_TRUE(until([&] { return visible(-3, Idle); }));
    ASSERT_TRUE(world.despawn_entity(*id));
    ASSERT_TRUE(until(hidden));
    const auto replacement = world.spawn_entity({}, Object);
    ASSERT_TRUE(replacement);
    EXPECT_NE(*id, *replacement);
    EXPECT_FALSE(world.set_state(*id, Walking));
    EXPECT_FALSE(world.set_state(*replacement, Walking));
    for (const auto *viewer : {&current, &previous, &compact})
        EXPECT_EQ(viewer->state(), vimp::ClientState::Active);
}

TEST_F(NetworkTest, ReplicatesPlayerLifecycleOnlyToRelevantObservers) {
    config.interestRadius = 6;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const ResetServerOnExit cleanup{server};
    const auto distantVehicle = world.spawn_entity({80, 0, 0}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(distantVehicle);
    start(4, &world, distantVehicle);
    vimp::Client observer(network, logger), distant(network, logger), player(network, logger);
    constexpr auto walking = p::observation_capabilities | p::player_movement_capability;
    constexpr auto driving = walking | p::vehicle_control_capability;
    connect(observer, "Observer");
    connect(distant, "Distant", {driving, driving});
    ASSERT_TRUE(until([&] {
        return observer.latest_snapshot() && distant.latest_snapshot() &&
               distant.player_entity() == distantVehicle;
    }));
    connect(player, "Player", {walking, walking});
    ASSERT_TRUE(until([&] { return player.player_entity() && rendered_entity(observer, *player.player_entity()); }));
    const auto avatar = *player.player_entity();
    EXPECT_EQ(rendered_entity(observer, avatar)->kind, vimp::EntityKind::Player);
    EXPECT_EQ(rendered_entity(observer, avatar)->position, vimp::Position{});
    EXPECT_FALSE(rendered_entity(distant, avatar));

    ASSERT_TRUE(player.move(vimp::MoveDirection::East));
    ASSERT_TRUE(player.move(vimp::MoveDirection::North));
    ASSERT_TRUE(until([&] {
        const auto entity = rendered_entity(observer, avatar);
        return entity && entity->position == vimp::Position{0.25, 0.25, 0};
    }));
    EXPECT_FALSE(rendered_entity(distant, avatar));
    player.disconnect();
    ASSERT_TRUE(until([&] {
        return player.state() == vimp::ClientState::Closed && !rendered_entity(observer, avatar);
    }));
    EXPECT_FALSE(world.position(avatar));
    EXPECT_FALSE(rendered_entity(distant, avatar));
    EXPECT_EQ(observer.state(), vimp::ClientState::Active);
    EXPECT_EQ(distant.state(), vimp::ClientState::Active);
}

TEST_F(NetworkTest, InterestReevaluatesThePinnedEntityWhenAPlayerBoardsInPlace) {
    config.interestRadius = 1;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false, p::max_world_entities + 2);
    world.initialize();
    const ResetServerOnExit cleanup{server};
    for (std::size_t index = 0; index < p::max_world_entities; ++index)
        ASSERT_TRUE(world.spawn_entity({}, vimp::EntityKind::Object));
    const auto vehicle = world.spawn_entity({}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(vehicle);
    start(2, &world, vehicle);
    vimp::Client player(network, logger);
    constexpr auto capabilities = dynamicVehicleCapabilities | p::world_delta_capability;
    connect(player, "Driver", {capabilities, capabilities});
    ASSERT_TRUE(until([&] { return player.player_entity() && player.latest_snapshot(); }));
    const auto character = *player.player_entity();
    const auto initial = player.latest_snapshot()->sequence;
    const auto sees = [&](vimp::EntityId id) {
        const auto &entities = player.latest_snapshot()->entities;
        return std::ranges::find(entities, id, &p::EntityPosition::id) != entities.end();
    };
    ASSERT_TRUE(sees(character));
    ASSERT_FALSE(sees(*vehicle));
    const auto stationary = vimp::capture_world(world.entities(), vimp::max_simulated_entities);
    ASSERT_TRUE(stationary);
    const auto session = player.session();
    ASSERT_TRUE(vehicle_action(player, p::VehicleActionKind::EnterDriver,
                               p::VehicleActionStatus::Applied, *vehicle));
    ASSERT_TRUE(until([&] { return sees(*vehicle) && !sees(character); }));
    EXPECT_EQ(vimp::capture_world(world.entities(), vimp::max_simulated_entities), stationary);
    EXPECT_EQ(player.session(), session);
    EXPECT_EQ(player.latest_snapshot()->entities.size(), p::max_world_entities);
    EXPECT_LT(player.latest_snapshot()->sequence, initial + 6);
}

TEST_F(NetworkTest, InterestMeasuresFirstFramePayloadWithTheSameWorld) {
    config.snapshotRateHz = 1;
    vimp::MockGameAdapter world(false, p::max_world_entities);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    for (int i = 0; i < 64; ++i)
        ASSERT_TRUE(world.spawn_entity({i < 8 ? i * 0.5 : 100.0 + i, 0, 0}));
    const auto first_frame = [&](std::uint32_t radius) {
        config.interestRadius = radius;
        start(32, &world);
        vimp::Client observer(network, logger);
        connect(observer, "Observer", {p::observation_capabilities, p::base_capabilities});
        const auto received = until([&] { return observer.latest_snapshot().has_value(); });
        EXPECT_TRUE(received);
        const auto count =
            observer.latest_snapshot() ? observer.latest_snapshot()->entities.size() : 0;
        const auto bytes = server->stats().worldFragmentBytes;
        observer.disconnect();
        EXPECT_TRUE(until([&] { return observer.state() == vimp::ClientState::Closed; }));
        clients.clear();
        server->stop();
        return std::pair{count, bytes};
    };
    const auto full = first_frame(0);
    const auto scoped = first_frame(6);
    EXPECT_EQ(full.first, 64U);
    EXPECT_EQ(scoped.first, 8U);
    EXPECT_EQ(full.second, 1561U);
    EXPECT_EQ(scoped.second, 199U);
    RecordProperty("full_fragment_bytes", std::to_string(full.second));
    RecordProperty("scoped_fragment_bytes", std::to_string(scoped.second));
}

TEST_F(NetworkTest, InterestLimitsADenseWorldToTheNearestEntities) {
    config.interestRadius = 3;
    vimp::MockGameAdapter world(false, vimp::max_simulated_entities);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    for (std::size_t i = 0; i < vimp::max_simulated_entities; ++i)
        ASSERT_TRUE(world.spawn_entity({static_cast<double>(i) / 100.0, 0, 0}));
    ASSERT_FALSE(world.spawn_entity({}));
    start(32, &world);
    vimp::Client observer(network, logger);
    connect(observer);
    ASSERT_TRUE(until([&] { return observer.latest_snapshot().has_value(); }));
    const auto &entities = observer.latest_snapshot()->entities;
    ASSERT_EQ(entities.size(), p::max_world_entities);
    for (std::size_t i = 0; i < entities.size(); ++i)
        EXPECT_EQ(entities[i].xMm, static_cast<int>(i) * 10);
}

TEST_F(NetworkTest, InterestEncodesIdenticalViewsOnceWithDistinctSessions) {
    config.interestRadius = 6;
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto entity = world.spawn_entity({1, 0, 0});
    ASSERT_TRUE(entity);
    start(2, &world);
    vimp::Client one(network, logger), two(network, logger);
    connect(one, "One");
    connect(two, "Two");
    ASSERT_TRUE(until([&] { return one.latest_snapshot() && two.latest_snapshot(); }));

    const auto before = server->stats();
    ASSERT_TRUE(world.update_entity(*entity, {2, 0, 0}));
    const std::vector<p::EntityPosition> updated{{*entity, 2000, 0, 0}};
    ASSERT_TRUE(until([&] {
        return one.latest_snapshot()->entities == updated && two.latest_snapshot()->entities == updated;
    }));
    ASSERT_NE(one.session(), two.session());
    EXPECT_EQ(one.latest_snapshot()->session, one.session());
    EXPECT_EQ(two.latest_snapshot()->session, two.session());
    EXPECT_EQ(one.latest_snapshot()->sequence, two.latest_snapshot()->sequence);
    EXPECT_EQ(server->stats().worldFragmentsEncoded - before.worldFragmentsEncoded, 1U);
    EXPECT_EQ(server->stats().worldFragmentsSent - before.worldFragmentsSent, 2U);
}

TEST_F(NetworkTest, InterestRecoversAnEmptyViewAfterTheExitUpdateIsLost) {
    config.interestRadius = 6;
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto entity = world.spawn_entity({1, 0, 0});
    ASSERT_TRUE(entity);
    start(2, &world);
    vimp::Client observer(network, logger);
    connect(observer);
    ASSERT_TRUE(until([&] { return observer.latest_snapshot().has_value(); }));
    ASSERT_EQ(observer.latest_snapshot()->entities.size(), 1U);
    const auto initial = observer.latest_snapshot()->sequence;
    const auto fragmentsBeforeExit = server->stats().worldFragmentsSent;
    {
        NetworkImpairment impairment(100, 0);
        ASSERT_TRUE(world.update_entity(*entity, {40, 0, 0}));
        const auto restore = vimp::Clock::now() + 260ms;
        ASSERT_TRUE(until([&] { return vimp::Clock::now() >= restore; }));
        EXPECT_GT(server->stats().worldFragmentsSent, fragmentsBeforeExit);
        EXPECT_EQ(observer.latest_snapshot()->sequence, initial);
        EXPECT_EQ(observer.latest_snapshot()->entities.size(), 1U);
    }
    ASSERT_TRUE(until([&] { return observer.latest_snapshot()->entities.empty(); }, 1000ms));
    EXPECT_GT(observer.latest_snapshot()->sequence, initial + 1);
    EXPECT_EQ(observer.state(), vimp::ClientState::Active);
}

TEST_F(NetworkTest, AuthorityHandoffKeepsPassengerAndSeparatesFormerDriversInput) {
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto car = world.spawn_entity({1, 0, 0}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(car);
    start(3, &world, car);
    vimp::Client first(network, logger), second(network, logger), rider(network, logger);
    constexpr auto caps = dynamicVehicleCapabilities;
    connect(first, "First", {caps, caps});
    connect(second, "Second", {caps, caps});
    connect(rider, "Rider", {caps, caps});
    ASSERT_TRUE(until([&] { return first.player_entity() && second.player_entity() && rider.player_entity(); }));
    const auto avatar = *first.player_entity();
    const auto passenger = *rider.player_entity();
    using Action = p::VehicleActionKind;
    using Status = p::VehicleActionStatus;
    ASSERT_TRUE(vehicle_action(first, Action::EnterDriver, Status::Applied, *car));
    ASSERT_TRUE(vehicle_action(rider, Action::EnterPassenger, Status::Applied, *car));
    ASSERT_TRUE(first.move(vimp::MoveDirection::East));
    const vimp::Position stop{1.5, 0, 0};
    ASSERT_TRUE(until([&] { return world.position(passenger) == stop; }));
    ASSERT_TRUE(vehicle_action(first, Action::Exit, Status::Applied));
    ASSERT_TRUE(vehicle_action(second, Action::EnterDriver, Status::Applied, *car));
    ASSERT_TRUE(vehicle_action(first, Action::EnterDriver, Status::Occupied, *car));
    EXPECT_EQ(world.position(*car), stop);
    ASSERT_TRUE(first.move(vimp::MoveDirection::East));
    ASSERT_TRUE(second.move(vimp::MoveDirection::North));
    const vimp::Position arrival{1.5, 0.5, 0}, walked{2.75, 0, 0};
    ASSERT_TRUE(until([&] {
        return world.position(avatar) == walked && world.position(passenger) == arrival;
    }));
    EXPECT_EQ(world.position(*car), arrival);
    EXPECT_EQ(second.player_entity(), car);
    EXPECT_EQ(first.player_entity(), avatar);
    EXPECT_EQ(rider.vehicle_seat(), 1);
    EXPECT_EQ(server->stats().sessions, 3U);
}

TEST_F(NetworkTest, CullingRestoresOnlyCurrentActorStateAfterHiddenChanges) {
    config.interestRadius = 8;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto actor = world.spawn_entity({8, 0, 0}, vimp::EntityKind::Npc);
    const auto marker = world.spawn_entity({});
    ASSERT_TRUE(actor && marker);
    start(1, &world);
    vimp::Client viewer(network, logger);
    connect(viewer);
    ASSERT_TRUE(until([&] { return rendered_entity(viewer, *actor).has_value(); }));
    ASSERT_TRUE(world.update_entity(*actor, {9.01, 0, 0}));
    ASSERT_TRUE(until([&] { return !rendered_entity(viewer, *actor); }));
    ASSERT_TRUE(world.set_health(*actor, 31));
    ASSERT_TRUE(world.update_entity(*actor, {8.5, 0, 0}));
    ASSERT_TRUE(world.update_entity(*marker, {1, 0, 0}));
    ASSERT_TRUE(until([&] {
        const auto &frame = viewer.latest_snapshot();
        return frame && frame->entities.size() == 1 && frame->entities.front().id == *marker &&
               frame->entities.front().xMm == 1000;
    }));
    EXPECT_FALSE(rendered_entity(viewer, *actor));
    ASSERT_TRUE(world.set_health(*actor, 73));
    ASSERT_TRUE(world.update_entity(*actor, {-8, 0, 0}));
    ASSERT_TRUE(until([&] {
        const auto visible = rendered_entity(viewer, *actor);
        if (!visible)
            return false;
        EXPECT_EQ(visible->status.health, 73);
        EXPECT_EQ(visible->position.x, -8);
        return true;
    }));
    EXPECT_EQ(server->stats().sessions, 1U);
}

TEST_F(NetworkTest, FreshReconnectRetiresOldNetworkIdInEveryObserverView) {
    vimp::MockGameAdapter world(false, 2);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    start(3, &world);
    vimp::Client player(network, logger), witness(network, logger), other(network, logger);
    constexpr auto caps = p::observation_capabilities | p::player_movement_capability;
    connect(witness, "Witness");
    connect(other, "Other", {caps, caps});
    connect(player, "Returning", {caps, caps});
    ASSERT_TRUE(until([&] {
        return player.player_entity() && other.player_entity() &&
               rendered_entity(witness, *player.player_entity()) &&
               rendered_entity(other, *player.player_entity());
    }));
    const auto retired = *player.player_entity();
    const auto stable = *other.player_entity();
    const auto session = player.session();
    ASSERT_NE(stable, retired);
    player.disconnect();
    ASSERT_TRUE(until([&] {
        return player.state() == vimp::ClientState::Closed && !world.position(retired) &&
               !rendered_entity(witness, retired) && !rendered_entity(other, retired);
    }));
    player.connect("127.0.0.1", config.port, "Returning", {caps, caps});
    ASSERT_TRUE(until([&] {
        return player.player_entity() && rendered_entity(witness, *player.player_entity()) &&
               rendered_entity(other, *player.player_entity()) && rendered_entity(player, stable);
    }));
    EXPECT_NE(player.session(), session);
    EXPECT_NE(*player.player_entity(), retired);
    EXPECT_NE(*player.player_entity(), stable);
    EXPECT_EQ(other.player_entity(), stable);
    EXPECT_FALSE(world.update_entity(retired, {5, 0, 0}));
    EXPECT_FALSE(rendered_entity(witness, retired));
    EXPECT_FALSE(rendered_entity(other, retired));
    EXPECT_EQ(world.entities().size(), 2U);
}

TEST_F(NetworkTest, ConflictingPropWritesFollowTheSameServerOrderForBothActors) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto door = world.spawn_entity({1, 0, 0}, Prop);
    ASSERT_TRUE(door);
    start(2, &world);
    std::vector<bool> accepted, left, right;
    server->set_prop_handler([&](auto actor, auto target, bool open) {
        if (!world.interact_prop(actor, target, open))
            return false;
        accepted.push_back(open);
        return true;
    });
    vimp::Client first(network, logger), second(network, logger);
    first.set_interaction_sink([&](const auto &event) { left.push_back(event.open); });
    second.set_interaction_sink([&](const auto &event) { right.push_back(event.open); });
    constexpr auto caps = p::observation_capabilities | p::player_movement_capability |
                          p::prop_state_capability | p::interaction_capability;
    connect(first, "First", {caps, caps});
    connect(second, "Second", {caps, caps});
    ASSERT_TRUE(until([&] {
        return first.player_entity() && second.player_entity() &&
               rendered_entity(first, *second.player_entity()) && rendered_entity(second, *first.player_entity());
    }));
    for (const bool open : {true, false}) {
        const auto count = accepted.size() + 2;
        ASSERT_TRUE(first.request_prop(*door, open));
        ASSERT_TRUE(second.request_prop(*door, !open));
        ASSERT_TRUE(until([&] { return left.size() == count && right.size() == count; }));
        ASSERT_EQ(accepted.size(), count);
        EXPECT_NE(accepted[count - 2], accepted.back());
        EXPECT_EQ(left, accepted);
        EXPECT_EQ(right, accepted);
        const auto state = accepted.back() ? Open : Idle;
        ASSERT_TRUE(until([&] {
            return has_state(first, *door, Prop, state) && has_state(second, *door, Prop, state);
        }));
    }
}

TEST_F(NetworkTest, RetiredVehicleReleasesLegacyDriverAndPassengerWithoutRebindingReplacement) {
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto car = world.spawn_entity({1, 0, 0}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(car);
    start(3, &world, car);
    vimp::Client driver(network, logger), rider(network, logger), viewer(network, logger);
    connect(driver, "Legacy", {p::world_capabilities, p::world_capabilities});
    connect(rider, "Passenger", {dynamicVehicleCapabilities, dynamicVehicleCapabilities});
    connect(viewer, "Observer");
    ASSERT_TRUE(until([&] {
        return driver.player_entity() == car && rider.player_entity() && rendered_entity(viewer, *car);
    }));
    ASSERT_TRUE(vehicle_action(rider, p::VehicleActionKind::EnterPassenger,
                               p::VehicleActionStatus::Applied, *car));
    const auto avatar = *rider.player_entity();
    ASSERT_TRUE(world.despawn_entity(*car));
    const auto replacement = world.spawn_entity({}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(replacement);
    ASSERT_NE(car, replacement);
    ASSERT_TRUE(until([&] {
        return server->player_count() == 1 && !world.position(avatar) &&
               !rendered_entity(viewer, *car) && !rendered_entity(viewer, avatar) &&
               rendered_entity(viewer, *replacement);
    }));
    EXPECT_EQ(world.entities().size(), 1U);
    EXPECT_EQ(viewer.state(), vimp::ClientState::Active);
}

TEST_F(NetworkTest, RetiredVehicleCancelsSuspendedDriverReservationImmediately) {
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto car = world.spawn_entity({}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(car);
    start(1, &world, car);
    vimp::Client driver(network, logger);
    constexpr auto caps = p::world_capabilities | p::vehicle_seating_capability;
    connect(driver, "Reserved", {caps, caps, {}, 2});
    ASSERT_TRUE(until([&] { return driver.player_entity() == car; }));
    const NetworkImpairment loss(100, 0);
    ASSERT_TRUE(until([&] {
        return driver.state() == vimp::ClientState::WaitingToReconnect && server->connection_count() == 0;
    }));
    ASSERT_EQ(server->player_count(), 1U);
    ASSERT_TRUE(world.despawn_entity(*car));
    server->poll();
    EXPECT_EQ(server->player_count(), 0U);
    EXPECT_TRUE(world.entities().empty());
}

TEST_F(NetworkTest, ConcurrentSeatClaimsAndDisconnectPreserveWorldInvariants) {
    using Action = p::VehicleActionKind;
    using Status = p::VehicleActionStatus;
    vimp::MockGameAdapter world(false, 4);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto car = world.spawn_entity({1, 0, 0}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(car);
    start(3, &world, car);
    vimp::Client left(network, logger), right(network, logger), rider(network, logger);
    constexpr auto caps = dynamicVehicleCapabilities;
    connect(left, "Left", {caps, caps});
    connect(right, "Right", {caps, caps});
    connect(rider, "Rider", {caps, caps});
    ASSERT_TRUE(until([&] { return left.player_entity() && right.player_entity() && rider.player_entity(); }));
    const auto a = *left.player_entity(), b = *right.player_entity(), passenger = *rider.player_entity();
    ASSERT_TRUE(left.request_vehicle(Action::EnterDriver, *car));
    ASSERT_TRUE(right.request_vehicle(Action::EnterDriver, *car));
    ASSERT_TRUE(rider.request_vehicle(Action::EnterPassenger, *car));
    ASSERT_TRUE(until([&] {
        return left.vehicle_action_result() && right.vehicle_action_result() && rider.vehicle_action_result();
    }));
    const bool won = left.vehicle_action_result()->status == Status::Applied;
    auto &winner = won ? left : right;
    auto &next = won ? right : left;
    const auto retired = won ? a : b;
    ASSERT_EQ(winner.vehicle_action_result()->status, Status::Applied);
    ASSERT_EQ(next.vehicle_action_result()->status, Status::Occupied);
    ASSERT_EQ(rider.vehicle_action_result()->status, Status::Applied);
    ASSERT_EQ(winner.player_entity(), car);
    ASSERT_FALSE(next.vehicle());
    ASSERT_TRUE(winner.move(vimp::MoveDirection::East));
    ASSERT_TRUE(until([&] { return world.position(passenger) == vimp::Position{1.5, 0, 0}; }));
    winner.disconnect();
    ASSERT_TRUE(until([&] { return server->player_count() == 2 && !world.position(retired); }));
    ASSERT_TRUE(vehicle_action(next, Action::EnterDriver, Status::Applied, *car));
    ASSERT_TRUE(next.move(vimp::MoveDirection::North));
    ASSERT_TRUE(until([&] {
        return world.position(passenger) == vimp::Position{1.5, 0.5, 0} &&
               !rendered_entity(rider, retired) && !rendered_entity(next, retired);
    }));
    EXPECT_EQ(world.position(*car), world.position(passenger));
    EXPECT_EQ(world.position(won ? b : a), world.position(passenger));
    EXPECT_EQ(world.entities().size(), 3U);
    EXPECT_EQ(rider.vehicle_seat(), 1U);
    EXPECT_EQ(server->stats().disconnections, 1U);
}

TEST_F(NetworkTest, AttachedPropFollowsLocalPredictionBeforeAcknowledgement) {
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto prop = world.spawn_entity({}, vimp::EntityKind::Prop).value();
    start(1, &world);
    vimp::Client player(network, logger);
    vimp::ConnectOptions options;
    options.requestedCapabilities |= p::player_movement_capability;
    connect(player, "Carrier", options);
    ASSERT_TRUE(until([&] { return player.player_entity().has_value(); }));
    const auto actor = *player.player_entity();
    ASSERT_TRUE(world.attach(prop, actor, {1, 2, 3}));
    ASSERT_TRUE(until([&] {
        const auto item = rendered_entity(player, prop);
        return item && item->parent == actor;
    }));
    ASSERT_TRUE(player.move(vimp::MoveDirection::East));
    EXPECT_EQ(player.prediction()->acknowledged(), 0u);
    EXPECT_EQ(rendered_entity(player, actor).value().position, (vimp::Position{0.25, 0, 0}));
    EXPECT_EQ(rendered_entity(player, prop).value().position, (vimp::Position{1.25, 2, 3}));
    EXPECT_EQ(world.position(prop), (vimp::Position{1, 2, 3}));
    ASSERT_TRUE(until([&] { return player.prediction()->acknowledged() == 1; }));
    EXPECT_EQ(world.position(prop), (vimp::Position{1.25, 2, 3}));
    EXPECT_EQ(rendered_entity(player, prop).value().position, (vimp::Position{1.25, 2, 3}));
}

TEST_F(NetworkTest, AttachmentsRespectMixedClientsAndVisibility) {
    config.snapshotRateHz = 20;
    config.interestRadius = 5;
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto owner = world.spawn_entity({-3, 0, 0}, vimp::EntityKind::Vehicle).value();
    const auto prop = world.spawn_entity({}, vimp::EntityKind::Prop).value();
    ASSERT_TRUE(world.attach(prop, owner, {6, 0, 0}));
    start(3, &world);
    vimp::Client first(network, logger), prior(network, logger), late(network, logger);
    vimp::ConnectOptions old;
    old.requestedExtensions &= ~p::attachment_extension;
    connect(first, "First");
    connect(prior, "Prior", old);
    const auto sees = [&](auto &client, vimp::EntityId expected, double x) {
        const auto item = rendered_entity(client, prop);
        return item && item->parent == expected && item->position.x == x;
    };
    ASSERT_TRUE(until([&] { return sees(first, owner, 3) && sees(prior, 0, 3); }));
    ASSERT_TRUE(world.update_entity(owner, {-8, 0, 0}));
    ASSERT_TRUE(until([&] {
        return !rendered_entity(first, owner) && sees(first, 0, -2) && sees(prior, 0, -2);
    }));
    ASSERT_TRUE(world.update_entity(owner, {-4, 0, 0}));
    connect(late, "Late");
    ASSERT_TRUE(until([&] { return sees(first, owner, 2) && sees(late, owner, 2); }));
    ASSERT_TRUE(world.detach(prop));
    ASSERT_TRUE(until([&] { return sees(first, 0, 2) && sees(late, 0, 2); }));
    ASSERT_TRUE(world.attach(prop, owner, {5, 0, 0}));
    ASSERT_TRUE(until([&] { return sees(first, owner, 1) && sees(prior, 0, 1); }));
    ASSERT_TRUE(world.despawn_entity(owner));
    ASSERT_TRUE(until([&] { return sees(first, 0, 1) && !rendered_entity(first, owner); }));
}

TEST_F(NetworkTest, VehiclePoseReplicatesAllAxesAndPositionAcrossMixedViews) {
    config.snapshotRateHz = 20;
    config.interestRadius = 20;
    vimp::MockGameAdapter world(false, 15);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto car = world.spawn_entity({}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(car);
    for (int i = 0; i < 14; ++i)
        ASSERT_TRUE(world.spawn_entity({1, 0, 0}));
    const vimp::VehicleState initial{35999, 111, 222};
    ASSERT_TRUE(world.set_vehicle(*car, initial));
    EXPECT_FALSE(world.set_vehicle(*car, {36000, 0, 0}));
    start(3, &world, car);
    vimp::Client first(network, logger), second(network, logger), prior(network, logger);
    vimp::ConnectOptions old;
    old.requestedExtensions = p::world_events_extension;
    connect(first, "First");
    connect(prior, "Prior", old);
    const auto sees = [&](auto &client, vimp::VehicleState state, vimp::Position position) {
        const auto entity = rendered_entity(client, *car);
        return entity && entity->vehicle == state && entity->position == position;
    };
    ASSERT_TRUE(until([&] { return sees(first, initial, {}) && sees(prior, {}, {}); }));
    const vimp::VehicleState rotated{1, 222, 333};
    const vimp::Position moved{4, -1, 2};
    ASSERT_TRUE(world.update_entity(*car, moved));
    ASSERT_TRUE(world.set_vehicle(*car, rotated));
    ASSERT_TRUE(until([&] { return sees(first, rotated, moved) && sees(prior, {}, moved); }));
    connect(second, "Late");
    ASSERT_TRUE(until([&] { return sees(second, rotated, moved); }));
    ASSERT_TRUE(world.set_vehicle(*car, {}));
    ASSERT_TRUE(until([&] { return sees(first, {}, moved) && sees(second, {}, moved); }));
    EXPECT_GT(server->stats().worldDeltasSent, 0U);
}

TEST_F(NetworkTest, AttachmentsFitTheFullUncompressedViewAtMinimumBudget) {
    config.worldBytesPerSecond = vimp::min_world_budget;
    vimp::MockGameAdapter world(false, p::max_world_entities);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto actor = world.spawn_entity({}, vimp::EntityKind::Npc).value();
    ASSERT_TRUE(world.set_health(actor, 20));
    ASSERT_TRUE(world.set_equipment(actor, vimp::Equipment::Radio));
    ASSERT_TRUE(world.set_animation(actor, {vimp::Clip::Wave, 7}));
    const auto car = world.spawn_entity({}, vimp::EntityKind::Vehicle).value();
    ASSERT_TRUE(world.set_vehicle(car, {120, 0, 0, 140}));
    vimp::EntityId last = 0;
    for (std::size_t i = 2; i < p::max_world_entities; ++i) {
        last = world.spawn_entity({}).value();
        ASSERT_TRUE(world.attach(last, actor, {1, 0, 0}));
    }
    start(1, &world);
    vimp::Client observer(network, logger);
    constexpr auto caps = p::observation_capabilities | p::entity_capabilities | p::extension_capability;
    connect(observer, "Limited", {caps, caps});
    ASSERT_TRUE(until([&] {
        const auto item = rendered_entity(observer, last);
        const auto vehicle = rendered_entity(observer, car);
        return item && item->parent == actor && vehicle && vehicle->vehicle.speedCmPerSec == 140;
    }, 3500ms));
    ASSERT_EQ(observer.latest_snapshot()->entities.size(), p::max_world_entities);
    EXPECT_EQ(server->stats().worldBudgetReservedBytes, server->stats().worldFragmentBytes);
}

TEST_F(NetworkTest, VehiclePoseAtMinimumBudgetEventuallyDeliversAllUncompressedEntities) {
    config.worldBytesPerSecond = 2048;
    vimp::MockGameAdapter world(false, p::max_world_entities);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto npc = world.spawn_entity({}, vimp::EntityKind::Npc);
    ASSERT_TRUE(npc);
    ASSERT_TRUE(world.set_health(*npc, 20));
    ASSERT_TRUE(world.set_equipment(*npc, vimp::Equipment::Radio));
    ASSERT_TRUE(world.set_animation(*npc, {vimp::Clip::Wave, 7}));
    vimp::EntityId last = 0;
    for (std::size_t i = 1; i < p::max_world_entities; ++i) {
        last = world.spawn_entity({}, vimp::EntityKind::Vehicle).value();
        ASSERT_TRUE(world.set_vehicle(last, {9000, 100, 0, 1630}));
    }
    start(1, &world);
    vimp::Client observer(network, logger);
    constexpr auto caps = p::observation_capabilities | p::entity_capabilities | p::extension_capability;
    connect(observer, "Limited", {caps, caps});
    ASSERT_TRUE(until([&] {
        const auto car = rendered_entity(observer, last);
        return car && car->vehicle.yaw == 9000 && car->vehicle.speedCmPerSec == 1630;
    }, 3500ms));
    ASSERT_EQ(observer.latest_snapshot()->entities.size(), p::max_world_entities);
    EXPECT_GT(server->stats().worldBudgetDeferred, 0U);
    EXPECT_EQ(server->stats().worldBudgetReservedBytes, server->stats().worldFragmentBytes);
}

TEST_F(NetworkTest, VehicleSpeedConvergesForMovingStoppedAndLateObservers) {
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false, 16);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto car = world.spawn_entity({}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(car);
    for (int i = 0; i < 12; ++i)
        ASSERT_TRUE(world.spawn_entity({}));
    ASSERT_TRUE(world.set_vehicle(*car, {3000, 0, 0, 850}));
    start(3, &world, car);
    vimp::Client viewer(network, logger), late(network, logger), old(network, logger);
    vimp::ConnectOptions pose;
    pose.requestedExtensions = p::vehicle_state_extension;
    connect(viewer, "Current");
    connect(old, "Pose", pose);
    const auto sees = [&](const auto &client, int speed) {
        const auto vehicle = rendered_entity(client, *car);
        return vehicle && vehicle->vehicle.yaw == 3000 && vehicle->vehicle.speedCmPerSec == speed;
    };
    ASSERT_TRUE(until([&] { return sees(viewer, 850) && sees(old, 0); }));
    ASSERT_TRUE(world.set_vehicle(*car, {3000, 0, 0, 15000}));
    EXPECT_FALSE(world.set_vehicle(*car, {3000, 0, 0, 15001}));
    connect(late, "Late");
    ASSERT_TRUE(until([&] { return sees(viewer, 15000) && sees(late, 15000) && sees(old, 0); }));
    ASSERT_TRUE(world.set_vehicle(*car, {3000, 0, 0, 0}));
    ASSERT_TRUE(until([&] { return sees(viewer, 0) && sees(late, 0) && sees(old, 0); }));
    EXPECT_GT(server->stats().worldDeltasSent, 0U);
}

TEST_F(NetworkTest, SteeringFollowsAuthorizedCardinalStepsAndKeepsOtherAxes) {
    using enum vimp::MoveDirection;
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto car = world.spawn_entity({}, vimp::EntityKind::Vehicle).value();
    ASSERT_TRUE(world.set_vehicle(car, {0, 300, 42}));
    EXPECT_FALSE(world.drive_vehicle(car, {1, 0, 0}, 36000));
    start(3, &world, car);
    vimp::Client driver(network, logger), rider(network, logger), viewer(network, logger);
    connect(driver, "Driver", {p::world_capabilities, p::world_capabilities});
    connect(rider, "Rider", {dynamicVehicleCapabilities, dynamicVehicleCapabilities});
    connect(viewer, "Observer");
    ASSERT_TRUE(until([&] { return driver.player_entity() == car && rider.player_entity() &&
                                  (viewer.extensions() & p::vehicle_state_extension); }));
    ASSERT_TRUE(vehicle_action(rider, p::VehicleActionKind::EnterPassenger,
                               p::VehicleActionStatus::Applied, car));
    EXPECT_FALSE(rider.move(West));
    struct Turn {
        vimp::MoveDirection direction;
        vimp::Position position;
        std::uint16_t yaw;
    };
    for (const auto &turn : {Turn{East, {0.5, 0, 0}, 9000}, Turn{South, {0.5, -0.5, 0}, 18000},
                             Turn{West, {0, -0.5, 0}, 27000}, Turn{North, {}, 0}}) {
        ASSERT_TRUE(driver.move(turn.direction));
        ASSERT_TRUE(until([&] {
            const auto visible = rendered_entity(viewer, car);
            return visible && visible->position == turn.position &&
                   visible->vehicle == vimp::VehicleState{turn.yaw, 300, 42};
        }));
        EXPECT_EQ(world.position(car), turn.position);
    }
}

TEST_F(NetworkTest, StoppedEngineReconcilesDriverWithoutMovingOrDroppingSession) {
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto car = world.spawn_entity({}, vimp::EntityKind::Vehicle).value();
    ASSERT_TRUE(world.set_engine(car, false));
    start(1, &world, car);
    vimp::Client driver(network, logger);
    connect(driver, "Driver", {p::world_capabilities, p::world_capabilities});
    ASSERT_TRUE(until([&] { return driver.player_entity() == car; }));
    const auto session = driver.session();
    ASSERT_TRUE(driver.move(vimp::MoveDirection::East));
    ASSERT_TRUE(until([&] { return driver.prediction() && driver.prediction()->acknowledged() == 1; }));
    EXPECT_EQ(driver.prediction()->predicted(), vimp::MotionPoint{});
    EXPECT_EQ(world.position(car), vimp::Position{});
    ASSERT_TRUE(world.set_engine(car, true));
    ASSERT_TRUE(driver.move(vimp::MoveDirection::East));
    ASSERT_TRUE(until([&] { return driver.prediction() && driver.prediction()->acknowledged() == 2; }));
    EXPECT_EQ(world.position(car), (vimp::Position{0.5, 0, 0}));
    EXPECT_EQ(driver.session(), session);
}

TEST_F(NetworkTest, EngineTransitionsReplicateAndAllowBrakingWhileOff) {
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto car = world.spawn_entity({}, vimp::EntityKind::Vehicle).value();
    const auto object = world.spawn_entity({}).value();
    EXPECT_FALSE(world.set_engine(object, false));
    start(2, &world, car);
    vimp::Client first(network, logger), late(network, logger);
    connect(first, "First");
    const auto sees = [&](const auto &client, bool enabled, int speed) {
        const auto item = rendered_entity(client, car);
        return item && item->vehicle.engineOn == enabled && item->vehicle.speedCmPerSec == speed;
    };
    ASSERT_TRUE(until([&] { return first.extensions() && sees(first, true, 0); }));
    ASSERT_TRUE(world.accelerate_vehicle(car, 400, 1s));
    ASSERT_TRUE(world.set_engine(car, false));
    EXPECT_FALSE(world.accelerate_vehicle(car, 100, 1s));
    connect(late, "Late");
    ASSERT_TRUE(until([&] { return sees(first, false, 400) && sees(late, false, 400); }));
    ASSERT_TRUE(world.brake_vehicle(car, 400, 1s));
    ASSERT_TRUE(until([&] { return sees(first, false, 0) && sees(late, false, 0); }));
    ASSERT_TRUE(world.set_engine(car, true));
    ASSERT_TRUE(until([&] { return sees(first, true, 0) && sees(late, true, 0); }));
}

TEST_F(NetworkTest, FuelConsumptionAndRefillConvergeWithoutOverflow) {
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto car = world.spawn_entity({}, vimp::EntityKind::Vehicle).value();
    vimp::VehicleState state;
    state.fuelMl = 1;
    ASSERT_TRUE(world.set_vehicle(car, state));
    start(2, &world, car);
    vimp::Client first(network, logger), late(network, logger);
    connect(first, "First");
    const auto sees = [&](auto &client, int fuel, bool on) {
        const auto item = rendered_entity(client, car);
        return item && item->vehicle.fuelMl == fuel && item->vehicle.engineOn == on;
    };
    ASSERT_TRUE(until([&] { return sees(first, 1, true); }));
    EXPECT_FALSE(world.refuel_vehicle(car, 1));
    for (int step = 1; step <= 20; ++step)
        ASSERT_TRUE(world.drive_vehicle(car, {step * 0.5, 0, 0}, 9000));
    EXPECT_FALSE(world.set_engine(car, true));
    connect(late, "Late");
    ASSERT_TRUE(until([&] { return sees(first, 0, false) && sees(late, 0, false); }));
    EXPECT_FALSE(world.refuel_vehicle(car, -1));
    EXPECT_FALSE(world.refuel_vehicle(car, 60001));
    ASSERT_TRUE(world.refuel_vehicle(car, 60000));
    EXPECT_FALSE(world.refuel_vehicle(car, 1));
    ASSERT_TRUE(world.set_engine(car, true));
    ASSERT_TRUE(until([&] { return sees(first, 60000, true) && sees(late, 60000, true); }));
}

TEST_F(NetworkTest, VehicleDamageClampsAndDisablesOnlyTheAffectedEngine) {
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto car = world.spawn_entity({}, vimp::EntityKind::Vehicle).value();
    const auto other = world.spawn_entity({1, 0, 0}, vimp::EntityKind::Vehicle).value();
    start(2, &world, car);
    vimp::Client first(network, logger), late(network, logger);
    connect(first, "First");
    const auto sees = [&](auto &client, int damage) {
        const auto item = rendered_entity(client, car);
        const auto intact = rendered_entity(client, other);
        return item && intact && intact->vehicle == vimp::VehicleState{} &&
               item->vehicle.damage == damage && item->vehicle.engineOn == (damage < 100);
    };
    EXPECT_FALSE(world.damage_vehicle(car, -1));
    EXPECT_FALSE(world.damage_vehicle(car, 101));
    ASSERT_TRUE(world.damage_vehicle(car, 49));
    ASSERT_TRUE(until([&] { return sees(first, 49); }));
    ASSERT_TRUE(world.damage_vehicle(car, 70));
    EXPECT_FALSE(world.damage_vehicle(car, 1));
    EXPECT_FALSE(world.set_engine(car, true));
    EXPECT_FALSE(world.accelerate_vehicle(car, 100, 1s));
    connect(late, "Late");
    ASSERT_TRUE(until([&] { return sees(first, 100) && sees(late, 100); }));
}

TEST_F(NetworkTest, VehiclePartsDoorsReplicateIndependently) {
    check_vehicle_part(&vimp::MockGameAdapter::set_door, &vimp::VehicleState::openDoors);
}

TEST_F(NetworkTest, VehiclePartsWindowsReplicateIndependently) {
    check_vehicle_part(&vimp::MockGameAdapter::set_window, &vimp::VehicleState::openWindows);
}

TEST_F(NetworkTest, DriverLightsRequireCurrentSeatAndRejectPreviousOwner) {
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto car = world.spawn_entity({}, vimp::EntityKind::Vehicle).value();
    start(2, &world, car);
    vimp::Client driver(network, logger), observer(network, logger);
    connect(driver, "Driver", {dynamicVehicleCapabilities, dynamicVehicleCapabilities});
    connect(observer, "Observer");
    ASSERT_TRUE(until([&] { return driver.player_entity() && observer.extensions(); }));
    ASSERT_TRUE(vehicle_action(driver, p::VehicleActionKind::EnterDriver, p::VehicleActionStatus::Applied, car));
    EXPECT_FALSE(server->set_driver_light(observer.session(), car, 1, true));
    ASSERT_TRUE(server->set_driver_light(driver.session(), car, 1, true));
    ASSERT_TRUE(until([&] {
        const auto item = rendered_entity(observer, car);
        return item && item->vehicle.lights == 2;
    }));
    ASSERT_TRUE(vehicle_action(driver, p::VehicleActionKind::Exit, p::VehicleActionStatus::Applied));
    EXPECT_FALSE(server->set_driver_light(driver.session(), car, 1, false));
    EXPECT_EQ(world.vehicle_state(car)->lights, 2);
}

TEST_F(NetworkTest, VehiclePartsLightsReplicateIndependently) {
    check_vehicle_part(&vimp::MockGameAdapter::set_light, &vimp::VehicleState::lights);
}

TEST_F(NetworkTest, VehiclePartsWheelsReplicateIndependently) {
    check_vehicle_part(&vimp::MockGameAdapter::set_wheel_damage, &vimp::VehicleState::damagedWheels);
}

TEST_F(NetworkTest, VehiclePartsComponentsReplicateIndependently) {
    check_vehicle_part(&vimp::MockGameAdapter::set_component, &vimp::VehicleState::components);
}

TEST_F(NetworkTest, VehicleCustomizationKeepsComponentsAndProjectsOlderSpeedView) {
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto car = world.spawn_entity({}, vimp::EntityKind::Vehicle).value();
    ASSERT_TRUE(world.set_vehicle(car, {300, 0, 0, 200}));
    ASSERT_TRUE(world.set_component(car, 1, true));
    start(3, &world, car);
    vimp::Client first(network, logger), prior(network, logger), late(network, logger);
    vimp::ConnectOptions speed;
    speed.requestedExtensions = p::vehicle_state_extension | p::vehicle_dynamics_extension;
    connect(first, "First");
    connect(prior, "Speed", speed);
    const auto sees = [&](auto &client, unsigned rgb, int finish, int components) {
        const auto item = rendered_entity(client, car);
        return item && item->vehicle.paintRgb == rgb && item->vehicle.finish == finish &&
               item->vehicle.components == components && item->vehicle.speedCmPerSec == 200;
    };
    ASSERT_TRUE(until([&] { return sees(first, 0, 0, 2) && sees(prior, 0, 0, 0); }));
    ASSERT_TRUE(world.customize_vehicle(car, 0x1267ab, 3));
    EXPECT_FALSE(world.customize_vehicle(car, 0x1000000, 1));
    EXPECT_FALSE(world.customize_vehicle(car, 0, 256));
    connect(late, "Late");
    ASSERT_TRUE(until([&] {
        return sees(first, 0x1267ab, 3, 2) && sees(late, 0x1267ab, 3, 2) && sees(prior, 0, 0, 0);
    }));
    ASSERT_TRUE(world.customize_vehicle(car, 0, 0));
    ASSERT_TRUE(until([&] { return sees(first, 0, 0, 2) && sees(late, 0, 0, 2); }));
}

TEST_F(NetworkTest, AbandonmentWaitsForLastPassengerAndPreservesUnusedVehicles) {
    config.abandonedVehicleMs = 160;
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto car = world.spawn_entity({}, vimp::EntityKind::Vehicle).value();
    const auto unused = world.spawn_entity({2, 0, 0}, vimp::EntityKind::Vehicle).value();
    const std::array fleet{car, unused};
    start(3, &world, {}, fleet);
    vimp::Client driver(network, logger), passenger(network, logger);
    connect(driver, "Driver", {dynamicVehicleCapabilities, dynamicVehicleCapabilities});
    connect(passenger, "Rider", {dynamicVehicleCapabilities, dynamicVehicleCapabilities});
    ASSERT_TRUE(until([&] { return driver.player_entity() && passenger.player_entity(); }));
    using Action = p::VehicleActionKind;
    using Status = p::VehicleActionStatus;
    ASSERT_TRUE(vehicle_action(driver, Action::EnterDriver, Status::Applied, car));
    ASSERT_TRUE(vehicle_action(passenger, Action::EnterPassenger, Status::Applied, car));
    driver.disconnect();
    ASSERT_TRUE(until([&] { return server->player_count() == 1; }));
    const auto deadline = vimp::Clock::now() + 250ms;
    ASSERT_TRUE(until([&] { return vimp::Clock::now() >= deadline; }));
    EXPECT_TRUE(world.position(car));
    ASSERT_TRUE(vehicle_action(passenger, Action::Exit, Status::Applied));
    EXPECT_TRUE(world.position(car));
    ASSERT_TRUE(until([&] { return !world.position(car) && !rendered_entity(passenger, car); }));
    EXPECT_TRUE(world.position(unused));
    EXPECT_EQ(passenger.state(), vimp::ClientState::Active);
}

TEST_F(NetworkTest, DrivingPredictionCorrectsAfterLostInputAndDelayedEngineStop) {
    config.clientTimeoutMs = 2000;
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto car = world.spawn_entity({}, vimp::EntityKind::Vehicle).value();
    start(1, &world, car);
    vimp::Client driver(network, logger);
    connect(driver, "Driver", {p::world_capabilities, p::world_capabilities});
    ASSERT_TRUE(until([&] { return driver.prediction() && driver.player_entity() == car; }));
    const auto session = driver.session();
    {
        NetworkImpairment outage(100, 0);
        ASSERT_TRUE(driver.move(vimp::MoveDirection::North));
        ASSERT_TRUE(driver.move(vimp::MoveDirection::East));
        const auto deadline = vimp::Clock::now() + 120ms;
        ASSERT_TRUE(until([&] { return vimp::Clock::now() >= deadline; }));
        EXPECT_EQ(driver.prediction()->predicted(), (vimp::MotionPoint{500, 500, 0}));
        EXPECT_EQ(world.position(car), vimp::Position{});
        ASSERT_TRUE(world.set_engine(car, false));
    }
    NetworkImpairment delayed(0, 40);
    ASSERT_TRUE(until([&] { return driver.prediction() && driver.prediction()->acknowledged() == 2; }));
    EXPECT_EQ(driver.prediction()->predicted(), vimp::MotionPoint{});
    EXPECT_EQ(driver.prediction()->authoritative(), vimp::MotionPoint{});
    ASSERT_TRUE(world.set_engine(car, true));
    ASSERT_TRUE(driver.move(vimp::MoveDirection::West));
    ASSERT_TRUE(until([&] { return driver.prediction() && driver.prediction()->acknowledged() == 3; }));
    EXPECT_EQ(driver.prediction()->predicted(), (vimp::MotionPoint{-500, 0, 0}));
    EXPECT_EQ(world.position(car), (vimp::Position{-0.5, 0, 0}));
    EXPECT_EQ(driver.session(), session);
}

TEST_F(NetworkTest, SweptCollisionStopsAtContactAndReplicatesDamageOnce) {
    config.snapshotRateHz = 20;
    vimp::MockGameAdapter world(false);
    const ResetServerOnExit cleanup{server};
    world.initialize();
    const auto a = world.spawn_entity({}, vimp::EntityKind::Vehicle).value();
    const auto b = world.spawn_entity({0, 10, 0}, vimp::EntityKind::Vehicle).value();
    const auto bridge = world.spawn_entity({0, 5, 4}, vimp::EntityKind::Vehicle).value();
    ASSERT_TRUE(world.set_vehicle(a, {0, 0, 0, 2000}));
    start(1, &world);
    vimp::Client viewer(network, logger);
    connect(viewer);
    ASSERT_TRUE(until([&] {
        const auto item = rendered_entity(viewer, a);
        return item && item->vehicle.speedCmPerSec == 2000;
    }));
    EXPECT_FALSE(world.collide_with_parked(a, a, 1s));
    EXPECT_FALSE(world.collide_with_parked(a, bridge, 1s));
    EXPECT_FALSE(world.collide_with_parked(a, b, 399ms));
    ASSERT_TRUE(world.collide_with_parked(a, b, 1s));
    EXPECT_FALSE(world.collide_with_parked(a, b, 1s));
    ASSERT_TRUE(until([&] {
        const auto left = rendered_entity(viewer, a), right = rendered_entity(viewer, b);
        return left && right && left->position.y == 8 && right->position.y == 10 &&
               left->vehicle.speedCmPerSec == 0 && left->vehicle.damage == 40 && right->vehicle.damage == 40;
    }));
    EXPECT_EQ(world.vehicle_state(bridge)->damage, 0);
}

TEST_F(NetworkTest, LuaNetworkRoundTripIdentifiesSenderAndOnlyRepliesToRequester) {
    start();
    vimp::Client sender(network, logger), other(network, logger);
    vimp::MockGameAdapter world(false);
    world.initialize();
    std::vector<std::string> replies;
    unsigned unintended = 0;
    vimp::ScriptRuntime host(&world, {}, {}, [&](auto session, auto topic, auto value) {
        return server->send_resource_event({session, "harbor", std::string(topic), value});
    });
    vimp::ScriptRuntime local(nullptr, [&](auto text) { replies.emplace_back(text); }, {},
                              [&](auto session, auto topic, auto value) {
        return !session && sender.send_resource_event("harbor", topic, value);
    });
    server->set_resource_event_sink([&](const auto &event) {
        EXPECT_EQ(event.session, sender.session());
        EXPECT_TRUE(host.enqueue_event({{}, event.topic, event.value, vimp::ScriptEventKind::Network,
                                        event.session}));
    });
    sender.set_resource_event_sink([&](const auto &event) {
        EXPECT_EQ(event.session, sender.session());
        EXPECT_TRUE(local.enqueue_event({{}, event.topic, event.value, vimp::ScriptEventKind::Network, 0}));
    });
    other.set_resource_event_sink([&](const auto &) { ++unintended; });
    constexpr auto caps = p::base_capabilities | p::resource_events_capability;
    connect(sender, "Sender", {caps, caps});
    connect(other, "Other", {caps, caps});
    ASSERT_TRUE(until([&] { return sender.session() && other.session(); }));
    host.start(R"lua(
        net.listen("request")
        function on_network_event(peer, topic, value)
            if topic == "request" and value == 21 then net.send(peer, "response", peer) end
        end
    )lua");
    local.start(R"lua(
        net.listen("response")
        function on_start() net.send("0", "request", 21) end
        function on_network_event(peer, topic, value)
            if peer == "0" and topic == "response" then console.info(value) end
        end
    )lua");
    ASSERT_TRUE(until([&] {
        host.begin_event_batch();
        host.tick(0.01, server->player_roster());
        local.begin_event_batch();
        local.tick(0.01);
        return !replies.empty();
    }));
    EXPECT_EQ(replies, (std::vector<std::string>{std::to_string(sender.session())}));
    EXPECT_EQ(unintended, 0U);
    server.reset();
}

TEST_F(NetworkTest, ReplicatesBagOnlyToAuthorizedSession) {
    start();
    vimp::Client sender(network, logger), other(network, logger);
    vimp::MockGameAdapter world(false);
    world.initialize();
    std::vector<std::string> replies;
    unsigned unintended = 0;
    vimp::ScriptRuntime host(&world, {}, {}, [&](auto session, auto topic, auto value) {
        return server->send_resource_event({session, "harbor", std::string(topic), value});
    });
    vimp::ScriptRuntime local(nullptr, [&](auto text) { replies.emplace_back(text); }, {},
                              [&](auto session, auto topic, auto value) {
        return !session && sender.send_resource_event("harbor", topic, value);
    });
    server->set_resource_event_sink([&](const auto &event) {
        EXPECT_EQ(event.session, sender.session());
        EXPECT_TRUE(host.enqueue_event({{}, event.topic, event.value, vimp::ScriptEventKind::Network,
                                        event.session}));
    });
    sender.set_resource_event_sink([&](const auto &event) {
        EXPECT_EQ(event.session, sender.session());
        EXPECT_TRUE(local.enqueue_event({{}, event.topic, event.value, vimp::ScriptEventKind::Network, 0}));
    });
    other.set_resource_event_sink([&](const auto &) { ++unintended; });
    constexpr auto caps = p::base_capabilities | p::resource_events_capability;
    connect(sender, "Sender", {caps, caps});
    connect(other, "Other", {caps, caps});
    ASSERT_TRUE(until([&] { return sender.session() && other.session(); }));
    host.start(R"lua(
        net.listen("request")
        state.set("score", 21)
        function on_network_event(peer, topic, value)
            if value == 0 then state.subscribe(peer, "score")
            elseif value == 1 then state.set("score", 42)
            else state.unsubscribe(peer, "score") state.set("score", 43) end
        end
    )lua");
    EXPECT_FALSE(host.enqueue_event({{}, "vimpbag_score", 100., vimp::ScriptEventKind::Network,
                                     sender.session()}));
    local.start(R"lua(
        local seen
        function on_start()
            if not state.set and not net.send("0","vimpbag_score", 100) then
                net.send("0", "request", 0)
            end
        end
        function on_tick()
            local score = state.get("score")
            if score ~= seen then
                seen = score
                console.info("score" .. math.floor(score))
                net.send("0", "request", score == 21 and 1 or 2)
            end
        end
    )lua");
    int extra = 0;
    ASSERT_TRUE(until([&] {
        host.begin_event_batch();
        host.tick(0.01, server->player_roster());
        local.begin_event_batch();
        local.tick(0.01);
        return replies.size() >= 2 && ++extra >= 20;
    }));
    EXPECT_EQ(replies, (std::vector<std::string>{"score21", "score42"}));
    EXPECT_EQ(unintended, 0U);
    server.reset();
}

TEST_F(NetworkTest, LuaOwnerTracksLiveDriverHandoff) {
    vimp::MockGameAdapter world(false);
    world.initialize();
    std::vector<std::string> owners;
    vimp::ScriptRuntime script(world, [&](auto text) { owners.emplace_back(text); });
    const ResetServerOnExit cleanup{server};
    script.start(R"lua(
        local car = world.spawn_vehicle(0,0,0)
        function on_tick()
            if not world.owner(999) then console.info(world.owner(car) or "missing") end
        end
    )lua");
    ASSERT_EQ(world.entities().size(), 1U);
    const auto car = world.entities().front().id;
    start(8, &world, car);
    vimp::Client first(network, logger), second(network, logger);
    connect(first, "First", {dynamicVehicleCapabilities, dynamicVehicleCapabilities});
    connect(second, "Second", {dynamicVehicleCapabilities, dynamicVehicleCapabilities});
    ASSERT_TRUE(until([&] { return first.player_entity() && second.player_entity(); }));
    const auto sample = [&] { script.tick(0.01, server->player_roster()); };
    sample();
    ASSERT_TRUE(vehicle_action(first, p::VehicleActionKind::EnterDriver,
                               p::VehicleActionStatus::Applied, car));
    sample();
    ASSERT_TRUE(vehicle_action(first, p::VehicleActionKind::Exit, p::VehicleActionStatus::Applied));
    sample();
    ASSERT_TRUE(vehicle_action(second, p::VehicleActionKind::EnterDriver,
                               p::VehicleActionStatus::Applied, car));
    sample();
    EXPECT_EQ(owners, (std::vector<std::string>{"0", std::to_string(first.session()),
                                              "0", std::to_string(second.session())}));
}

TEST_F(NetworkTest, ObserversReceiveObjectAndVehicleTypes) {
    vimp::MockGameAdapter world;
    world.initialize();
    const auto vehicle = world.spawn_entity({1, 2, 3}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(vehicle);
    start(32, &world, vehicle);
    vimp::Client observer(network, logger);
    connect(observer);
    ASSERT_TRUE(until([&] {
        const auto rendered = observer.render_world(vimp::Clock::now());
        return rendered && rendered->entities.size() == 2 &&
               rendered->entities[0].kind == vimp::EntityKind::Object &&
               rendered->entities[1].kind == vimp::EntityKind::Vehicle &&
               rendered->entities[1].id == *vehicle;
    }));
}

TEST_F(NetworkTest, ReplicatesLargeWorldAndKeepsLegacyObserverConnected) {
    vimp::MockGameAdapter world(false, p::max_world_entities);
    world.initialize();
    std::optional<vimp::EntityId> last;
    for (std::size_t index = 0; index < p::max_world_entities; ++index) {
        last =
            world.spawn_entity({static_cast<double>(index), 0, 0},
                               index == 63 ? vimp::EntityKind::Vehicle : vimp::EntityKind::Object);
        ASSERT_TRUE(last);
    }
    ASSERT_FALSE(world.spawn_entity({}));
    start(2, &world);
    vimp::Client modern(network, logger), legacy(network, logger);
    connect(modern, "Modern");
    const auto legacyCapabilities =
        p::observation_capabilities & ~(p::fragmented_world_capability | p::idle_world_capability);
    connect(legacy, "Legacy", {legacyCapabilities, p::base_capabilities});
    ASSERT_TRUE(until([&] {
        return modern.latest_snapshot() && legacy.latest_snapshot() &&
               modern.latest_snapshot()->entities.size() == p::max_world_entities;
    }));
    EXPECT_EQ(legacy.latest_snapshot()->entities.size(), p::max_snapshot_entities);
    const auto rendered = modern.render_world(vimp::Clock::now());
    ASSERT_TRUE(rendered);
    EXPECT_EQ(rendered->entities.back().id, *last);
    EXPECT_EQ(rendered->entities.back().kind, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(world.despawn_entity(*last));
    ASSERT_TRUE(until([&] { return modern.latest_snapshot()->entities.size() == 63; }));
    EXPECT_EQ(modern.state(), vimp::ClientState::Active);
    EXPECT_EQ(legacy.state(), vimp::ClientState::Active);
}
} // namespace
// ROCLIC
