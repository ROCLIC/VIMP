// ROCLIC
#pragma once
#include "adapters/interface/client_adapter.hpp"
#include "engine/networking/clock_offset.hpp"
#include "engine/networking/ping_tracker.hpp"
#include "engine/voice/mixer.hpp"
#include "engine/voice/playout.hpp"
#include "engine/voice/codec.hpp"
#include "engine/voice/frame.hpp"
#include "engine/networking/runtime.hpp"
#include "engine/synchronization/interpolation.hpp"
#include "engine/synchronization/motion.hpp"
#include "engine/synchronization/world_assembly.hpp"
#include <set>
#include <optional>

namespace vimp {
enum class ClientState {
    Idle, Connecting, Handshaking, Active, Disconnecting, Closed, Failed, WaitingToReconnect
};
struct ConnectOptions {
    std::uint32_t requestedCapabilities =
        protocol::observation_capabilities | protocol::compressed_world_capability |
        protocol::clock_sync_capability | protocol::world_delta_capability |
        protocol::entity_capabilities | protocol::actor_action_capability | protocol::scene_capabilities |
        protocol::interaction_capability | protocol::extension_capability;
    std::uint32_t requiredCapabilities = protocol::base_capabilities;
    std::string joinTicket{};
    std::uint32_t reconnectAttempts = 0;
    std::uint32_t requestedExtensions = protocol::supported_extensions;
};
struct ClientNetworkStatistics {
    std::uint64_t session, pongs, snapshotSequence;
    std::optional<double> applicationRttMs;
    int transportRttMs;
    float sentBytesPerSecond, receivedBytesPerSecond;
    float sentPacketsPerSecond, receivedPacketsPerSecond;
    int pendingReliableBytes, pendingUnreliableBytes;
};

class Client {
  public:
    Client(NetworkRuntime &network, std::shared_ptr<spdlog::logger> logger);
    ~Client();
    Client(const Client &) = delete;
    Client &operator=(const Client &) = delete;
    void connect(const std::string &host, std::uint16_t port, std::string name,
                 ConnectOptions options = {});
    void poll();
    enum class Talk { Off, Released, Pressed };
    void enable_push_to_talk(bool enabled) { talk_ = enabled ? Talk::Released : Talk::Off; }
    void press_to_talk(bool pressed) {
        if (talk_ != Talk::Off)
            talk_ = pressed ? Talk::Pressed : Talk::Released;
    }
    Talk talk_state() const { return talk_; }
    bool set_voice_gain(std::uint64_t sender, double gain) { return mixer_.set_gain(sender, gain); }
    void set_voice_delay(unsigned ms) {
        if (ms > 100)
            throw std::invalid_argument("Voice delay outside 0..100 ms");
        voiceDelay_ = ms;
        streams_.clear();
    }
    void enable_opus(int bitrate = 24000) { encoder_.emplace(bitrate); }
    void mute_microphone(bool mute) { mutedMicrophone_ = mute; }
    bool mute_voice(std::uint64_t session, bool mute) {
        if (!session || (mute && mutedPeers_.size() >= 512 && !mutedPeers_.contains(session)))
            return false;
        if (mute) {
            mutedPeers_.insert(session);
            streams_.erase(session);
        }
        else
            mutedPeers_.erase(session);
        return true;
    }
    void set_playback_sink(std::function<void(const voice::Pcm &)> sink) {
        playbackSink_ = std::move(sink);
        nextPlayback_ = {};
    }
    void set_voice_sink(std::function<void(const voice::Frame &)> sink) { voiceSink_ = std::move(sink); }
    bool send_voice(const voice::Pcm &samples, voice::Channel channel = {});
    bool ping();
    bool move(MoveDirection direction);
    bool sample_movement(IClientAdapter &adapter);
    bool present(IClientAdapter &adapter, Clock::time_point now);
    using WorldEventSink = std::function<void(const protocol::WorldEvent &)>;
    void set_world_event_sink(WorldEventSink sink) { worldEventSink_ = std::move(sink); }
    std::uint32_t extensions() const { return extensions_.value_or(0); }
    using InteractionSink = std::function<void(const protocol::PropInteraction &)>;
    void set_interaction_sink(InteractionSink sink) { interactionSink_ = std::move(sink); }
    bool request_prop(EntityId target, bool open);
    using ActionSink = std::function<void(const protocol::ActorAction &)>;
    void set_action_sink(ActionSink sink) { actionSink_ = std::move(sink); }
    bool request_action(protocol::ActionKind action);
    bool request_vehicle(protocol::VehicleActionKind action, EntityId target = 0);
    void disconnect();
    using ResourceEventSink = std::function<void(const protocol::ResourceEvent &)>;
    void set_resource_event_sink(ResourceEventSink sink) { resourceEventSink_ = std::move(sink); }
    bool send_resource_event(std::string_view resource, std::string_view topic,
                             ResourceSetting value);
    std::optional<std::uint32_t> world_millis(Clock::time_point now) const;
    const std::optional<protocol::WeatherUpdate> &weather() const { return weather_; }
    const std::optional<protocol::EnvironmentUpdate> &environment() const { return environment_; }
    ClientState state() const { return state_; }
    std::uint64_t session() const { return session_; }
    std::uint64_t received_messages() const { return receivedMessages_; }
    std::uint64_t received_bytes() const { return receivedBytes_; }
    std::uint64_t fragments_received() const { return fragmentsReceived_; }
    std::uint64_t compressed_fragments() const { return compressedFragments_; }
    std::uint64_t fragment_savings() const { return fragmentSavings_; }
    std::uint64_t pong_count() const { return pongs_; }
    std::optional<double> rtt_ms() const { return rttMs_; }
    std::optional<ClockOffsetEstimate> clock_offset() const { return clockOffset_.estimate(); }
    const std::string &error() const { return error_; }
    std::optional<protocol::ErrorCode> error_code() const { return errorCode_; }
    std::optional<int> transport_end_reason() const { return transportEndReason_; }
    std::uint32_t capabilities() const { return capabilities_; }
    const std::optional<protocol::PositionSnapshot> &latest_snapshot() const { return snapshot_; }
    std::optional<InterpolatedWorld> render_world(Clock::time_point renderAt) const;
    std::optional<InterpolatedWorld> render_buffered_world(Clock::time_point now);
    Clock::duration interpolation_delay() const { return interpolation_.playback_delay(); }
    std::uint64_t missing_world_baselines() const { return worldAssembly_.missing_baselines(); }
    std::optional<ClientNetworkStatistics> network_statistics() const;
    std::optional<EntityId> player_entity() const { return playerEntity_; }
    std::optional<EntityId> vehicle() const { return vehicle_; }
    std::uint8_t vehicle_seat() const { return vehicleSeat_; }
    const std::optional<protocol::VehicleActionResult> &vehicle_action_result() const {
        return vehicleActionResult_;
    }
    const std::optional<LocalPrediction> &prediction() const { return prediction_; }
    // ROCLIC

