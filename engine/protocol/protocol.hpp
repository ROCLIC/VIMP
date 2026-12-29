// ROCLIC
#pragma once
#include "engine/core/resource_event.hpp"
#include "engine/entities/kind.hpp"
#include "engine/protocol/movement.hpp"
#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>
// ROCLIC

namespace vimp::protocol {
inline constexpr std::uint16_t version = 2;
inline constexpr std::uint32_t heartbeat_capability = 1U << 0;
inline constexpr std::uint32_t graceful_disconnect_capability = 1U << 1;
inline constexpr std::uint32_t position_snapshot_capability = 1U << 2;
inline constexpr std::uint32_t player_movement_capability = 1U << 3;
inline constexpr std::uint32_t world_catalog_capability = 1U << 4;
inline constexpr std::uint32_t vehicle_control_capability = 1U << 5;
inline constexpr std::uint32_t join_ticket_capability = 1U << 6;
inline constexpr std::uint32_t fragmented_world_capability = 1U << 7;
inline constexpr std::uint32_t idle_world_capability = 1U << 8;
inline constexpr std::uint32_t resource_events_capability = 1U << 9;
inline constexpr std::uint32_t vehicle_seating_capability = 1U << 10;
inline constexpr std::uint32_t compressed_world_capability = 1U << 11;
inline constexpr std::uint32_t resume_session_capability = 1U << 12;
inline constexpr std::uint32_t clock_sync_capability = 1U << 13;
inline constexpr std::uint32_t world_delta_capability = 1U << 14;
inline constexpr std::uint32_t pedestrian_state_capability = 1U << 15;
inline constexpr std::uint32_t npc_state_capability = 1U << 16;
inline constexpr std::uint32_t traffic_state_capability = 1U << 17;
inline constexpr std::uint32_t officer_state_capability = 1U << 18;
inline constexpr std::uint32_t animal_state_capability = 1U << 19;
inline constexpr std::uint32_t object_state_capability = 1U << 20;
inline constexpr std::uint32_t prop_state_capability = 1U << 21;
inline constexpr std::uint32_t animation_capability = 1U << 22;
inline constexpr std::uint32_t locomotion_capability = 1U << 23;
inline constexpr std::uint32_t health_capability = 1U << 24;
inline constexpr std::uint32_t equipment_capability = 1U << 25;
inline constexpr std::uint32_t actor_action_capability = 1U << 26;
inline constexpr std::uint32_t environment_capability = 1U << 27;
inline constexpr std::uint32_t world_clock_capability = 1U << 28;
inline constexpr std::uint32_t weather_capability = 1U << 29;
inline constexpr std::uint32_t interaction_capability = 1U << 30;
inline constexpr std::uint32_t extension_capability = 1U << 31;
inline constexpr std::uint32_t world_events_extension = 1U << 0;
inline constexpr std::uint32_t vehicle_state_extension = 1U << 1;
inline constexpr std::uint32_t vehicle_dynamics_extension = 1U << 2;
inline constexpr std::uint32_t vehicle_details_extension = 1U << 3;
inline constexpr std::uint32_t voice_extension = 1U << 4;
inline constexpr std::uint32_t attachment_extension = 1U << 5;
inline constexpr std::uint32_t supported_extensions =
    world_events_extension | vehicle_state_extension | vehicle_dynamics_extension | vehicle_details_extension |
    voice_extension | attachment_extension;
// Optional request bits are filtered. A response must already satisfy these dependencies.
constexpr std::uint32_t negotiated_extensions(std::uint32_t requested) {
    auto mask = requested & supported_extensions;
    if (!(mask & vehicle_state_extension))
        mask &= ~vehicle_dynamics_extension;
    if (!(mask & vehicle_dynamics_extension))
        mask &= ~vehicle_details_extension;
    return mask;
}
inline constexpr std::uint64_t dynamics_view = 1ULL << 32;
inline constexpr std::uint64_t details_view = 1ULL << 33;
inline constexpr std::uint64_t attachment_view = 1ULL << 34;
constexpr std::uint64_t view_capabilities(std::uint32_t base, std::uint32_t extensions) {
    if (!(base & extension_capability))
        return base;
    const std::uint64_t view = base | ((extensions & attachment_extension) ? attachment_view : 0);
    if (!(extensions & vehicle_state_extension))
        return view & ~std::uint64_t{extension_capability};
    if (!(extensions & vehicle_dynamics_extension))
        return view;
    return view | dynamics_view | ((extensions & vehicle_details_extension) ? details_view : 0);
}
inline constexpr std::uint32_t scene_capabilities =
    environment_capability | world_clock_capability | weather_capability;
inline constexpr std::uint32_t entity_capabilities =
    pedestrian_state_capability | npc_state_capability | traffic_state_capability |
    officer_state_capability | animal_state_capability | object_state_capability | prop_state_capability |
    animation_capability | locomotion_capability | health_capability | equipment_capability;
constexpr std::uint32_t required_entity_capability(EntityKind kind, EntityState state) {
    switch (kind) {
    case EntityKind::Player:
        return state == EntityState::Idle ? 0U : locomotion_capability;
    case EntityKind::Object:
        return state == EntityState::Idle ? 0U : object_state_capability;
    case EntityKind::Pedestrian:
        return pedestrian_state_capability;
    case EntityKind::Npc:
        return npc_state_capability;
    case EntityKind::Traffic:
        return traffic_state_capability;
    case EntityKind::Officer:
        return officer_state_capability;
    case EntityKind::Animal:
        return animal_state_capability;
    case EntityKind::Prop:
        return prop_state_capability;
    default:
        return 0;
    }
}
inline constexpr std::uint32_t base_capabilities =
    heartbeat_capability | graceful_disconnect_capability;
inline constexpr std::uint32_t observation_capabilities =
    base_capabilities | position_snapshot_capability | world_catalog_capability |
    fragmented_world_capability | idle_world_capability;
inline constexpr std::uint32_t world_capabilities =
    observation_capabilities | player_movement_capability | vehicle_control_capability;
inline constexpr std::uint32_t supported_capabilities =
    world_capabilities | join_ticket_capability | resource_events_capability |
    vehicle_seating_capability | compressed_world_capability | resume_session_capability |
    clock_sync_capability | world_delta_capability | entity_capabilities | actor_action_capability |
    scene_capabilities | interaction_capability | extension_capability;
inline constexpr std::size_t join_ticket_size = 112;
inline constexpr std::size_t header_size = 12;
inline constexpr std::size_t max_packet_size = 256;
inline constexpr std::uint32_t resource_events_per_second = 12;
inline constexpr std::uint32_t resource_event_bytes_per_second =
    resource_events_per_second * max_packet_size;
enum class Type : std::uint8_t {
    ClientHello = 1,
    ServerWelcome = 2,
    ClientDisconnect = 3,
    Ping = 4,
    Pong = 5,
    Error = 6,
    PositionSnapshot = 7,
    MoveInput = 8,
    PlayerAssigned = 9,
    PlayerState = 10,
    WorldCatalog = 11,
    WorldFragment = 12,
    ResourceEvent = 13,
    VehicleAction = 14,
    VehicleActionResult = 15,
    ClientResume = 16,
    WorldDelta = 17,
    ActionRequest = 18,
    ActorAction = 19,
    EnvironmentUpdate = 20,
    WorldClock = 21,
    WeatherUpdate = 22,
    PropRequest = 23,
    PropInteraction = 24,
    Extensions = 25,
    WorldEvent = 26
};
enum class ErrorCode : std::uint16_t {
    InvalidPacket = 1,
    UnexpectedMessage,
    ServerFull,
    HandshakeTimeout,
    Timeout,
    RateLimit,
    ServerShutdown,
    InternalError,
    UnsupportedCapabilities,
    AuthenticationFailed,
    ResumeUnavailable,
    ResumePending
};
struct ClientHello {
    std::uint64_t nonce;
    std::string name;
    std::uint32_t requestedCapabilities = base_capabilities;
    std::uint32_t requiredCapabilities = base_capabilities;
    std::string joinTicket{};
    bool operator==(const ClientHello &) const = default;
};
using ResumeToken = std::array<std::uint8_t, 32>;

struct ResumePlayerState {
    std::uint64_t entity;
    std::uint64_t vehicle;
    std::uint8_t seat;
    MotionPoint position;
    bool operator==(const ResumePlayerState &) const = default;
};
struct ServerWelcome {
    std::uint64_t session;
    std::uint64_t nonce;
    std::uint32_t heartbeatMs;
    std::uint32_t timeoutMs;
    std::uint32_t capabilities = base_capabilities;
    std::optional<ResumeToken> resumeToken{};
    std::optional<ResumePlayerState> restoredPlayer{};
    bool operator==(const ServerWelcome &) const = default;
};
struct ClientResume {
    std::uint64_t session;
    std::uint64_t nonce;
    ResumeToken token;
    bool operator==(const ClientResume &) const = default;
};
struct ClientDisconnect {
    std::uint64_t session;
    std::uint16_t reason = 0;
    bool operator==(const ClientDisconnect &) const = default;
};
struct Ping {
    std::uint64_t session;
    std::uint64_t sequence;
    bool operator==(const Ping &) const = default;
};
struct PongStamps {
    std::uint64_t receivedUs, sentUs;
    bool operator==(const PongStamps &) const = default;
};
struct Pong {
    std::uint64_t session;
    std::uint64_t sequence;
    std::optional<PongStamps> clock{};
    bool operator==(const Pong &) const = default;
};
struct Error {
    ErrorCode code;
    std::string message;
    bool operator==(const Error &) const = default;
};
struct EntityPosition {
    std::uint64_t id;
    std::int32_t xMm, yMm, zMm;
    bool operator==(const EntityPosition &) const = default;
};
inline constexpr std::size_t snapshot_header_size = 17;
inline constexpr std::size_t snapshot_entity_size = 20;
inline constexpr std::size_t max_snapshot_entities =
    (max_packet_size - header_size - snapshot_header_size) / snapshot_entity_size;
inline constexpr std::int32_t max_position_mm = 1'000'000'000;
struct PositionSnapshot {
    std::uint64_t session;
    std::uint64_t sequence;
    std::vector<EntityPosition> entities;
    bool operator==(const PositionSnapshot &) const = default;
};
struct MoveInput {
    std::uint64_t session;
    std::uint64_t sequence;
    MoveDirection direction;
    bool operator==(const MoveInput &) const = default;
};
struct PlayerAssigned {
    std::uint64_t session;
    std::uint64_t entity;
    MotionPoint position;
    bool operator==(const PlayerAssigned &) const = default;
};
struct PlayerState {
    std::uint64_t session;
    std::uint64_t acknowledged;
    MotionPoint position;
    bool operator==(const PlayerState &) const = default;
};
struct CatalogEntity {
    std::uint64_t id;
    EntityKind kind;
    EntityState state = EntityState::Idle;
    Animation animation{};
    ActorStatus status{};
    VehicleState vehicle{};
    std::uint64_t parent = 0;
    bool operator==(const CatalogEntity &) const = default;
};
struct WorldCatalog {
    std::uint64_t session;
    std::vector<CatalogEntity> entries;
    bool operator==(const WorldCatalog &) const = default;
};
inline constexpr std::size_t catalog_header_size = 9;
inline constexpr std::size_t catalog_entity_size = 9;
inline constexpr std::size_t max_world_entities = 64;
inline constexpr std::size_t world_fragment_header_size = 19;
inline constexpr std::size_t world_entity_size = 21;
inline constexpr std::size_t world_fragment_capacity =
    (max_packet_size - header_size - world_fragment_header_size) / world_entity_size;

struct WorldEntity {
    EntityPosition position;
    EntityKind kind = EntityKind::Unknown;
    EntityState state = EntityState::Idle;
    Animation animation{};
    ActorStatus status{};
    VehicleState vehicle{};
    std::uint64_t parent = 0;
    bool operator==(const WorldEntity &) const = default;
};
bool valid_attachments(std::span<const WorldEntity> sorted);
inline constexpr std::uint8_t animation_field = 0x10;
inline constexpr std::uint8_t health_field = 0x20;
inline constexpr std::uint8_t equipment_field = 0x40;
inline constexpr std::uint8_t vehicle_field = 0x80;
inline constexpr std::uint8_t dynamics_field = 0x08;
inline constexpr std::uint8_t attachment_field = 0x04;
inline constexpr std::uint8_t attached_total = 0x80;
static_assert(max_world_entities < attached_total);
inline constexpr std::uint8_t known_fields =
    animation_field | health_field | equipment_field | vehicle_field | dynamics_field | attachment_field;
constexpr std::uint8_t fields_for(const auto &entity) {
    std::uint8_t fields = 0;
    if (entity.animation != Animation{})
        fields |= animation_field;
    if (entity.status.health != 100)
        fields |= health_field;
    if (entity.status.equipment != Equipment::None)
        fields |= equipment_field;
    if (entity.vehicle != VehicleState{})
        fields |= vehicle_field;
    if (has_dynamics(entity.vehicle))
        fields |= dynamics_field;
    if (entity.parent)
        fields |= attachment_field;
    return fields;
}
constexpr std::size_t field_bytes(std::uint8_t fields) {
    return ((fields & animation_field) ? 2U : 0U) + ((fields & health_field) ? 1U : 0U) +
           ((fields & equipment_field) ? 1U : 0U) + ((fields & vehicle_field) ? 6U : 0U) +
           ((fields & dynamics_field) ? 16U : 0U) + ((fields & attachment_field) ? 8U : 0U);
}
constexpr std::size_t fragment_capacity(std::uint8_t fields) {
    return (max_packet_size - header_size - world_fragment_header_size) /
           (world_entity_size + field_bytes(fields));
}
struct WorldFragment {
    std::uint64_t session;
    std::uint64_t sequence;
    std::uint8_t total;
    std::uint8_t start;
    std::vector<WorldEntity> entities;
    std::uint8_t fields = 0;
    std::size_t uncompressed_size() const {
        return header_size + world_fragment_header_size + entities.size() * (world_entity_size + field_bytes(fields));
    }
    bool operator==(const WorldFragment &) const = default;
};
bool valid_world_fragment_shape(std::size_t total, std::size_t start, std::size_t count,
                                std::uint8_t fields = 0);
inline constexpr std::size_t world_delta_header_size = header_size + 25;
inline constexpr std::size_t world_delta_removal_size = 9;
inline constexpr std::size_t world_delta_update_size = world_entity_size;

struct WorldDeltaEntry {
    std::uint64_t id;
    std::optional<MotionPoint> position;
    EntityKind kind = EntityKind::Unknown;
    EntityState state = EntityState::Idle;
    Animation animation{};
    ActorStatus status{};
    VehicleState vehicle{};
    std::uint64_t parent = 0;
    bool operator==(const WorldDeltaEntry &) const = default;
};
struct WorldDelta {
    std::uint64_t session;
    std::uint64_t sequence;
    std::uint64_t baseline;
    std::vector<WorldDeltaEntry> changes;
    bool operator==(const WorldDelta &) const = default;
};
enum class ActionKind : std::uint8_t { Wave = 1, Nod, Clap };
constexpr bool valid_action(ActionKind action) {
    return action >= ActionKind::Wave && action <= ActionKind::Clap;
}
struct ActionRequest {
    std::uint64_t session;
    ActionKind action;
    bool operator==(const ActionRequest &) const = default;
};
struct ActorAction {
    std::uint64_t session, sequence, actor;
    ActionKind action;
    bool operator==(const ActorAction &) const = default;
};
struct Environment {
    std::uint16_t visibilityMeters = 10000;
    std::uint16_t windCmPerSecond = 0;
    std::uint16_t windDegrees = 0;
    bool operator==(const Environment &) const = default;
};
constexpr bool valid_environment(Environment value) {
    return value.visibilityMeters > 0 && value.visibilityMeters <= 50000 &&
           value.windCmPerSecond <= 10000 && value.windDegrees < 360;
}
struct EnvironmentUpdate {
    std::uint64_t session, revision;
    Environment value;
    bool operator==(const EnvironmentUpdate &) const = default;
};
inline constexpr std::uint32_t day_ms = 86'400'000;
struct WorldClock {
    std::uint64_t session, revision, serverUs;
    std::uint32_t dayMs;
    std::uint8_t rate;
    bool operator==(const WorldClock &) const = default;
};

constexpr std::uint32_t world_millis_at(const WorldClock &clock, std::uint64_t serverUs) {
    constexpr auto dayUs = std::uint64_t{day_ms} * 1000;
    const auto elapsed = serverUs > clock.serverUs ? (serverUs - clock.serverUs) % dayUs : 0;
    return static_cast<std::uint32_t>((clock.dayMs + elapsed * clock.rate / 1000) % day_ms);
}
enum class WeatherKind : std::uint8_t { Clear, Cloudy, Rain, Fog };
struct Weather {
    WeatherKind kind = WeatherKind::Clear;
    std::uint8_t intensity = 0;
    bool operator==(const Weather &) const = default;
};
constexpr bool valid_weather(Weather value) {
    return value.kind <= WeatherKind::Fog && value.intensity <= 100 &&
           ((value.kind == WeatherKind::Clear) == (value.intensity == 0));
}
struct WeatherUpdate {
    std::uint64_t session, revision;
    Weather value;
    bool operator==(const WeatherUpdate &) const = default;
};
struct PropRequest {
    std::uint64_t session, target;
    bool open;
    bool operator==(const PropRequest &) const = default;
};
struct PropInteraction {
    std::uint64_t session, actor, target;
    bool open;
    bool operator==(const PropInteraction &) const = default;
};
struct Extensions {
    std::uint64_t session;
    std::uint32_t mask;
    bool operator==(const Extensions &) const = default;
};
struct WorldEvent {
    std::uint64_t session, source;
    std::string topic;
    ResourceSetting value;
    bool operator==(const WorldEvent &) const = default;
};
struct ResourceEvent {
    std::uint64_t session;
    std::string resource;
    std::string topic;
    ResourceSetting value;
    bool operator==(const ResourceEvent &) const = default;
};
bool valid_resource_event(const ResourceEvent &event);

enum class VehicleActionKind : std::uint8_t { EnterDriver = 1, EnterPassenger, Exit };
enum class VehicleActionStatus : std::uint8_t {
    Applied = 0,
    AlreadySeated,
    NotSeated,
    Unavailable,
    TooFar,
    Occupied
};
inline constexpr std::uint8_t driver_seat = 0;
inline constexpr std::uint8_t max_passenger_seats = 3;
inline constexpr std::uint8_t no_vehicle_seat = 255;

struct VehicleAction {
    std::uint64_t session;
    std::uint64_t request;
    VehicleActionKind action;
    std::uint64_t vehicle;
    bool operator==(const VehicleAction &) const = default;
};
struct VehicleActionResult {
    std::uint64_t session;
    std::uint64_t request;
    VehicleActionStatus status;
    std::uint64_t acknowledged;
    std::uint64_t entity;
    std::uint64_t vehicle;
    std::uint8_t seat;
    MotionPoint position;
    bool operator==(const VehicleActionResult &) const = default;
};
using Packet = std::variant<ClientHello, ServerWelcome, ClientDisconnect, Ping, Pong, Error,
                            PositionSnapshot, MoveInput, PlayerAssigned, PlayerState, WorldCatalog,
                            WorldFragment, ResourceEvent, VehicleAction, VehicleActionResult,
                            ClientResume, WorldDelta, ActionRequest, ActorAction, EnvironmentUpdate, WorldClock, WeatherUpdate,
                            PropRequest, PropInteraction, Extensions, WorldEvent>;
Type type(const Packet &packet);
bool reliable(Type type);
bool valid_join_ticket(std::string_view ticket);
std::vector<std::uint8_t> encode(const Packet &packet);
std::expected<Packet, std::string> decode(std::span<const std::uint8_t> bytes,
                                        bool allowCompressedWorld = false,
                                        std::uint64_t entityCapabilities = 0);

class PreparedWorldFragment {
  public:
    explicit PreparedWorldFragment(WorldFragment fragment);
    // The view remains valid until the next call or until this packet is destroyed.
    std::span<const std::uint8_t> for_session(std::uint64_t session, bool allowCompression = false);
    std::size_t size(bool allowCompression = false) const {
        return allowCompression && compressed_ && !compressed_->empty() ? compressed_->size()
                                                                         : bytes_.size();
    }

  private:
    std::vector<std::uint8_t> bytes_;
    std::optional<std::vector<std::uint8_t>> compressed_;
};
} // namespace vimp::protocol
// ROCLIC
