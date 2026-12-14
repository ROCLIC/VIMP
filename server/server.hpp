// ROCLIC
#pragma once
#include "engine/core/config.hpp"
#include "engine/core/player_roster.hpp"
#include "engine/networking/ping_tracker.hpp"
#include "engine/networking/runtime.hpp"
#include "engine/synchronization/interest.hpp"
#include "engine/synchronization/motion.hpp"
#include <unordered_map>

namespace vimp {
class IGameAdapter;
class JoinTickets;
struct ServerStats {
    std::uint64_t sessions = 0, disconnections = 0, invalidPackets = 0;
    std::uint64_t timeouts = 0, rateLimited = 0, pongs = 0, disconnectRequests = 0;
    std::uint64_t handshakeRejected = 0;
    std::uint64_t receivedMessages = 0, receiveCalls = 0;
    std::uint64_t worldFragmentsEncoded = 0, worldFragmentsSent = 0, worldFragmentBytes = 0;
};
class Server {
  public:
    Server(NetworkRuntime &network, ServerConfig config, std::shared_ptr<spdlog::logger> logger,
           IGameAdapter *world = nullptr, std::optional<EntityId> vehicle = {},
           JoinTickets *tickets = nullptr);
    ~Server();
    Server(const Server &) = delete;
    Server &operator=(const Server &) = delete;
    void start();
    void poll();
    void stop();
    void set_drivable_vehicles(std::span<const EntityId> vehicles);
    using ResourceEventSink = std::function<void(const protocol::ResourceEvent &)>;
    void set_resource_event_sink(ResourceEventSink sink) { resourceEventSink_ = std::move(sink); }
    bool send_resource_event(const protocol::ResourceEvent &event);
    bool running() const { return listener_ != k_HSteamListenSocket_Invalid; }
    std::size_t connection_count() const { return peers_.size(); }
    std::size_t player_count() const { return sessions_.size(); }
    // The view is valid until the next server poll or stop.
    PlayerRoster player_roster() const { return {sessions_, rosterRevision_, &playerChanges_}; }
    const ServerStats &stats() const { return stats_; }
    double last_rtt_ms() const { return lastRttMs_; }
    // ROCLIC

  private:
    struct VehicleSeat {
        EntityId entity;
        HSteamNetConnection driver = k_HSteamNetConnection_Invalid;
    };
    struct Player {
        EntityId entity;
        MotionPoint position{};
        std::uint64_t lastReceived = 0, acknowledged = 0;
        Clock::time_point nextMove;
        std::deque<MoveCommand> pending;
        MoveMode mode = MoveMode::Walk;
    };
    struct Peer {
        std::uint64_t session = 0;
        std::uint32_t capabilities = 0;
        PingTracker pings;
        Clock::time_point connected, lastActivity, lastPing;
        TrafficLimiter traffic;
        TrafficLimiter resourceInput{
            protocol::resource_events_per_second, protocol::resource_event_bytes_per_second, {}};
        TrafficLimiter resourceOutput{
            protocol::resource_events_per_second, protocol::resource_event_bytes_per_second, {}};
        std::optional<Player> player;
        std::uint64_t catalogSent = 0;
        std::uint64_t worldRevisionSent = 0;
        Clock::time_point nextWorldRefresh{};
        std::vector<protocol::WorldEntity> interestWorld;
        std::vector<protocol::CatalogEntity> interestCatalog;
        bool interestSent = false;
        Peer(const ServerConfig &config, Clock::time_point now)
            : connected(now), lastActivity(now), lastPing(now),
              traffic(config.maxMessagesPerSecond, config.maxBytesPerSecond, now) {}
    };
    static void connection_callback(SteamNetConnectionStatusChangedCallback_t *info);
    void connection_changed(const SteamNetConnectionStatusChangedCallback_t &info);
    void handle(HSteamNetConnection connection, const SteamNetworkingMessage_t &message);
    void broadcast_positions(Clock::time_point now);
    void broadcast_fragmented_world(Clock::time_point now, std::uint64_t sequence);
    void broadcast_legacy_world(std::uint64_t sequence);
    void broadcast_interest_world(Clock::time_point now, std::uint64_t sequence);
    bool send_fragments(HSteamNetConnection connection, std::uint64_t session,
                        std::span<protocol::PreparedWorldFragment> fragments);
    bool process_movement(Player &player, Clock::time_point now);
    void drop(HSteamNetConnection connection, protocol::ErrorCode code, const char *reason);
    void close(HSteamNetConnection connection, const char *reason, bool linger,
               int reasonCode = 1000);
    void record_player_change(PlayerChangeKind kind, PlayerSession session);
    NetworkRuntime &network_;
    ServerConfig config_;
    std::shared_ptr<spdlog::logger> logger_;
    IGameAdapter *world_;
    JoinTickets *tickets_;
    ResourceEventSink resourceEventSink_;
    std::vector<VehicleSeat> vehicleSeats_;
    std::vector<protocol::CatalogEntity> catalog_;
    std::uint64_t catalogRevision_ = 1;
    std::vector<protocol::WorldEntity> lastWorld_;
    std::optional<WorldInterest> interest_;
    std::uint64_t worldRevision_ = 1;
    HSteamListenSocket listener_ = k_HSteamListenSocket_Invalid;
    HSteamNetPollGroup pollGroup_ = k_HSteamNetPollGroup_Invalid;
    std::unordered_map<HSteamNetConnection, Peer> peers_;
    std::vector<PlayerSession> sessions_;
    PlayerChanges playerChanges_;
    std::uint64_t rosterRevision_ = 0;
    std::uint64_t nextSession_ = 1;
    std::uint64_t snapshotSequence_ = 0;
    Clock::time_point nextSnapshot_{};
    ServerStats stats_;
    double lastRttMs_ = 0;
    bool stopping_ = false;
    bool invalidWorldReported_ = false;
};
} // namespace vimp
// ROCLIC
