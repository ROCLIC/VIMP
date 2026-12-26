// ROCLIC
#include "engine/synchronization/world_assembly.hpp"
#include <algorithm>

namespace vimp {
namespace {
namespace p = protocol;

CompleteWorld complete_world(std::uint64_t session, std::uint64_t sequence,
                             std::span<const p::WorldEntity> entities) {
    CompleteWorld world{{session, sequence, {}}, {}};
    world.positions.entities.reserve(entities.size());
    world.catalog.reserve(entities.size());
    for (const auto &entry : entities) {
        world.positions.entities.push_back(entry.position);
        if (entry.kind != EntityKind::Unknown)
            world.catalog.push_back({entry.position.id, entry.kind, entry.state, entry.animation, entry.status, entry.vehicle, entry.parent});
    }
    return world;
}
} // namespace

std::optional<p::WorldDelta> make_world_delta(
    std::uint64_t session, std::uint64_t sequence, const WorldBaseline &baseline,
    std::span<const p::WorldEntity> entities) {
    p::WorldDelta delta{session, sequence, baseline.sequence, {}};
    auto bytes = p::world_delta_header_size;
    auto old = baseline.entities.begin();
    auto next = entities.begin();
    while (old != baseline.entities.end() || next != entities.end()) {
        if (old != baseline.entities.end() &&
            (next == entities.end() || old->position.id < next->position.id)) {
            delta.changes.push_back({old->position.id, std::nullopt});
            ++old;
            bytes += p::world_delta_removal_size;
        } else {
            if (old == baseline.entities.end() || *old != *next) {
                const auto &position = next->position;
                delta.changes.push_back(
                    {position.id, MotionPoint{position.xMm, position.yMm, position.zMm},
                     next->kind, next->state, next->animation, next->status, next->vehicle, next->parent});
                bytes += p::world_delta_update_size;
                if (const auto fields = p::fields_for(*next))
                    bytes += 2 + p::field_bytes(fields);
            }
            if (old != baseline.entities.end() && old->position.id == next->position.id)
                ++old;
            ++next;
        }
        if (bytes > p::max_packet_size)
            return std::nullopt;
    }
    return delta;
}

std::expected<std::optional<CompleteWorld>, std::string_view>
WorldAssembly::accept(const protocol::WorldFragment &fragment, bool retainBaseline) {
    if (!fragment.session || !fragment.sequence ||
        !protocol::valid_world_fragment_shape(fragment.total, fragment.start,
                                              fragment.entities.size(), fragment.fields))
        return std::unexpected("Invalid world fragment");
    if (fragment.sequence < sequence_ || (fragment.sequence == sequence_ && !pending_))
        return std::nullopt;
    if (fragment.sequence > sequence_) {
        sequence_ = fragment.sequence;
        pending_ = Pending{fragment.session, fragment.total, fragment.fields};
    }
    auto &pending = *pending_;
    if (pending.session != fragment.session || pending.total != fragment.total ||
        pending.fields != fragment.fields)
        return std::unexpected("Inconsistent world fragments");

    const auto index = fragment.start / protocol::fragment_capacity(fragment.fields);
    const auto slot = std::span(pending.entities).subspan(fragment.start, fragment.entities.size());
    // ROCLIC
    if (pending.seen[index]) {
        if (!std::ranges::equal(slot, fragment.entities))
            return std::unexpected("Conflicting duplicate world fragment");
        return std::nullopt;
    }
    std::ranges::copy(fragment.entities, slot.begin());
    pending.seen.set(index);
    pending.received += slot.size();
    if (pending.received != pending.total)
        return std::nullopt;

    const auto entities = std::span(pending.entities).first(pending.total);
    std::uint64_t previousId = 0;
    for (const auto &entry : entities) {
        if (entry.position.id <= previousId)
            return std::unexpected("World IDs must increase across fragments");
        previousId = entry.position.id;
    }
    if (!p::valid_attachments(entities))
        return std::unexpected("Invalid attachment graph");
    auto world = complete_world(fragment.session, fragment.sequence, entities);
    if (retainBaseline) {
        baseline_ = WorldBaseline{fragment.sequence, {entities.begin(), entities.end()}};
        baselineSession_ = fragment.session;
    }
    pending_.reset();
    return std::optional{std::move(world)};
}

std::expected<std::optional<CompleteWorld>, std::string_view>
WorldAssembly::accept_delta(const p::WorldDelta &delta) {
    if (delta.sequence <= sequence_)
        return std::nullopt;
    if (!baseline_ || baseline_->sequence != delta.baseline) {
        ++missingBaselines_;
        return std::nullopt;
    }
    if (baselineSession_ != delta.session)
        return std::unexpected("World delta session does not match its baseline");

    std::vector<p::WorldEntity> entities;
    entities.reserve(std::min(p::max_world_entities, baseline_->entities.size() + delta.changes.size()));
    auto old = baseline_->entities.begin();
    const auto end = baseline_->entities.end();
    std::uint64_t previousId = 0;
    for (const auto &change : delta.changes) {
        if (change.id <= previousId)
            return std::unexpected("World delta IDs must increase");
        previousId = change.id;
        while (old != end && old->position.id < change.id)
            entities.push_back(*old++);
        const bool existing = old != end && old->position.id == change.id;
        if (change.position) {
            const auto point = *change.position;
            entities.push_back({{change.id, point.xMm, point.yMm, point.zMm}, change.kind,
                                change.state, change.animation, change.status, change.vehicle, change.parent});
        } else if (!existing) {
            return std::unexpected("World delta removes an unknown entity");
        }
        if (existing)
            ++old;
    }
    entities.insert(entities.end(), old, end);
    if (entities.size() > p::max_world_entities)
        return std::unexpected("World delta exceeds the accepted entity count");
    if (!p::valid_attachments(entities))
        return std::unexpected("Invalid attachment graph");
    auto world = complete_world(delta.session, delta.sequence, entities);
    sequence_ = delta.sequence;
    pending_.reset();
    return std::optional{std::move(world)};
}
} // namespace vimp
// ROCLIC
