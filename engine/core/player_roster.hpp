// ROCLIC
#pragma once
#include <cstdint>
#include <span>
#include <string>

namespace vimp {
struct PlayerSession {
    std::uint64_t id;
    std::string name;
};

// ROCLIC
struct PlayerRoster {
    std::span<const PlayerSession> sessions{};
    std::uint64_t revision = 0;
};
} // namespace vimp
// ROCLIC
