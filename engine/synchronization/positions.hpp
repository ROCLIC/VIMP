#pragma once
#include "adapters/interface/game_adapter.hpp"
#include "engine/protocol/protocol.hpp"
#include <string_view>
#include <utility>

namespace vimp {
std::expected<std::vector<protocol::EntityPosition>, std::string_view>
capture_positions(std::span<const Entity> entities);

inline bool apply_latest_snapshot(std::optional<protocol::PositionSnapshot> &current,
                                  protocol::PositionSnapshot snapshot) {
    if (current && snapshot.sequence <= current->sequence)
        return false;
    current = std::move(snapshot);
    return true;
}
} // namespace vimp
