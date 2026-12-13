// ROCLIC
#pragma once
#include "engine/core/resource_event.hpp"
#include "engine/entities/kind.hpp"
#include "engine/protocol/movement.hpp"
#include <cstdint>
#include <expected>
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
inline constexpr std::uint32_t base_capabilities =
    heartbeat_capability | graceful_disconnect_capability;
inline constexpr std::uint32_t observation_capabilities =
    base_capabilities | position_snapshot_capability | world_catalog_capability |
    fragmented_world_capability | idle_world_capability;
inline constexpr std::uint32_t world_capabilities =
    observation_capabilities | player_movement_capability | vehicle_control_capability;
inline constexpr std::uint32_t supported_capabilities =
    world_capabilities | join_ticket_capability | resource_events_capability;
inline constexpr std::size_t join_ticket_size = 112;
inline constexpr std::size_t header_size = 12;
inline constexpr std::size_t max_packet_size = 256;
inline constexpr std::uint32_t resource_events_per_second = 12;
inline constexpr std::uint32_t resource_event_bytes_per_second =
    resource_events_per_second * max_packet_size;
enum class Type : std::uint8_t {
    ClientHello = 1,
    ServerWelcome,
    ClientDisconnect,
    Ping,
    Pong,
    Error,
    PositionSnapshot,
    MoveInput,
    PlayerAssigned,
    PlayerState,
    WorldCatalog,
    WorldFragment,
    ResourceEvent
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
    AuthenticationFailed
};
struct ClientHello {
    std::uint64_t nonce;
    std::string name;
    std::uint32_t requestedCapabilities = base_capabilities;
    std::uint32_t requiredCapabilities = base_capabilities;
    std::string joinTicket{};
    bool operator==(const ClientHello &) const = default;
};
struct ServerWelcome {
    std::uint64_t session;
    std::uint64_t nonce;
    std::uint32_t heartbeatMs;
    std::uint32_t timeoutMs;
    std::uint32_t capabilities = base_capabilities;
    bool operator==(const ServerWelcome &) const = default;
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
struct Pong {
    std::uint64_t session;
    std::uint64_t sequence;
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
    bool operator==(const CatalogEntity &) const = default;
};
struct WorldCatalog {
    std::uint64_t session;
    std::vector<CatalogEntity> entries;
    bool operator==(const WorldCatalog &) const = default;
};
inline constexpr std::size_t max_world_entities = 64;
inline constexpr std::size_t world_fragment_header_size = 19;
inline constexpr std::size_t world_entity_size = 21;
inline constexpr std::size_t world_fragment_capacity =
    (max_packet_size - header_size - world_fragment_header_size) / world_entity_size;

struct WorldEntity {
    EntityPosition position;
    EntityKind kind = EntityKind::Unknown;
    bool operator==(const WorldEntity &) const = default;
};
struct WorldFragment {
    std::uint64_t session;
    std::uint64_t sequence;
    std::uint8_t total;
    std::uint8_t start;
    std::vector<WorldEntity> entities;
    bool operator==(const WorldFragment &) const = default;
};
bool valid_world_fragment_shape(std::size_t total, std::size_t start, std::size_t count);
struct ResourceEvent {
    std::uint64_t session;
    std::string resource;
    std::string topic;
    ResourceSetting value;
    bool operator==(const ResourceEvent &) const = default;
};
bool valid_resource_event(const ResourceEvent &event);
using Packet = std::variant<ClientHello, ServerWelcome, ClientDisconnect, Ping, Pong, Error,
                            PositionSnapshot, MoveInput, PlayerAssigned, PlayerState, WorldCatalog,
                            WorldFragment, ResourceEvent>;
Type type(const Packet &packet);
bool reliable(Type type);
bool valid_join_ticket(std::string_view ticket);
std::vector<std::uint8_t> encode(const Packet &packet);
std::expected<Packet, std::string> decode(std::span<const std::uint8_t> bytes);

class PreparedWorldFragment {
  public:
    explicit PreparedWorldFragment(WorldFragment fragment);
    // The view remains valid until the next call or until this packet is destroyed.
    std::span<const std::uint8_t> for_session(std::uint64_t session);
    std::size_t size() const { return bytes_.size(); }

  private:
    std::vector<std::uint8_t> bytes_;
};
} // namespace vimp::protocol
// ROCLIC
