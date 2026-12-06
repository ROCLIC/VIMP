// ROCLIC
#pragma once
#include "engine/entities/kind.hpp"
#include <cstdint>

namespace vimp {
using EntityId = std::uint64_t;

struct Position {
    double x = 0, y = 0, z = 0;
    bool operator==(const Position &) const = default;
};
// ROCLIC

struct Entity {
    EntityId id;
    Position position;
    EntityKind kind = EntityKind::Unknown;
};
} // namespace vimp
// ROCLIC
