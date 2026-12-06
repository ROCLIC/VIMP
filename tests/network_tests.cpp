#include "client/client.hpp"
#include "server/server.hpp"
#include "tests/test_support.hpp"
#include <gtest/gtest.h>
#include <thread>

namespace {
namespace p = vimp::protocol;
using namespace std::chrono_literals;
class NetworkTest : public ::testing::Test {
  protected:
    vimp::NetworkRuntime &network = vimp::test::network();
    std::shared_ptr<spdlog::logger> logger = vimp::make_logger("integration", "off");
    vimp::ServerConfig config;
    std::unique_ptr<vimp::Server> server;
    std::vector<vimp::Client *> clients;
    void start(std::uint32_t maxPlayers = 32) {
        config.maxPlayers = maxPlayers;
        config.heartbeatIntervalMs = 100;
        config.clientTimeoutMs = 600;
        config.handshakeTimeoutMs = 250;
        static std::uint16_t port = 40120;
        for (int attempt = 0; attempt < 32; ++attempt) {
            config.port = port++;
            server = std::make_unique<vimp::Server>(network, config, logger);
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
    EXPECT_GE(server->last_rtt_ms(), 0);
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
TEST_F(NetworkTest, NegotiatesOptionalCapabilitiesAndIgnoresUnknownOptionalBits) {
    start();
    vimp::Client client(network, logger);
    connect(client, "Optional", {0x80000003U, p::heartbeat_capability});
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Active; }));
    EXPECT_EQ(client.capabilities(), p::supported_capabilities);
}
TEST_F(NetworkTest, RejectsUnsupportedRequiredCapabilitiesAndAllowsRetry) {
    start();
    vimp::Client client(network, logger);
    connect(client, "Unsupported", {0x80000003U, 0x80000003U});
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Failed; }));
    EXPECT_EQ(client.error_code(), p::ErrorCode::UnsupportedCapabilities);
    EXPECT_EQ(server->stats().handshakeRejected, 1);
    EXPECT_EQ(server->stats().sessions, 0);
    client.connect("127.0.0.1", config.port, "Retry");
    EXPECT_FALSE(client.error_code());
    EXPECT_TRUE(client.error().empty());
    ASSERT_TRUE(until([&] { return client.state() == vimp::ClientState::Active; }));
    EXPECT_EQ(client.session(), 1);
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
}
} // namespace
