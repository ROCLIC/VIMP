// ROCLIC
#pragma once
#include "engine/core/config.hpp"
#include "server/admission.hpp"
#include "engine/core/player_roster.hpp"
#include "engine/networking/ping_tracker.hpp"
#include "engine/voice/frame.hpp"
#include "engine/networking/runtime.hpp"
#include "engine/synchronization/interest.hpp"
#include "engine/synchronization/motion.hpp"
#include "engine/synchronization/world_assembly.hpp"
#include <algorithm>
#include <array>
#include <limits>
#include <set>
#include <memory>
#include <unordered_map>

namespace vimp {
class IGameAdapter;
class JoinTickets;
struct ServerStats {
    std::uint64_t voiceSent = 0, voiceRejected = 0, voiceLimited = 0, voiceSkipped = 0;
    std::uint64_t sessions = 0, disconnections = 0, invalidPackets = 0;
    std::uint64_t timeouts = 0, rateLimited = 0, pongs = 0, disconnectRequests = 0;
    std::uint64_t handshakeRejected = 0;
    std::uint64_t receivedMessages = 0, receiveCalls = 0;
    std::uint64_t serializationNs = 0;
    std::uint64_t worldCompressedFragments = 0, worldFragmentSavings = 0;
    std::uint64_t worldFragmentsEncoded = 0, worldFragmentsSent = 0, worldFragmentBytes = 0;
    std::uint64_t worldDeltasSent = 0, worldDeltaBytes = 0, worldDeltaFullBytes = 0;
    std::uint64_t worldBudgetReservedBytes = 0, worldBudgetDeferred = 0;
    std::uint64_t worldTransportDeferred = 0;
    std::uint64_t interactionsAccepted = 0, interactionsRejected = 0, interactionsSkipped = 0;
    std::uint64_t actionsAccepted = 0, actionsRejected = 0, actionsSent = 0, actionsSkipped = 0;
};
struct ServerPollTiming {
    Clock::duration receive{}, sessions{}, replication{};
};
class Server {
  public:
    Server(NetworkRuntime &network, ServerConfig config, std::shared_ptr<spdlog::logger> logger,
           IGameAdapter *world = nullptr, std::optional<EntityId> vehicle = {},
           JoinTickets *tickets = nullptr);
    ~Server();
    Server(const Server &) = delete;
    Server &operator=(const Server &) = delete;
    bool set_private_voice_room(std::uint16_t id, std::span<const std::uint64_t> members);
    bool release_private_voice_room(std::uint16_t id);
    std::set<std::uint64_t> private_voice_members(std::uint16_t id) const;
    bool set_voice_channel(std::uint64_t session, voice::Channel channel);
    bool set_voice_permissions(std::uint64_t session, voice::Permissions permissions);
    bool manage_voice_channel(std::uint64_t actor, std::uint64_t target, voice::Channel channel);
    bool dismiss(std::uint64_t session);
    void update_admission(std::shared_ptr<const AdmissionPolicy> policy);
    void update_bans(std::shared_ptr<const std::set<std::string>> names);
    void enable_voice(double radius);
    void start();
    void poll(ServerPollTiming *timing = nullptr);
    void stop();
    void set_drivable_vehicles(std::span<const EntityId> vehicles);
    using PropHandler = std::function<bool(EntityId, EntityId, bool)>;
    void set_prop_handler(PropHandler handler) { propHandler_ = std::move(handler); }
    using ResourceEventSink = std::function<void(const protocol::ResourceEvent &)>;
    void set_resource_event_sink(ResourceEventSink sink) { resourceEventSink_ = std::move(sink); }
    bool send_resource_event(const protocol::ResourceEvent &event);
    bool set_world_clock(std::uint32_t dayMs, unsigned rate);
    std::uint32_t world_millis(Clock::time_point now) const;
    std::size_t publish_world_event(EntityId source, std::string_view topic, const ResourceSetting &value);
    bool set_driver_light(std::uint64_t session, EntityId vehicle, unsigned index, bool enabled);
    bool set_weather(protocol::Weather value);
    bool set_environment(protocol::Environment value);
    bool running() const { return listener_ != k_HSteamListenSocket_Invalid; }
    std::size_t connection_count() const { return peers_.size(); }
    std::size_t player_count() const { return sessions_.size(); }
    // The view is valid until the next server poll or stop.
    PlayerRoster player_roster() const {
        return {sessions_, rosterRevision_, &playerChanges_, [this](EntityId entity) {
            for (const auto &[connection, peer] : peers_) {
                if (peer.player && peer.session && peer.player->controlled_entity() == entity)
                    return peer.session;
            }
            return std::uint64_t{0};
        }};
    }
    const ServerStats &stats() const { return stats_; }
    double last_rtt_ms() const { return lastRttMs_; }
    // ROCLIC

