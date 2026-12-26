// ROCLIC
#pragma once
#include "engine/entities/kind.hpp"
#include <cstddef>
#include <cstdint>

namespace vimp {
using EntityId = std::uint64_t;
inline constexpr std::size_t max_simulated_entities = 1024;

struct Position {
    double x = 0, y = 0, z = 0;
    bool operator==(const Position &) const = default;
};
// ROCLIC

struct Entity {
    EntityId id;
    Position position;
    EntityKind kind = EntityKind::Unknown;
    EntityState state = EntityState::Idle;
    Animation animation{};
    ActorStatus status{};
    VehicleState vehicle{};
    EntityId parent = 0;
};
} // namespace vimp
// ROCLIC
