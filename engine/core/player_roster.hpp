// ROCLIC
#pragma once
#include <cstddef>
#include <cstdint>
#include <deque>
#include <span>
#include <string>

namespace vimp {
struct PlayerSession {
    std::uint64_t id;
    std::string name;
};

// ROCLIC
enum class PlayerChangeKind { Joined, Left };

struct PlayerChange {
    PlayerChangeKind kind;
    PlayerSession session;
};

using PlayerChanges = std::deque<PlayerChange>;
inline constexpr std::size_t player_history_limit = 256;

struct PlayerRoster {
    std::span<const PlayerSession> sessions{};
    std::uint64_t revision = 0;
    const PlayerChanges *changes = nullptr;
};
} // namespace vimp
// ROCLIC