  private:
    std::set<std::uint16_t> managedVoiceRooms_;
    unsigned voiceBudget_ = 0;
    double voiceRadius_ = 0;
    struct Seat {
        std::uint64_t session = 0;
        HSteamNetConnection connection = k_HSteamNetConnection_Invalid;
        bool available() const { return session == 0; }
    };
    struct Vehicle {
        EntityId entity;
        bool used = false;
        std::optional<Clock::time_point> emptySince{};
        std::array<Seat, 1 + protocol::max_passenger_seats> occupants{};
    };
    struct Player {
        EntityId character = 0;
        MotionPoint position{};
        std::uint64_t lastReceived = 0, acknowledged = 0;
        Clock::time_point nextMove;
        std::deque<MoveCommand> pending;
        EntityId vehicle = 0;
        std::uint8_t seat = protocol::no_vehicle_seat;
        Clock::time_point walkingUntil{};

        EntityState locomotion(Clock::time_point now) const {
            if (driving())
                return EntityState::Driving;
            if (passenger())
                return EntityState::Riding;
            return now < walkingUntil ? EntityState::Walking : EntityState::Idle;
        }

        bool driving() const { return seat == protocol::driver_seat; }
        bool passenger() const { return vehicle && !driving(); }
        EntityId controlled_entity() const { return driving() ? vehicle : character; }
    };
    struct WorldBudget {
        std::size_t rate, available;
        Clock::time_point window;

