// ROCLIC
#include "engine/synchronization/positions.hpp"
#include <algorithm>
#include <cmath>
// ROCLIC

namespace vimp {
std::expected<std::vector<protocol::WorldEntity>, std::string_view>
capture_world(std::span<const Entity> entities, std::size_t limit) {
    if (entities.size() > std::min(limit, protocol::max_world_entities))
        return std::unexpected("World exceeds snapshot entity limit");
    std::vector<protocol::WorldEntity> world;
    world.reserve(entities.size());
    constexpr double coordinateLimit = protocol::max_position_mm / 1000.0;
    const auto valid = [](double value) {
        return std::isfinite(value) && std::abs(value) <= coordinateLimit;
    };
    const auto quantize = [](double value) {
        return static_cast<std::int32_t>(std::lround(value * 1000.0));
    };
    for (const auto &entity : entities) {
        const auto &position = entity.position;
        if (!entity.id || !valid(position.x) || !valid(position.y) || !valid(position.z))
            return std::unexpected("World contains an invalid entity or position");
        const auto kind = entity.kind <= EntityKind::Vehicle ? entity.kind : EntityKind::Unknown;
        world.push_back(
            {{entity.id, quantize(position.x), quantize(position.y), quantize(position.z)}, kind});
    }
    const auto id = [](const protocol::WorldEntity &entity) { return entity.position.id; };
    std::ranges::sort(world, {}, id);
    if (std::ranges::adjacent_find(world, {}, id) != world.end())
        return std::unexpected("World contains duplicate entity IDs");
    return world;
}

std::expected<std::vector<protocol::EntityPosition>, std::string_view>
capture_positions(std::span<const Entity> entities, std::size_t limit) {
    const auto world = capture_world(entities, limit);
    if (!world)
        return std::unexpected(world.error());
    std::vector<protocol::EntityPosition> positions;
    positions.reserve(world->size());
    for (const auto &entity : *world)
        positions.push_back(entity.position);
    return positions;
}
} // namespace vimp
// ROCLIC
