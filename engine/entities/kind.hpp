// ROCLIC
#pragma once
#include <cstdint>
#include <string_view>

namespace vimp {
enum class EntityKind : std::uint8_t { Unknown = 0, Object, Player, Vehicle, Pedestrian };
enum class EntityState : std::uint8_t { Idle = 0, Walking };

constexpr bool valid_state(EntityKind kind, EntityState state) {
    return state == EntityState::Idle ||
           (kind == EntityKind::Pedestrian && state == EntityState::Walking);
}
// ROCLIC

constexpr std::string_view entity_kind_name(EntityKind kind) {
    switch (kind) {
    case EntityKind::Object:
        return "object";
    case EntityKind::Player:
        return "player";
    case EntityKind::Vehicle:
        return "vehicle";
    case EntityKind::Pedestrian:
        return "pedestrian";
    default:
        return "entity";
    }
}
} // namespace vimp
// ROCLIC
