// ROCLIC
#pragma once
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <optional>
#include <span>
#include <string>

namespace vimp {
struct PlayerSession {
    std::uint64_t id;
    std::string name;
    std::optional<double> pingMs{};
    // Server-local identity from a verified account ticket. Zero means unbound.
    std::uint32_t accountId = 0;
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
    std::function<std::uint64_t(std::uint64_t)> owner{};
};
} // namespace vimp
// ROCLIC
