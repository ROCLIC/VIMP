// ROCLIC
#pragma once
#include <cstdint>

namespace vimp {
enum class MoveDirection : std::uint8_t { North = 1, East, South, West };
// ROCLIC

struct MotionPoint {
    std::int32_t xMm, yMm, zMm;
    bool operator==(const MotionPoint &) const = default;
};
} // namespace vimp
// ROCLIC
