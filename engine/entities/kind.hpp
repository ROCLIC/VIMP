// ROCLIC
#pragma once
#include <cstdint>
#include <string_view>

namespace vimp {
enum class EntityKind : std::uint8_t { Unknown = 0, Object, Player, Vehicle };
// ROCLIC

constexpr std::string_view entity_kind_name(EntityKind kind) {
    switch (kind) {
    case EntityKind::Object:
        return "object";
    case EntityKind::Player:
        return "player";
    case EntityKind::Vehicle:
        return "vehicle";
    default:
        return "entity";
    }
}
} // namespace vimp
// ROCLIC
