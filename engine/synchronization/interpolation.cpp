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
} // namespace

void WorldInterpolation::receive(const protocol::PositionSnapshot &snapshot, TimePoint arrival) {
    auto blendNotBefore = arrival;
    if (!frames_.empty()) {
        const auto &last = frames_.back();
        if (snapshot.sequence <= last.snapshot.sequence || arrival < last.arrival)
            return;
        if (last.arrival == arrival) {
            frames_.back().snapshot = snapshot;
            return;
        }
        blendNotBefore = last.arrival;
        // When playback has held a frame, begin the next blend at the displayed position.
        if (playback_)
            blendNotBefore = std::clamp(playback_->position, blendNotBefore, arrival);
    }
    frames_.push_back({arrival, blendNotBefore, snapshot});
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
        for (const auto &entity : left->snapshot.entities)
            world.entities.push_back({entity.id, units(entity)});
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
        world.entities.push_back({entity.id, position});
    }
    return world;
}
} // namespace vimp
// ROCLIC