        bool reserve(std::size_t bytes, Clock::time_point now) {
            if (now - window >= std::chrono::seconds(1)) {
                window = now;
                // Carry unused credit only for an indivisible view larger than one window.
                available = bytes > rate ? std::min(bytes, available + rate) : rate;
            }
            if (bytes > available)
                return false;
            available -= bytes;
            return true;
        }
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
        std::optional<protocol::ResumeToken> resumeToken;
        std::optional<protocol::ResumeToken> previousResumeToken;
        voice::Permissions voicePermissions{};
        voice::Channel voiceChannel{};
        TrafficLimiter voiceInput{110, 110 * protocol::max_packet_size, {}};
        TrafficLimiter voiceOutput{440, 440 * protocol::max_packet_size, {}};
        std::uint32_t voiceSequence = 0;
        TrafficLimiter actionInput{8, 8 * protocol::max_packet_size, {}};
        TrafficLimiter actionOutput{64, 64 * protocol::max_packet_size, {}};
        std::optional<std::uint32_t> extensions;
        std::uint64_t actionSequence = 0;
        std::uint64_t environmentSent = 0, clockSent = 0, weatherSent = 0;
        std::uint64_t lastVehicleRequest = 0;
        std::uint64_t catalogSent = 0;
        std::uint64_t worldRevisionSent = 0;
        Clock::time_point nextWorldRefresh{};
        std::unique_ptr<WorldBaseline> worldBaseline;
        std::unique_ptr<WorldBudget> worldBudget;
        std::vector<protocol::WorldEntity> interestWorld;
        std::vector<protocol::CatalogEntity> interestCatalog;
        bool interestSent = false;
        // Include the first ping until the exact timeout boundary.
        Peer(const ServerConfig &config, Clock::time_point now)
            : pings(std::min(PingTracker::capacity,
                             std::size_t{1} + config.clientTimeoutMs / config.heartbeatIntervalMs)),
              connected(now), lastActivity(now), lastPing(now),
              traffic(config.maxMessagesPerSecond, config.maxBytesPerSecond, now) {
            if (config.worldBytesPerSecond)
                worldBudget = std::make_unique<WorldBudget>(
                    WorldBudget{config.worldBytesPerSecond, config.worldBytesPerSecond, now});
        }
    };
    struct SuspendedSession {
        std::uint32_t capabilities;
        std::optional<Player> player;
        protocol::ResumeToken token;
        std::optional<protocol::ResumeToken> previousToken;
        TrafficLimiter resourceInput;
        TrafficLimiter resourceOutput;
        voice::Permissions voicePermissions;
        voice::Channel voiceChannel;
        TrafficLimiter voiceInput, voiceOutput;
        std::uint32_t voiceSequence;
        Clock::time_point expiry;
    };
    static void connection_callback(SteamNetConnectionStatusChangedCallback_t *info);
    void connection_changed(const SteamNetConnectionStatusChangedCallback_t &info);
    void relay_voice(Peer &source, std::span<const std::uint8_t> bytes, Clock::time_point now);
    void handle(HSteamNetConnection connection, const SteamNetworkingMessage_t &message);
    void resume(HSteamNetConnection connection, Peer &peer, const protocol::ClientResume &request,
                Clock::time_point now);
    PropHandler propHandler_;
    bool view_contains(const Peer &peer, EntityId id) const;
    void handle_prop(Peer &peer, const protocol::PropRequest &request, Clock::time_point now);
    void publish_action(EntityId actor, protocol::ActionKind action, Clock::time_point now);
    void broadcast_positions(Clock::time_point now);
    void broadcast_fragmented_world(Clock::time_point now, std::uint64_t sequence);
    void broadcast_legacy_world(Clock::time_point now, std::uint64_t sequence);
    bool send_legacy_view(HSteamNetConnection connection, Peer &peer,
                          std::span<const protocol::WorldEntity> visible, Clock::time_point now,
                          std::uint64_t sequence);
    void broadcast_interest_world(Clock::time_point now, std::uint64_t sequence);
    bool send_world_view(HSteamNetConnection connection, Peer &peer,
                         std::span<const protocol::WorldEntity> visible,
                         std::span<protocol::PreparedWorldFragment> fragments,
                         Clock::time_point now, std::uint64_t sequence);
    bool reserve_world_bytes(Peer &peer, std::size_t bytes, Clock::time_point now);
    bool process_movement(HSteamNetConnection connection, Peer &peer, Clock::time_point now);
    Seat *find_seat(const Player &player);
    void release_seat(const Player &player, HSteamNetConnection connection);
    void update_seated_characters(Clock::time_point now);
    protocol::VehicleActionStatus change_seat(Player &player, HSteamNetConnection connection,
                                               const protocol::VehicleAction &action);
    void retire_session(std::uint64_t session, const char *reason);
    void expire_suspended(Clock::time_point now);
    void close_transport(HSteamNetConnection connection, const char *reason, bool linger,
                         int reasonCode);
    void suspend_or_close(HSteamNetConnection connection, const char *reason, bool linger,
                          int reasonCode = 1000);
    void drop(HSteamNetConnection connection, protocol::ErrorCode code, const char *reason);
    void close(HSteamNetConnection connection, const char *reason, bool linger,
               int reasonCode = 1000);
    void record_player_change(PlayerChangeKind kind, PlayerSession session);
    NetworkRuntime &network_;
    ServerConfig config_;
    std::shared_ptr<spdlog::logger> logger_;
    IGameAdapter *world_;
    JoinTickets *tickets_;
    std::shared_ptr<const AdmissionPolicy> admission_;
    bool moderationUnavailable_ = false;
    bool blocked(std::string name) const;
    ResourceEventSink resourceEventSink_;
    std::vector<Vehicle> vehicles_;
    std::vector<protocol::CatalogEntity> catalog_;
    std::uint64_t catalogRevision_ = 1;
    std::vector<protocol::WorldEntity> lastWorld_;
    std::optional<WorldInterest> interest_;
    protocol::WorldClock worldClock_{0, 1, 0, 43'200'000, 1};
    protocol::Weather weather_{};
    std::uint64_t weatherRevision_ = 1;
    protocol::Environment environment_{};
    std::uint64_t environmentRevision_ = 1;
    std::uint64_t worldRevision_ = 1;
    HSteamListenSocket listener_ = k_HSteamListenSocket_Invalid;
    HSteamNetPollGroup pollGroup_ = k_HSteamNetPollGroup_Invalid;
    std::unordered_map<HSteamNetConnection, Peer> peers_;
    std::unordered_map<std::uint64_t, SuspendedSession> suspended_;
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
