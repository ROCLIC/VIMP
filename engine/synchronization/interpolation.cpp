// ROCLIC
#include "engine/synchronization/interpolation.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace vimp {
namespace {
Position units(const protocol::EntityPosition &position) {
    return {position.xMm / 1000.0, position.yMm / 1000.0, position.zMm / 1000.0};
}
} // namespace

void WorldInterpolation::receive(const protocol::PositionSnapshot &snapshot, TimePoint arrival) {
    if (!frames_.empty()) {
        const auto &last = frames_.back();
        if (snapshot.sequence <= last.snapshot.sequence || arrival < last.arrival)
            return;
        if (last.arrival == arrival) {
            frames_.back().snapshot = snapshot;
            return;
        }
    }
    frames_.push_back({arrival, snapshot});
    if (frames_.size() > capacity)
        frames_.pop_front();
}
// ROCLIC

std::optional<InterpolatedWorld> WorldInterpolation::sample(TimePoint time,
                                                            Clock::duration maxBlend) const {
    if (frames_.empty())
        return std::nullopt;
    const auto right = std::ranges::upper_bound(frames_, time, {}, &Frame::arrival);
    const auto left = right == frames_.begin() ? right : std::prev(right);
    InterpolatedWorld world{left->snapshot.sequence, {}};
    world.entities.reserve(left->snapshot.entities.size());
    if (right == left || right == frames_.end()) {
        for (const auto &entity : left->snapshot.entities)
            world.entities.push_back({entity.id, units(entity)});
        return world;
    }

    const auto blend = std::min(right->arrival - left->arrival, maxBlend);
    const auto start = right->arrival - std::max(blend, Clock::duration::zero());
    const double mix = time <= start ? 0.0
                                     : std::chrono::duration<double>(time - start) /
                                           std::chrono::duration<double>(blend);
    const auto &nextEntities = right->snapshot.entities;
    auto next = nextEntities.begin();
    for (const auto &entity : left->snapshot.entities) {
        auto position = units(entity);
        while (next != nextEntities.end() && next->id < entity.id)
            ++next;
        if (next != nextEntities.end() && next->id == entity.id) {
            const auto target = units(*next);
            position = {std::lerp(position.x, target.x, mix), std::lerp(position.y, target.y, mix),
                        std::lerp(position.z, target.z, mix)};
        }
        world.entities.push_back({entity.id, position});
    }
    return world;
}
} // namespace vimp
// ROCLIC
