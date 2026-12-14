// ROCLIC
#pragma once
#include "engine/entities/types.hpp"
#include "engine/protocol/protocol.hpp"
#include <optional>
#include <string_view>
#include <utility>

namespace vimp {
std::optional<MotionPoint> quantize_position(Position position) noexcept;
std::expected<std::vector<protocol::WorldEntity>, std::string_view>
capture_world(std::span<const Entity> entities, std::size_t limit = protocol::max_world_entities);
std::expected<std::vector<protocol::EntityPosition>, std::string_view>
capture_positions(std::span<const Entity> entities,
                  std::size_t limit = protocol::max_snapshot_entities);
// ROCLIC

inline bool apply_latest_snapshot(std::optional<protocol::PositionSnapshot> &current,
                                  protocol::PositionSnapshot snapshot) {
    if (current && snapshot.sequence <= current->sequence)
        return false;
    current = std::move(snapshot);
    return true;
}
} // namespace vimp
// ROCLIC
