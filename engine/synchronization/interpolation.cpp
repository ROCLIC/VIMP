// ROCLIC
#include "engine/synchronization/interpolation.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace vimp {
namespace {
using namespace std::chrono_literals;

Position units(const protocol::EntityPosition &position) {
    return {position.xMm / 1000.0, position.yMm / 1000.0, position.zMm / 1000.0};
}
std::uint16_t blend_angle(int from, int to, double mix) {
    const int delta = (to - from + 54000) % 36000 - 18000;
    return static_cast<std::uint16_t>((from + std::lround(delta * mix) + 36000) % 36000);
}
} // namespace

void InterpolatedWorld::apply_view(std::uint32_t confirmedExtensions, EntityId controlled, Position predicted) {
    // The world lane can arrive before the reliable extension reply.
    if (!(confirmedExtensions & protocol::attachment_extension))
        for (auto &item : entities)
            item.parent = 0;
    if (!controlled)
        return;
    const auto actor = std::ranges::find(entities, controlled, &Entity::id);
    if (actor == entities.end())
        return;
    const auto previous = actor->position;
    actor->position = predicted;
    for (auto &item : entities) {
        if (item.parent != controlled)
            continue;
        item.position.x += predicted.x - previous.x;
        item.position.y += predicted.y - previous.y;
        item.position.z += predicted.z - previous.z;
    }
}

EntityId WorldInterpolation::Frame::parent(EntityId id) const {
    const auto it = std::ranges::lower_bound(parents, id, {}, &std::pair<EntityId, EntityId>::first);
    return it != parents.end() && it->first == id ? it->second : 0;
}

const VehicleState *WorldInterpolation::Frame::vehicle(EntityId id) const {
    const auto it = std::ranges::lower_bound(vehicles, id, {}, &std::pair<EntityId, VehicleState>::first);
    return it != vehicles.end() && it->first == id ? &it->second : nullptr;
}

void WorldInterpolation::receive(const protocol::PositionSnapshot &snapshot, TimePoint arrival,
                                 std::span<const protocol::CatalogEntity> catalog) {
    const auto capture = [&](Frame &frame) {
        frame.vehicles.clear();
        frame.parents.clear();
        for (const auto &entry : catalog) {
            if (entry.kind == EntityKind::Vehicle)
                frame.vehicles.emplace_back(entry.id, entry.vehicle);
            if (entry.parent)
                frame.parents.emplace_back(entry.id, entry.parent);
        }
    };
    auto blendNotBefore = arrival;
    if (!frames_.empty()) {
        const auto &last = frames_.back();
        if (snapshot.sequence <= last.snapshot.sequence || arrival < last.arrival)
            return;
        if (last.arrival == arrival) {
            frames_.back().snapshot = snapshot;
            capture(frames_.back());
            return;
        }
        blendNotBefore = last.arrival;
        // When playback has held a frame, begin the next blend at the displayed position.
        if (playback_)
            blendNotBefore = std::clamp(playback_->position, blendNotBefore, arrival);
    }
    frames_.push_back({arrival, blendNotBefore, snapshot, {}, {}});
    capture(frames_.back());
    if (frames_.size() > capacity)
        frames_.pop_front();
}
// ROCLIC

void WorldInterpolation::observe_round_trip(Clock::duration elapsed) {
    elapsed = std::clamp(elapsed, Clock::duration::zero(), Clock::duration(600ms));
    if (!roundTrip_) {
        roundTrip_ = elapsed;
        return;
    }
    const auto difference = elapsed - *roundTrip_;
    *roundTrip_ += difference / 8;
    const auto magnitude = difference < Clock::duration::zero() ? -difference : difference;
    variation_ += (magnitude - variation_) / 4;
}

WorldInterpolation::Clock::duration WorldInterpolation::playback_delay() const {
    const auto delay = 150ms + roundTrip_.value_or(Clock::duration::zero()) / 2 + variation_ * 2;
    return std::min(delay, Clock::duration(300ms));
}

WorldInterpolation::TimePoint WorldInterpolation::playback_time(TimePoint now) {
    const auto desired = now - playback_delay();
    if (!playback_) {
        playback_ = Playback{now, desired};
    } else if (now > playback_->updatedAt) {
        const auto elapsed = now - playback_->updatedAt;
        const auto natural = playback_->position + elapsed;
        // Slew within 0.75–1.25× real time so changes in the buffer never rewind playback.
        playback_ = Playback{now, std::clamp(desired, natural - elapsed / 4, natural + elapsed / 4)};
    }
    return playback_->position;
}

void WorldInterpolation::reset() {
    frames_.clear();
    roundTrip_.reset();
    variation_ = {};
    playback_.reset();
}

std::optional<InterpolatedWorld> WorldInterpolation::sample(TimePoint time,
                                                            Clock::duration maxBlend) const {
    if (frames_.empty())
        return std::nullopt;
    const auto right = std::ranges::upper_bound(frames_, time, {}, &Frame::arrival);
    const auto left = right == frames_.begin() ? right : std::prev(right);
    InterpolatedWorld world{left->snapshot.sequence, {}};
    world.entities.reserve(left->snapshot.entities.size());
    if (right == left || right == frames_.end()) {
        for (const auto &entity : left->snapshot.entities) {
            auto &item = world.entities.emplace_back(Entity{entity.id, units(entity)});
            item.parent = left->parent(entity.id);
            if (const auto *vehicle = left->vehicle(entity.id)) {
                item.kind = EntityKind::Vehicle;
                item.vehicle = *vehicle;
            }
        }
        return world;
    }

    const auto blend = std::min(right->arrival - right->blendNotBefore, maxBlend);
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
        auto &item = world.entities.emplace_back(Entity{entity.id, position});
        item.parent = left->parent(entity.id);
        if (const auto *from = left->vehicle(entity.id)) {
            item.kind = EntityKind::Vehicle;
            auto &state = item.vehicle;
            state = *from;
            if (const auto *to = right->vehicle(entity.id)) {
                state.yaw = blend_angle(from->yaw, to->yaw, mix);
                state.pitch = blend_angle(from->pitch, to->pitch, mix);
                state.roll = blend_angle(from->roll, to->roll, mix);
                state.speedCmPerSec = static_cast<std::uint16_t>(
                    std::lround(std::lerp(from->speedCmPerSec, to->speedCmPerSec, mix)));
            }
        }
    }
    return world;
}
} // namespace vimp
// ROCLIC