  private:
    std::function<void(const voice::Pcm &)> playbackSink_;
    Clock::time_point nextPlayback_{};
    std::function<void(const voice::Frame &)> voiceSink_;
    std::optional<voice::Encoder> encoder_;
    std::map<std::uint64_t, voice::Playout> streams_;
    unsigned voiceDelay_ = 30;
    voice::Mixer mixer_;
    bool mutedMicrophone_ = false;
    std::set<std::uint64_t> mutedPeers_;
    Talk talk_ = Talk::Off;
    std::uint32_t voiceSequence_ = 0;
    struct PendingVehicleAction {
        protocol::VehicleAction action;
        Clock::time_point sent;
    };
    void handle(const SteamNetworkingMessage_t &message);
    void receive_world(std::expected<std::optional<CompleteWorld>, std::string_view> result);
    void receive_vehicle_result(const protocol::VehicleActionResult &result);
    void open_connection(ConnectOptions options);
    void finish(ClientState state, std::string reason, bool retryable = false);
    std::uint64_t receivedMessages_ = 0, receivedBytes_ = 0;
    NetworkRuntime &network_;
    std::shared_ptr<spdlog::logger> logger_;
    HSteamNetConnection connection_ = k_HSteamNetConnection_Invalid;
    ClientState state_ = ClientState::Idle;
    std::string name_, error_;
    std::string host_;
    std::uint16_t port_ = 0;
    std::uint32_t reconnectRemaining_ = 0;
    bool reconnecting_ = false;
    std::uint64_t resumeSession_ = 0;
    std::optional<protocol::ResumeToken> resumeToken_;
    Clock::time_point nextReconnect_{};
    std::uint64_t fragmentsReceived_ = 0;
    std::uint64_t compressedFragments_ = 0, fragmentSavings_ = 0;
    std::uint64_t nonce_ = 0, session_ = 0, pongs_ = 0;
    ConnectOptions options_;
    std::uint32_t capabilities_ = 0;
    std::optional<protocol::WorldClock> worldClock_;
    std::optional<protocol::WeatherUpdate> weather_;
    std::optional<protocol::EnvironmentUpdate> environment_;
    WorldEventSink worldEventSink_;
    std::optional<std::uint32_t> extensions_;
    InteractionSink interactionSink_;
    ActionSink actionSink_;
    std::uint64_t actionSequence_ = 0;
    ResourceEventSink resourceEventSink_;
    TrafficLimiter resourceInput_{
        protocol::resource_events_per_second, protocol::resource_event_bytes_per_second, {}};
    TrafficLimiter resourceOutput_{
        protocol::resource_events_per_second, protocol::resource_event_bytes_per_second, {}};
    PingTracker pings_;
    ClockOffsetTracker clockOffset_;
    std::optional<protocol::ErrorCode> errorCode_;
    std::optional<int> transportEndReason_;
    std::uint32_t heartbeatMs_ = 1000, timeoutMs_ = 10000;
    Clock::time_point started_{}, lastActivity_{}, lastPing_{}, disconnectStarted_{};
    std::optional<double> rttMs_;
    std::optional<protocol::PositionSnapshot> snapshot_;
    WorldAssembly worldAssembly_;
    WorldInterpolation interpolation_;
    std::vector<protocol::CatalogEntity> catalog_;
    std::optional<EntityId> playerEntity_;
    std::optional<LocalPrediction> prediction_;
    std::optional<EntityId> vehicle_;
    std::uint8_t vehicleSeat_ = protocol::no_vehicle_seat;
    std::uint64_t lastVehicleRequest_ = 0, lastMoveSent_ = 0;
    std::optional<std::uint64_t> transitionFence_;
    std::optional<PendingVehicleAction> pendingVehicleAction_;
    std::optional<protocol::VehicleActionResult> vehicleActionResult_;
};
} // namespace vimp
// ROCLIC
