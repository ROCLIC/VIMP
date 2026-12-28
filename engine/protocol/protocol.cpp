// ROCLIC
#include "engine/protocol/protocol.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
// ROCLIC

namespace vimp::protocol {
namespace {
bool valid_capability_dependencies(std::uint32_t capabilities) {
    return (!(capabilities & (world_catalog_capability | fragmented_world_capability)) ||
            (capabilities & position_snapshot_capability)) &&
           (!(capabilities & (vehicle_control_capability | vehicle_seating_capability)) ||
            (capabilities & player_movement_capability)) &&
           (!(capabilities & vehicle_seating_capability) ||
            (capabilities & position_snapshot_capability)) &&
           (!(capabilities & idle_world_capability) ||
            (capabilities & fragmented_world_capability)) &&
           (!(capabilities & (compressed_world_capability | entity_capabilities | actor_action_capability |
                              scene_capabilities)) ||
            (capabilities & fragmented_world_capability)) &&
           (!(capabilities & interaction_capability) || (capabilities & prop_state_capability)) &&
           (!(capabilities & world_clock_capability) || (capabilities & clock_sync_capability)) &&
           (!(capabilities & world_delta_capability) ||
            (capabilities & idle_world_capability)) &&
           (!(capabilities & resume_session_capability) ||
            (capabilities & graceful_disconnect_capability));
}

bool valid_vehicle_role(const auto &result) {
    if (!result.entity)
        return false;
    if (!result.vehicle)
        return result.seat == no_vehicle_seat;
    if (result.seat == driver_seat)
        return result.entity == result.vehicle;
    return result.seat <= max_passenger_seats && result.entity != result.vehicle;
}

struct Writer {
    std::vector<std::uint8_t> bytes;
    void integer(std::uint64_t value, unsigned count) {
        for (unsigned i = count; i > 0; --i)
            bytes.push_back(static_cast<std::uint8_t>(value >> ((i - 1) * 8)));
    }
    void text(const std::string &text) {
        integer(text.size(), 1);
        bytes.insert(bytes.end(), text.begin(), text.end());
    }
    void point(MotionPoint value) {
        integer(static_cast<std::uint32_t>(value.xMm), 4);
        integer(static_cast<std::uint32_t>(value.yMm), 4);
        integer(static_cast<std::uint32_t>(value.zMm), 4);
    }
};

void overwrite_integer(std::span<std::uint8_t> bytes, std::uint64_t value) {
    for (std::size_t i = bytes.size(); i > 0; --i) {
        bytes[i - 1] = static_cast<std::uint8_t>(value);
        value >>= 8;
    }
}

constexpr std::size_t flags_offset = 7;
constexpr std::size_t world_prefix_size = header_size + sizeof(std::uint64_t);
constexpr std::uint8_t compressed_world_flag = 1;
constexpr std::uint8_t zero_run = 0x80;

std::vector<std::uint8_t> compress_world(std::span<const std::uint8_t> input) {
    std::vector<std::uint8_t> output;
    output.reserve(input.size());
    const auto prefix = input.first(world_prefix_size);
    output.insert(output.end(), prefix.begin(), prefix.end());
    for (auto tail = input.subspan(world_prefix_size); !tail.empty();) {
        const bool zeros = tail.front() == 0;
        std::size_t count = 1;
        while (count < std::min<std::size_t>(tail.size(), zero_run) &&
               (tail[count] == 0) == zeros)
            ++count;
        if (output.size() + 1 + (zeros ? 0 : count) >= input.size())
            return {};
        output.push_back(static_cast<std::uint8_t>(count - 1 + (zeros ? zero_run : 0)));
        const auto run = tail.first(count);
        if (!zeros)
            output.insert(output.end(), run.begin(), run.end());
        tail = tail.subspan(count);
    }
    output[flags_offset] = compressed_world_flag;
    overwrite_integer(std::span(output).subspan(header_size - 4, 4), output.size() - header_size);
    return output;
}

std::expected<Packet, std::string> decode_compressed_world(
    std::span<const std::uint8_t> input, std::uint64_t capabilities) {
    if (input.size() <= world_prefix_size)
        return std::unexpected("Missing compressed world fragment body");
    std::array<std::uint8_t, max_packet_size> expanded;
    std::copy_n(input.begin(), world_prefix_size, expanded.begin());
    auto destination = std::span(expanded).subspan(world_prefix_size);
    auto source = input.subspan(world_prefix_size);
    while (!source.empty()) {
        const auto control = source.front();
        source = source.subspan(1);
        const auto count = static_cast<std::size_t>(control & (zero_run - 1)) + 1;
        if (count > destination.size() || (!(control & zero_run) && count > source.size()))
            return std::unexpected("Invalid compressed world fragment run");
        if (control & zero_run) {
            std::ranges::fill(destination.first(count), 0);
        } else {
            std::ranges::copy(source.first(count), destination.begin());
            source = source.subspan(count);
        }
        destination = destination.subspan(count);
    }
    const auto size = expanded.size() - destination.size();
    if (size <= input.size())
        return std::unexpected("Compressed world fragment did not shrink");
    expanded[flags_offset] = 0;
    overwrite_integer(std::span(expanded).subspan(header_size - 4, 4), size - header_size);
    return decode(std::span(expanded).first(size), false, capabilities);
}

struct Reader {
    std::span<const std::uint8_t> bytes;
    std::size_t offset = 0;
    std::uint64_t integer(unsigned count) {
        if (bytes.size() - offset < count)
            throw std::invalid_argument("Truncated integer");
        std::uint64_t value = 0;
        for (unsigned i = 0; i < count; ++i)
            value = (value << 8) | bytes[offset++];
        return value;
    }
    std::string blob(std::size_t max) {
        const auto length = static_cast<std::size_t>(integer(1));
        if (length > max || bytes.size() - offset < length)
            throw std::invalid_argument("Invalid string length");
        std::string text(bytes.begin() + static_cast<std::ptrdiff_t>(offset),
                         bytes.begin() + static_cast<std::ptrdiff_t>(offset + length));
        offset += length;
        return text;
    }
    std::string text(std::size_t max) {
        auto text = blob(max);
        if (text.empty() || !std::all_of(text.begin(), text.end(),
                                         [](unsigned char c) { return c >= 32 && c <= 126; }))
            throw std::invalid_argument("Expected printable ASCII");
        return text;
    }
    MotionPoint point() {
        const auto coordinate = [this] {
            const auto value = static_cast<std::int32_t>(integer(4));
            if (value < -max_position_mm || value > max_position_mm)
                throw std::invalid_argument("Position coordinate out of range");
            return value;
        };
        return {coordinate(), coordinate(), coordinate()};
    }
    ResumeToken token() {
        ResumeToken value{};
        for (auto &byte : value)
            byte = static_cast<std::uint8_t>(integer(1));
        if (std::ranges::all_of(value, [](auto byte) { return byte == 0; }))
            throw std::invalid_argument("Invalid resume credential");
        return value;
    }
};
enum class EventValueType : std::uint8_t { False = 1, True, Number, Text };
constexpr std::uint8_t deltaRemoval = 0xff;

std::uint8_t entity_tag(EntityKind kind, EntityState state) {
    if (kind > last_entity_kind || !valid_state(kind, state))
        throw std::invalid_argument("Invalid entity type or state");
    return static_cast<std::uint8_t>(static_cast<unsigned>(kind) | (static_cast<unsigned>(state) << 4));
}

std::pair<EntityKind, EntityState> read_tag(std::uint64_t tag, std::uint64_t capabilities) {
    const auto kind = static_cast<EntityKind>(tag & 15);
    const auto state = static_cast<EntityState>(tag >> 4);
    if (kind > last_entity_kind || !valid_state(kind, state) ||
        (required_entity_capability(kind, state) & ~capabilities) != 0)
        throw std::invalid_argument("Invalid or unnegotiated entity tag");
    return {kind, state};
}

constexpr std::uint8_t deltaExtended = 0xfe;

void read_fields(Reader &reader, std::uint8_t fields, std::uint64_t capabilities, auto &entity) {
    if ((fields & attachment_field) && !(capabilities & attachment_view))
        throw std::invalid_argument("Unnegotiated attachment");
    if ((fields & dynamics_field) && (!(fields & vehicle_field) || !(capabilities & dynamics_view)))
        throw std::invalid_argument("Unnegotiated vehicle dynamics");
    if ((fields & ~known_fields) || ((fields & animation_field) && !(capabilities & animation_capability)) ||
        ((fields & health_field) && !(capabilities & health_capability)) ||
        ((fields & equipment_field) && !(capabilities & equipment_capability)) ||
        ((fields & vehicle_field) && !(capabilities & extension_capability)))
        throw std::invalid_argument("Unnegotiated entity fields");
    if (fields & animation_field)
        entity.animation = {static_cast<Clip>(reader.integer(1)), static_cast<std::uint8_t>(reader.integer(1))};
    if (fields & health_field)
        entity.status.health = static_cast<std::uint8_t>(reader.integer(1));
    if (fields & equipment_field)
        entity.status.equipment = static_cast<Equipment>(reader.integer(1));
    if (fields & vehicle_field) {
        entity.vehicle.yaw = static_cast<std::uint16_t>(reader.integer(2));
        entity.vehicle.pitch = static_cast<std::uint16_t>(reader.integer(2));
        entity.vehicle.roll = static_cast<std::uint16_t>(reader.integer(2));
    }
    if (fields & dynamics_field) {
        entity.vehicle.speedCmPerSec = static_cast<std::uint16_t>(reader.integer(2));
        const auto flags = reader.integer(1);
        entity.vehicle.engineOn = !(flags & 1);
        const auto missingFuel = reader.integer(2);
        if (missingFuel > VehicleState::tankMl)
            throw std::invalid_argument("Invalid fuel level");
        entity.vehicle.fuelMl = static_cast<std::uint16_t>(VehicleState::tankMl - missingFuel);
        entity.vehicle.damage = static_cast<std::uint8_t>(reader.integer(1));
        entity.vehicle.openDoors = static_cast<std::uint8_t>(reader.integer(1));
        entity.vehicle.openWindows = static_cast<std::uint8_t>(reader.integer(1));
        entity.vehicle.lights = static_cast<std::uint8_t>(reader.integer(1));
        entity.vehicle.damagedWheels = static_cast<std::uint8_t>(reader.integer(1));
        entity.vehicle.components = static_cast<std::uint8_t>(reader.integer(1));
        entity.vehicle.paintRgb = static_cast<std::uint32_t>(reader.integer(3));
        entity.vehicle.finish = static_cast<std::uint8_t>(reader.integer(1));
        if (flags > 1 || reader.integer(1) ||
            (has_vehicle_details(entity.vehicle) && !(capabilities & details_view)))
            throw std::invalid_argument("Unknown vehicle fields");
    }
    if (fields & attachment_field)
        entity.parent = reader.integer(8);
    if (!valid_vehicle(entity.kind, entity.vehicle) ||
        !valid_animation(entity.kind, entity.animation) || !valid_status(entity.kind, entity.status))
        throw std::invalid_argument("Invalid entity fields");
}

void write_fields(Writer &writer, std::uint8_t fields, const auto &entity) {
    if (fields_for(entity) & ~fields)
        throw std::invalid_argument("Missing entity fields");
    if (fields & animation_field) {
        writer.integer(static_cast<std::uint8_t>(entity.animation.clip), 1);
        writer.integer(entity.animation.phase, 1);
    }
    if (fields & health_field)
        writer.integer(entity.status.health, 1);
    if (fields & equipment_field)
        writer.integer(static_cast<std::uint8_t>(entity.status.equipment), 1);
    if (!valid_vehicle(entity.kind, entity.vehicle))
        throw std::invalid_argument("Invalid vehicle state");
    if (fields & vehicle_field) {
        writer.integer(entity.vehicle.yaw, 2);
        writer.integer(entity.vehicle.pitch, 2);
        writer.integer(entity.vehicle.roll, 2);
    }
    if (fields & dynamics_field) {
        writer.integer(entity.vehicle.speedCmPerSec, 2);
        writer.integer(entity.vehicle.engineOn ? 0 : 1, 1);
        writer.integer(VehicleState::tankMl - entity.vehicle.fuelMl, 2);
        writer.integer(entity.vehicle.damage, 1);
        writer.integer(entity.vehicle.openDoors, 1);
        writer.integer(entity.vehicle.openWindows, 1);
        writer.integer(entity.vehicle.lights, 1);
        writer.integer(entity.vehicle.damagedWheels, 1);
        writer.integer(entity.vehicle.components, 1);
        writer.integer(entity.vehicle.paintRgb, 3);
        writer.integer(entity.vehicle.finish, 1);
        writer.integer(0, 1);
    }
    if (fields & attachment_field)
        writer.integer(entity.parent, 8);
}

WorldDelta read_world_delta(Reader &reader, std::uint64_t capabilities) {
    WorldDelta delta{reader.integer(8), reader.integer(8), reader.integer(8), {}};
    const auto count = reader.integer(1);
    if (!delta.session || !delta.baseline || delta.sequence <= delta.baseline ||
        count > (max_packet_size - world_delta_header_size) / world_delta_removal_size)
        throw std::invalid_argument("Invalid world delta header");
    delta.changes.reserve(count);
    std::uint64_t previous = 0;
    for (std::size_t index = 0; index < count; ++index) {
        const auto id = reader.integer(8);
        const auto kind = reader.integer(1);
        if (id <= previous)
            throw std::invalid_argument("Invalid world delta entity");
        if (kind == deltaRemoval)
            delta.changes.push_back({id, std::nullopt});
        else {
            std::uint8_t fields = 0;
            if (kind == deltaExtended) {
                fields = static_cast<std::uint8_t>(reader.integer(1));
                if (!fields)
                    throw std::invalid_argument("Empty extended delta");
            }
            const auto [type, state] = read_tag(fields ? reader.integer(1) : kind, capabilities);
            const auto point = reader.point();
            WorldDeltaEntry change{id, point, type, state};
            read_fields(reader, fields, capabilities, change);
            if (fields_for(change) != fields)
                throw std::invalid_argument("Redundant delta fields");
            delta.changes.push_back(change);
        }
        previous = id;
    }
    return delta;
}

void write_world_delta(Writer &writer, const WorldDelta &delta) {
    if (delta.changes.size() > (max_packet_size - world_delta_header_size) / world_delta_removal_size)
        throw std::invalid_argument("Too many world delta entries");
    writer.integer(delta.session, 8);
    writer.integer(delta.sequence, 8);
    writer.integer(delta.baseline, 8);
    writer.integer(delta.changes.size(), 1);
    for (const auto &change : delta.changes) {
        writer.integer(change.id, 8);
        if (change.position) {
            const auto fields = fields_for(change);
            if (fields) {
                writer.integer(deltaExtended, 1);
                writer.integer(fields, 1);
            }
            writer.integer(entity_tag(change.kind, change.state), 1);
            writer.point(*change.position);
            write_fields(writer, fields, change);
        } else {
            if (change.kind != EntityKind::Unknown || change.state != EntityState::Idle ||
                fields_for(change))
                throw std::invalid_argument("Invalid kind for a removed entity");
            writer.integer(deltaRemoval, 1);
        }
    }
}

ResourceSetting read_event_value(Reader &reader) {
    switch (static_cast<EventValueType>(reader.integer(1))) {
    case EventValueType::False:
        return false;
    case EventValueType::True:
        return true;
    case EventValueType::Number:
        return std::bit_cast<double>(reader.integer(8));
    case EventValueType::Text:
        return reader.blob(max_resource_event_text_bytes);
    }
    throw std::invalid_argument("Unknown resource event value type");
}

void write_event_value(Writer &writer, const ResourceSetting &value) {
    if (const auto *flag = std::get_if<bool>(&value)) {
        writer.integer(
            static_cast<std::uint8_t>(*flag ? EventValueType::True : EventValueType::False), 1);
    } else if (const auto *number = std::get_if<double>(&value)) {
        writer.integer(static_cast<std::uint8_t>(EventValueType::Number), 1);
        writer.integer(std::bit_cast<std::uint64_t>(*number), 8);
    } else {
        writer.integer(static_cast<std::uint8_t>(EventValueType::Text), 1);
        writer.text(std::get<std::string>(value));
    }
}
} // namespace
// Keep the O(1) dispatch and reject drift between the variant and the wire IDs at build time.
template <Type Id, typename Message>
constexpr bool matches_wire_id =
    std::is_same_v<std::variant_alternative_t<static_cast<std::size_t>(Id) - 1, Packet>, Message>;

static_assert(std::variant_size_v<Packet> == 26);
static_assert(matches_wire_id<Type::ClientHello, ClientHello>);
static_assert(matches_wire_id<Type::ServerWelcome, ServerWelcome>);
static_assert(matches_wire_id<Type::ClientDisconnect, ClientDisconnect>);
static_assert(matches_wire_id<Type::Ping, Ping>);
static_assert(matches_wire_id<Type::Pong, Pong>);
static_assert(matches_wire_id<Type::Error, Error>);
static_assert(matches_wire_id<Type::PositionSnapshot, PositionSnapshot>);
static_assert(matches_wire_id<Type::MoveInput, MoveInput>);
static_assert(matches_wire_id<Type::PlayerAssigned, PlayerAssigned>);
static_assert(matches_wire_id<Type::PlayerState, PlayerState>);
static_assert(matches_wire_id<Type::WorldCatalog, WorldCatalog>);
static_assert(matches_wire_id<Type::WorldFragment, WorldFragment>);
static_assert(matches_wire_id<Type::ResourceEvent, ResourceEvent>);
static_assert(matches_wire_id<Type::VehicleAction, VehicleAction>);
static_assert(matches_wire_id<Type::VehicleActionResult, VehicleActionResult>);
static_assert(matches_wire_id<Type::ClientResume, ClientResume>);
static_assert(matches_wire_id<Type::WorldDelta, WorldDelta>);
static_assert(matches_wire_id<Type::ActionRequest, ActionRequest>);
static_assert(matches_wire_id<Type::ActorAction, ActorAction>);
static_assert(matches_wire_id<Type::EnvironmentUpdate, EnvironmentUpdate>);
static_assert(matches_wire_id<Type::WorldClock, WorldClock>);
static_assert(matches_wire_id<Type::WeatherUpdate, WeatherUpdate>);
static_assert(matches_wire_id<Type::PropRequest, PropRequest>);
static_assert(matches_wire_id<Type::PropInteraction, PropInteraction>);
static_assert(matches_wire_id<Type::Extensions, Extensions>);
static_assert(matches_wire_id<Type::WorldEvent, WorldEvent>);

Type type(const Packet &packet) { return static_cast<Type>(packet.index() + 1); }
bool reliable(Type value) {
    return value != Type::Ping && value != Type::Pong && value != Type::PositionSnapshot &&
           value != Type::PlayerState && value != Type::WorldFragment && value != Type::WorldDelta;
}

bool valid_attachments(std::span<const WorldEntity> sorted) {
    for (const auto &item : sorted) {
        if (!item.parent)
            continue;
        if (item.kind != EntityKind::Object && item.kind != EntityKind::Prop)
            return false;
        const auto owner = std::ranges::lower_bound(sorted, item.parent, {},
            [](const WorldEntity &entity) { return entity.position.id; });
        if (owner == sorted.end() || owner->position.id != item.parent || owner->parent)
            return false;
    }
    return true;
}

bool valid_world_fragment_shape(std::size_t total, std::size_t start, std::size_t count,
                                std::uint8_t fields) {
    if (total == 0)
        return start == 0 && count == 0 && fields == 0;
    const auto capacity = fragment_capacity(fields);
    return (!(fields & dynamics_field) || (fields & vehicle_field)) &&
           !(fields & ~known_fields) && total <= max_world_entities && start < total &&
           start % capacity == 0 && count == std::min(total - start, capacity);
}
bool valid_join_ticket(std::string_view ticket) {
    return ticket.size() == join_ticket_size && std::ranges::all_of(ticket, [](char c) {
               return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
           });
}
bool valid_resource_event(const ResourceEvent &event) {
    return event.session != 0 && valid_resource_name(event.resource) &&
           valid_resource_name(event.topic) && valid_resource_event_value(event.value);
}

std::expected<Packet, std::string> decode(std::span<const std::uint8_t> bytes,
                                        bool allowCompressedWorld, std::uint64_t entityCapabilities) {
    if (bytes.size() < header_size || bytes.size() > max_packet_size)
        return std::unexpected("Packet length outside bounds");
    try {
        Reader reader{bytes};
        if (reader.integer(4) != 0x56494d50)
            return std::unexpected("Invalid VIMP magic");
        if (reader.integer(2) != version)
            return std::unexpected("Unsupported protocol version");
        const auto kind = static_cast<Type>(reader.integer(1));
        const auto flags = reader.integer(1);
        if (flags && (!allowCompressedWorld || kind != Type::WorldFragment ||
                      flags != compressed_world_flag))
            return std::unexpected("Reserved flags must be zero");
        if (reader.integer(4) != bytes.size() - header_size)
            return std::unexpected("Payload length mismatch");
        if (flags)
            return decode_compressed_world(bytes, entityCapabilities);
        Packet packet;
        switch (kind) {
        case Type::ClientHello: {
            const auto nonce = reader.integer(8);
            if (!nonce)
                return std::unexpected("Zero nonce");
            const auto requested = static_cast<std::uint32_t>(reader.integer(4));
            const auto required = static_cast<std::uint32_t>(reader.integer(4));
            if (!(required & heartbeat_capability) || (required & requested) != required ||
                !valid_capability_dependencies(requested))
                return std::unexpected("Invalid capability requirements");
            ClientHello hello{nonce, reader.text(32), requested, required};
            if (requested & join_ticket_capability) {
                hello.joinTicket = reader.text(join_ticket_size);
                if (!(required & join_ticket_capability) || !valid_join_ticket(hello.joinTicket))
                    return std::unexpected("Invalid join invitation");
            }
            packet = std::move(hello);
            break;
        }
        case Type::ServerWelcome: {
            const auto session = reader.integer(8);
            const auto nonce = reader.integer(8);
            const auto heartbeat = static_cast<std::uint32_t>(reader.integer(4));
            const auto timeout = static_cast<std::uint32_t>(reader.integer(4));
            const auto capabilities = static_cast<std::uint32_t>(reader.integer(4));
            if (!session || !nonce || heartbeat < 100 || heartbeat > 10000 ||
                timeout < heartbeat * 3 || timeout > 60000 ||
                !(capabilities & heartbeat_capability) ||
                ((capabilities & extension_capability) && !(capabilities & fragmented_world_capability)) ||
                (capabilities & ~supported_capabilities) ||
                !valid_capability_dependencies(capabilities))
                return std::unexpected("Invalid welcome parameters");
            ServerWelcome welcome{session, nonce, heartbeat, timeout, capabilities};
            if (capabilities & resume_session_capability) {
                welcome.resumeToken = reader.token();
                const auto hasPlayer = reader.integer(1);
                if (hasPlayer > 1)
                    return std::unexpected("Invalid restored player flag");
                if (hasPlayer) {
                    const ResumePlayerState state{reader.integer(8), reader.integer(8),
                                                  static_cast<std::uint8_t>(reader.integer(1)),
                                                  reader.point()};
                    if (!(capabilities & player_movement_capability) || !valid_vehicle_role(state) ||
                        (state.vehicle && !(capabilities & (vehicle_control_capability |
                                                           vehicle_seating_capability))) ||
                        (state.vehicle && state.seat != driver_seat &&
                         !(capabilities & vehicle_seating_capability)))
                        return std::unexpected("Invalid restored player state");
                    welcome.restoredPlayer = state;
                }
            }
            packet = welcome;
            break;
        }
        case Type::ClientDisconnect: {
            const auto session = reader.integer(8);
            const auto reason = static_cast<std::uint16_t>(reader.integer(2));
            if (!session || reason != 0)
                return std::unexpected("Invalid disconnect");
            packet = ClientDisconnect{session, reason};
            break;
        }
        case Type::Ping:
        case Type::Pong: {
            const auto session = reader.integer(8);
            const auto sequence = reader.integer(8);
            if (!session || !sequence)
                return std::unexpected("Zero session or sequence");
            if (kind == Type::Ping)
                packet = Ping{session, sequence};
            else {
                Pong pong{session, sequence};
                if (reader.offset < bytes.size()) {
                    const PongStamps clock{reader.integer(8), reader.integer(8)};
                    if (clock.receivedUs > clock.sentUs ||
                        clock.sentUs > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                        return std::unexpected("Invalid server clock stamps");
                    pong.clock = clock;
                }
                packet = pong;
            }
            break;
        }
        case Type::Error: {
            const auto code = reader.integer(2);
            if (code < 1 || code > static_cast<std::uint16_t>(ErrorCode::ResumePending))
                return std::unexpected("Unknown error code");
            packet = Error{static_cast<ErrorCode>(code), reader.text(128)};
            break;
        }
        case Type::PositionSnapshot: {
            const auto session = reader.integer(8);
            const auto sequence = reader.integer(8);
            const auto count = reader.integer(1);
            if (!session || !sequence || count > max_snapshot_entities ||
                bytes.size() - reader.offset != count * snapshot_entity_size)
                return std::unexpected("Invalid position snapshot header");
            PositionSnapshot snapshot{session, sequence, {}};
            snapshot.entities.reserve(static_cast<std::size_t>(count));
            std::uint64_t previousId = 0;
            for (std::uint64_t i = 0; i < count; ++i) {
                const auto id = reader.integer(8);
                if (id <= previousId)
                    return std::unexpected("Snapshot IDs must be nonzero and increasing");
                const auto point = reader.point();
                snapshot.entities.push_back({id, point.xMm, point.yMm, point.zMm});
                previousId = id;
            }
            packet = std::move(snapshot);
            break;
        }
        case Type::MoveInput: {
            const auto session = reader.integer(8);
            const auto sequence = reader.integer(8);
            const auto direction = reader.integer(1);
            if (!session || !sequence ||
                direction < static_cast<std::uint8_t>(MoveDirection::North) ||
                direction > static_cast<std::uint8_t>(MoveDirection::West))
                return std::unexpected("Invalid movement command");
            packet = MoveInput{session, sequence, static_cast<MoveDirection>(direction)};
            break;
        }
        case Type::PlayerAssigned:
        case Type::PlayerState: {
            const auto session = reader.integer(8);
            const auto idOrAcknowledged = reader.integer(8);
            if (!session || (kind == Type::PlayerAssigned && !idOrAcknowledged))
                return std::unexpected("Invalid player update");
            const auto position = reader.point();
            if (kind == Type::PlayerAssigned)
                packet = PlayerAssigned{session, idOrAcknowledged, position};
            else
                packet = PlayerState{session, idOrAcknowledged, position};
            break;
        }
        case Type::WorldCatalog: {
            const auto session = reader.integer(8);
            const auto count = reader.integer(1);
            if (!session || count > max_snapshot_entities ||
                bytes.size() - reader.offset != count * catalog_entity_size)
                return std::unexpected("Invalid world catalog header");
            WorldCatalog catalog{session, {}};
            catalog.entries.reserve(static_cast<std::size_t>(count));
            std::uint64_t previous = 0;
            for (std::uint64_t i = 0; i < count; ++i) {
                const auto id = reader.integer(8);
                const auto kind = reader.integer(1);
                if (id <= previous || kind < static_cast<std::uint8_t>(EntityKind::Object) ||
                    kind > static_cast<std::uint8_t>(EntityKind::Vehicle))
                    return std::unexpected("Invalid world catalog entry");
                catalog.entries.push_back({id, static_cast<EntityKind>(kind)});
                previous = id;
            }
            packet = std::move(catalog);
            break;
        }
        case Type::WorldFragment: {
            const auto session = reader.integer(8);
            const auto sequence = reader.integer(8);
            const auto rawTotal = reader.integer(1);
            const auto total = static_cast<std::uint8_t>(rawTotal & 0x7f);
            const auto start = static_cast<std::uint8_t>(reader.integer(1));
            const auto layout = reader.integer(1);
            // A pose-only fragment fits at most eight entries. Counts 9..15 encode
            // a dynamics fragment of 1..7 entries without changing older layouts.
            const bool dynamics = (layout & vehicle_field) && (layout & 0x0f) > 8;
            const auto fields = static_cast<std::uint8_t>(
                (layout & (dynamics ? 0xf8 : 0xf0)) | ((rawTotal & attached_total) ? attachment_field : 0));
            const auto count = static_cast<std::uint8_t>(layout & (dynamics ? 0x07 : 0x0f));
            if (!session || !sequence || !valid_world_fragment_shape(total, start, count, fields) ||
                bytes.size() - reader.offset != count * (world_entity_size + field_bytes(fields)))
                return std::unexpected("Invalid world fragment header");
            WorldFragment fragment{session, sequence, total, start, {}, fields};
            fragment.entities.reserve(count);
            std::uint64_t previous = 0;
            for (std::size_t index = 0; index < count; ++index) {
                const auto id = reader.integer(8);
                const auto point = reader.point();
                const auto [type, state] = read_tag(reader.integer(1), entityCapabilities);
                if (id <= previous)
                    return std::unexpected("Invalid world fragment entity");
                WorldEntity entity{{id, point.xMm, point.yMm, point.zMm}, type, state};
                read_fields(reader, fields, entityCapabilities, entity);
                fragment.entities.push_back(entity);
                previous = id;
            }
            packet = std::move(fragment);
            break;
        }
        case Type::WorldDelta:
            packet = read_world_delta(reader, entityCapabilities);
            break;
        case Type::Extensions: {
            const Extensions extensions{reader.integer(8), static_cast<std::uint32_t>(reader.integer(4))};
            if (!extensions.session)
                return std::unexpected("Missing extension session");
            packet = extensions;
            break;
        }
        case Type::WorldEvent: {
            WorldEvent event{reader.integer(8), reader.integer(8), reader.text(32), read_event_value(reader)};
            if (!event.session || !valid_resource_name(event.topic) || !valid_resource_event_value(event.value))
                return std::unexpected("Invalid world event");
            packet = std::move(event);
            break;
        }
        case Type::ResourceEvent: {
            ResourceEvent event{reader.integer(8), reader.text(32), reader.text(32),
                                read_event_value(reader)};
            if (!valid_resource_event(event))
                return std::unexpected("Invalid resource event");
            packet = std::move(event);
            break;
        }
        case Type::VehicleAction: {
            const VehicleAction action{reader.integer(8), reader.integer(8),
                                       static_cast<VehicleActionKind>(reader.integer(1)),
                                       reader.integer(8)};
            if (!action.session || !action.request ||
                action.action < VehicleActionKind::EnterDriver || action.action > VehicleActionKind::Exit ||
                (action.action == VehicleActionKind::Exit && action.vehicle))
                return std::unexpected("Invalid vehicle action");
            packet = action;
            break;
        }
        case Type::VehicleActionResult: {
            const VehicleActionResult result{
                reader.integer(8), reader.integer(8),
                static_cast<VehicleActionStatus>(reader.integer(1)), reader.integer(8),
                reader.integer(8), reader.integer(8), static_cast<std::uint8_t>(reader.integer(1)),
                reader.point()};
            if (!result.session || !result.request ||
                result.status > VehicleActionStatus::Occupied || !valid_vehicle_role(result))
                return std::unexpected("Invalid vehicle action result");
            packet = result;
            break;
        }
        case Type::PropRequest:
        case Type::PropInteraction: {
            const auto session = reader.integer(8);
            const auto actor = kind == Type::PropInteraction ? reader.integer(8) : 0;
            const auto target = reader.integer(8);
            const auto open = reader.integer(1);
            if (!session || !target || open > 1 || actor == target ||
                (kind == Type::PropInteraction && !actor))
                return std::unexpected("Invalid prop interaction");
            if (actor)
                packet = PropInteraction{session, actor, target, open != 0};
            else
                packet = PropRequest{session, target, open != 0};
            break;
        }
        case Type::WeatherUpdate: {
            const WeatherUpdate update{reader.integer(8), reader.integer(8),
                {static_cast<WeatherKind>(reader.integer(1)), static_cast<std::uint8_t>(reader.integer(1))}};
            if (!update.session || !update.revision || !valid_weather(update.value))
                return std::unexpected("Invalid weather update");
            packet = update;
            break;
        }
        case Type::WorldClock: {
            const WorldClock clock{reader.integer(8), reader.integer(8), reader.integer(8),
                                   static_cast<std::uint32_t>(reader.integer(4)),
                                   static_cast<std::uint8_t>(reader.integer(1))};
            if (!clock.session || !clock.revision || clock.dayMs >= day_ms || clock.rate > 60 ||
                clock.serverUs > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                return std::unexpected("Invalid world clock");
            packet = clock;
            break;
        }
        case Type::EnvironmentUpdate: {
            const EnvironmentUpdate update{
                reader.integer(8), reader.integer(8),
                {static_cast<std::uint16_t>(reader.integer(2)), static_cast<std::uint16_t>(reader.integer(2)),
                 static_cast<std::uint16_t>(reader.integer(2))}};
            if (!update.session || !update.revision || !valid_environment(update.value))
                return std::unexpected("Invalid environment update");
            packet = update;
            break;
        }
        case Type::ActionRequest: {
            const ActionRequest request{reader.integer(8), static_cast<ActionKind>(reader.integer(1))};
            if (!request.session || !valid_action(request.action))
                return std::unexpected("Invalid action request");
            packet = request;
            break;
        }
        case Type::ActorAction: {
            const ActorAction action{reader.integer(8), reader.integer(8), reader.integer(8),
                                     static_cast<ActionKind>(reader.integer(1))};
            if (!action.session || !action.sequence || !action.actor || !valid_action(action.action))
                return std::unexpected("Invalid actor action");
            packet = action;
            break;
        }
        case Type::ClientResume: {
            const ClientResume resume{reader.integer(8), reader.integer(8), reader.token()};
            if (!resume.session || !resume.nonce)
                return std::unexpected("Invalid resume identifiers");
            packet = resume;
            break;
        }
        default:
            return std::unexpected("Unknown message type");
        }
        if (reader.offset != bytes.size())
            return std::unexpected("Trailing payload bytes");
        return packet;
    } catch (const std::invalid_argument &error) {
        return std::unexpected(error.what());
    }
}
std::vector<std::uint8_t> encode(const Packet &packet) {
    Writer payload;
    // Reserve the header and most control packets in a single buffer.
    payload.bytes.reserve(64);
    payload.integer(0x56494d50, 4);
    payload.integer(version, 2);
    payload.integer(static_cast<std::uint8_t>(type(packet)), 1);
    payload.integer(0, 1);
    payload.integer(0, 4);
    std::visit(
        [&payload](const auto &value) {
            using T = std::decay_t<decltype(value)>;
            if constexpr (std::is_same_v<T, ClientHello>) {
                if (value.name.size() > 32)
                    throw std::invalid_argument("Name too long");
                payload.integer(value.nonce, 8);
                payload.integer(value.requestedCapabilities, 4);
                payload.integer(value.requiredCapabilities, 4);
                payload.text(value.name);
                if (!value.joinTicket.empty()) {
                    if (!valid_join_ticket(value.joinTicket))
                        throw std::invalid_argument("Invalid join invitation");
                    payload.text(value.joinTicket);
                }
            } else if constexpr (std::is_same_v<T, ServerWelcome>) {
                payload.integer(value.session, 8);
                payload.integer(value.nonce, 8);
                payload.integer(value.heartbeatMs, 4);
                payload.integer(value.timeoutMs, 4);
                payload.integer(value.capabilities, 4);
                if (value.resumeToken.has_value() != ((value.capabilities & resume_session_capability) != 0) ||
                    (value.restoredPlayer && !value.resumeToken))
                    throw std::invalid_argument("Invalid resume capability payload");
                if (value.resumeToken) {
                    payload.bytes.insert(payload.bytes.end(), value.resumeToken->begin(),
                                         value.resumeToken->end());
                    payload.integer(value.restoredPlayer.has_value(), 1);
                    if (const auto &state = value.restoredPlayer) {
                        payload.integer(state->entity, 8);
                        payload.integer(state->vehicle, 8);
                        payload.integer(state->seat, 1);
                        payload.point(state->position);
                    }
                }
            } else if constexpr (std::is_same_v<T, ClientDisconnect>) {
                payload.integer(value.session, 8);
                payload.integer(value.reason, 2);
            } else if constexpr (std::is_same_v<T, Ping> || std::is_same_v<T, Pong>) {
                payload.integer(value.session, 8);
                payload.integer(value.sequence, 8);
                if constexpr (std::is_same_v<T, Pong>) {
                    if (value.clock) {
                        payload.integer(value.clock->receivedUs, 8);
                        payload.integer(value.clock->sentUs, 8);
                    }
                }
            } else if constexpr (std::is_same_v<T, Error>) {
                if (value.message.size() > 128)
                    throw std::invalid_argument("Error text too long");
                payload.integer(static_cast<std::uint16_t>(value.code), 2);
                payload.text(value.message);
            } else if constexpr (std::is_same_v<T, PositionSnapshot>) {
                if (value.entities.size() > max_snapshot_entities)
                    throw std::invalid_argument("Too many snapshot entities");
                payload.integer(value.session, 8);
                payload.integer(value.sequence, 8);
                payload.integer(value.entities.size(), 1);
                for (const auto &entity : value.entities) {
                    payload.integer(entity.id, 8);
                    payload.point({entity.xMm, entity.yMm, entity.zMm});
                }
            } else if constexpr (std::is_same_v<T, MoveInput>) {
                payload.integer(value.session, 8);
                payload.integer(value.sequence, 8);
                payload.integer(static_cast<std::uint8_t>(value.direction), 1);
            } else if constexpr (std::is_same_v<T, PlayerAssigned>) {
                payload.integer(value.session, 8);
                payload.integer(value.entity, 8);
                payload.point(value.position);
            } else if constexpr (std::is_same_v<T, PlayerState>) {
                payload.integer(value.session, 8);
                payload.integer(value.acknowledged, 8);
                payload.point(value.position);
            } else if constexpr (std::is_same_v<T, WorldCatalog>) {
                if (value.entries.size() > max_snapshot_entities)
                    throw std::invalid_argument("Too many world catalog entries");
                payload.integer(value.session, 8);
                payload.integer(value.entries.size(), 1);
                for (const auto &entry : value.entries) {
                    payload.integer(entry.id, 8);
                    if (entry.state != EntityState::Idle || fields_for(entry))
                        throw std::invalid_argument("Legacy catalog cannot carry state");
                    payload.integer(static_cast<std::uint8_t>(entry.kind), 1);
                }
            } else if constexpr (std::is_same_v<T, WorldFragment>) {
                if (!valid_world_fragment_shape(value.total, value.start, value.entities.size(), value.fields))
                    throw std::invalid_argument("Invalid world fragment sizes");
                payload.integer(value.session, 8);
                payload.integer(value.sequence, 8);
                payload.integer(value.total | ((value.fields & attachment_field) ? attached_total : 0), 1);
                payload.integer(value.start, 1);
                payload.integer(value.entities.size() | (value.fields & ~attachment_field), 1);
                for (const auto &entry : value.entities) {
                    const auto &entity = entry.position;
                    payload.integer(entity.id, 8);
                    payload.point({entity.xMm, entity.yMm, entity.zMm});
                    payload.integer(entity_tag(entry.kind, entry.state), 1);
                    write_fields(payload, value.fields, entry);
                }
            } else if constexpr (std::is_same_v<T, Extensions>) {
                payload.integer(value.session, 8);
                payload.integer(value.mask, 4);
            } else if constexpr (std::is_same_v<T, WorldEvent>) {
                if (!valid_resource_name(value.topic) || !valid_resource_event_value(value.value))
                    throw std::invalid_argument("Invalid world event");
                payload.integer(value.session, 8);
                payload.integer(value.source, 8);
                payload.text(value.topic);
                write_event_value(payload, value.value);
            } else if constexpr (std::is_same_v<T, ResourceEvent>) {
                if (!valid_resource_event(value))
                    throw std::invalid_argument("Invalid resource event");
                payload.integer(value.session, 8);
                payload.text(value.resource);
                payload.text(value.topic);
                write_event_value(payload, value.value);
            } else if constexpr (std::is_same_v<T, VehicleAction>) {
                payload.integer(value.session, 8);
                payload.integer(value.request, 8);
                payload.integer(static_cast<std::uint8_t>(value.action), 1);
                payload.integer(value.vehicle, 8);
            } else if constexpr (std::is_same_v<T, VehicleActionResult>) {
                payload.integer(value.session, 8);
                payload.integer(value.request, 8);
                payload.integer(static_cast<std::uint8_t>(value.status), 1);
                payload.integer(value.acknowledged, 8);
                payload.integer(value.entity, 8);
                payload.integer(value.vehicle, 8);
                payload.integer(value.seat, 1);
                payload.point(value.position);
            } else if constexpr (std::is_same_v<T, ClientResume>) {
                payload.integer(value.session, 8);
                payload.integer(value.nonce, 8);
                payload.bytes.insert(payload.bytes.end(), value.token.begin(), value.token.end());
            } else if constexpr (std::is_same_v<T, WorldDelta>) {
                write_world_delta(payload, value);
            } else if constexpr (std::is_same_v<T, EnvironmentUpdate>) {
                payload.integer(value.session, 8);
                payload.integer(value.revision, 8);
                payload.integer(value.value.visibilityMeters, 2);
                payload.integer(value.value.windCmPerSecond, 2);
                payload.integer(value.value.windDegrees, 2);
            } else if constexpr (std::is_same_v<T, WorldClock>) {
                payload.integer(value.session, 8);
                payload.integer(value.revision, 8);
                payload.integer(value.serverUs, 8);
                payload.integer(value.dayMs, 4);
                payload.integer(value.rate, 1);
            } else if constexpr (std::is_same_v<T, WeatherUpdate>) {
                payload.integer(value.session, 8);
                payload.integer(value.revision, 8);
                payload.integer(static_cast<std::uint8_t>(value.value.kind), 1);
                payload.integer(value.value.intensity, 1);
            } else if constexpr (std::is_same_v<T, PropRequest> || std::is_same_v<T, PropInteraction>) {
                payload.integer(value.session, 8);
                if constexpr (std::is_same_v<T, PropInteraction>)
                    payload.integer(value.actor, 8);
                payload.integer(value.target, 8);
                payload.integer(value.open ? 1U : 0U, 1);
            } else if constexpr (std::is_same_v<T, ActionRequest> || std::is_same_v<T, ActorAction>) {
                payload.integer(value.session, 8);
                if constexpr (std::is_same_v<T, ActorAction>) {
                    payload.integer(value.sequence, 8);
                    payload.integer(value.actor, 8);
                }
                payload.integer(static_cast<std::uint8_t>(value.action), 1);
            }
        },
        packet);
    auto bytes = std::span(payload.bytes);
    overwrite_integer(bytes.subspan(header_size - 4, 4), bytes.size() - header_size);
    const auto validation = decode(bytes, false, view_capabilities(supported_capabilities, supported_extensions));
    if (!validation)
        throw std::invalid_argument(validation.error());
    return std::move(payload.bytes);
}

PreparedWorldFragment::PreparedWorldFragment(WorldFragment fragment) {
    fragment.session = 1;
    bytes_ = encode(Packet{std::move(fragment)});
}

std::span<const std::uint8_t> PreparedWorldFragment::for_session(std::uint64_t session,
                                                               bool allowCompression) {
    if (session == 0 || bytes_.empty())
        throw std::invalid_argument("Expected a prepared world fragment and a nonzero session");
    if (allowCompression && !compressed_)
        compressed_ = compress_world(bytes_);
    auto &wire = allowCompression && !compressed_->empty() ? *compressed_ : bytes_;
    // The payload starts with the recipient's big-endian session ID.
    overwrite_integer(std::span(wire).subspan(header_size, sizeof(session)), session);
    return wire;
}
} // namespace vimp::protocol
// ROCLIC
