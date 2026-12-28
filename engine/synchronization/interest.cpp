// ROCLIC
#include "engine/synchronization/interest.hpp"
#include "engine/core/config.hpp"
#include <algorithm>
#include <stdexcept>
#include <tuple>

namespace vimp {
namespace {
auto entity_id(const protocol::WorldEntity &entity) { return entity.position.id; }
} // namespace

WorldInterest::WorldInterest(std::uint32_t radius) : radiusMm_(std::int64_t{radius} * 1000) {
    if (radius == 0 || radius > max_interest_radius)
        throw std::invalid_argument("Interest radius must be 1..5000 world units");
}

std::int64_t WorldInterest::cell(std::int64_t coordinate) const {
    return coordinate / radiusMm_ - (coordinate % radiusMm_ < 0 ? 1 : 0);
}

void WorldInterest::rebuild(std::span<const protocol::WorldEntity> world) {
    cells_.clear();
    indexedSize_ = 0;
    for (std::size_t i = 0; i < world.size(); ++i) {
        const auto &position = world[i].position;
        cells_[{cell(position.xMm), cell(position.yMm)}].push_back(i);
    }
    indexedSize_ = world.size();
}

// ROCLIC
std::vector<protocol::WorldEntity>
WorldInterest::select(std::span<const protocol::WorldEntity> world, MotionPoint center,
                      EntityId owned, std::span<const protocol::WorldEntity> previous,
                      std::size_t limit, EntityId occupiedVehicle) const {
    if (indexedSize_ != world.size())
        throw std::invalid_argument("Rebuild spatial index after changing the entity count");
    if (!limit)
        return {};
    const auto retention = radiusMm_ + radiusMm_ / 8;
    const auto centerX = std::int64_t{center.xMm};
    const auto centerY = std::int64_t{center.yMm};
    // Keep a stable ID order on the wire, while ranking non-owned entities by distance.
    struct Candidate {
        std::int64_t distance;
        const protocol::WorldEntity *entity;
    };
    std::vector<Candidate> candidates;
    candidates.reserve(std::min({previous.size(), world.size(), limit}));
    const auto add = [&](const protocol::WorldEntity &entity) {
        if (entity.position.id == owned || entity.position.id == occupiedVehicle)
            return;
        const auto dx = std::int64_t{entity.position.xMm} - centerX;
        const auto dy = std::int64_t{entity.position.yMm} - centerY;
        if (dx < -retention || dx > retention || dy < -retention || dy > retention)
            return;
        const auto distance = dx * dx + dy * dy;
        // Only the thin retention ring depends on the previous view.
        if (distance <= radiusMm_ * radiusMm_ ||
            (distance <= retention * retention &&
             std::ranges::binary_search(previous, entity.position.id, {}, entity_id)))
            candidates.push_back({distance, &entity});
    };
    const auto lastX = cell(centerX + retention), lastY = cell(centerY + retention);
    for (auto x = cell(centerX - retention); x <= lastX; ++x) {
        for (auto y = cell(centerY - retention); y <= lastY; ++y) {
            if (const auto entries = cells_.find({x, y}); entries != cells_.end())
                for (const auto index : entries->second)
                    add(world[index]);
        }
    }

    std::vector<protocol::WorldEntity> visible;
    visible.reserve(std::min(limit, candidates.size() + (owned != 0) + (occupiedVehicle != 0)));
    const auto pin = [&](EntityId id) {
        if (!id || visible.size() == limit)
            return;
        const auto entity = std::ranges::lower_bound(world, id, {}, entity_id);
        if (entity != world.end() && entity->position.id == id)
            visible.push_back(*entity);
    };
    pin(owned);
    if (occupiedVehicle != owned)
        pin(occupiedVehicle);
    const auto count = std::min(limit - visible.size(), candidates.size());
    const auto nearestEnd = candidates.begin() + static_cast<std::ptrdiff_t>(count);
    // Only membership matters here. The final sort establishes wire order.
    if (count && nearestEnd != candidates.end())
        std::nth_element(candidates.begin(), nearestEnd, candidates.end(),
                         [](const Candidate &a, const Candidate &b) {
                             return std::tie(a.distance, a.entity->position.id) <
                                    std::tie(b.distance, b.entity->position.id);
                         });
    for (auto it = candidates.begin(); it != nearestEnd; ++it)
        visible.push_back(*it->entity);
    std::ranges::sort(visible, {}, entity_id);
    return visible;
}
} // namespace vimp
// ROCLIC
