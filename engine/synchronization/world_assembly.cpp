// ROCLIC
#include "engine/synchronization/world_assembly.hpp"
#include <algorithm>

namespace vimp {
std::expected<std::optional<CompleteWorld>, std::string_view>
WorldAssembly::accept(const protocol::WorldFragment &fragment) {
    if (!fragment.session || !fragment.sequence ||
        !protocol::valid_world_fragment_shape(fragment.total, fragment.start,
                                              fragment.entities.size()))
        return std::unexpected("Invalid world fragment");
    if (fragment.sequence < sequence_ || (fragment.sequence == sequence_ && !pending_))
        return std::nullopt;
    if (fragment.sequence > sequence_) {
        sequence_ = fragment.sequence;
        pending_ = Pending{fragment.session, fragment.total};
    }
    auto &pending = *pending_;
    if (pending.session != fragment.session || pending.total != fragment.total)
        return std::unexpected("Inconsistent world fragments");

    const auto index = fragment.start / protocol::world_fragment_capacity;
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

    CompleteWorld world{{fragment.session, fragment.sequence, {}}, {}};
    world.positions.entities.reserve(pending.total);
    world.catalog.reserve(pending.total);
    std::uint64_t previousId = 0;
    for (const auto &entry : std::span(pending.entities).first(pending.total)) {
        if (entry.position.id <= previousId)
            return std::unexpected("World IDs must increase across fragments");
        previousId = entry.position.id;
        world.positions.entities.push_back(entry.position);
        if (entry.kind != EntityKind::Unknown)
            world.catalog.push_back({entry.position.id, entry.kind});
    }
    pending_.reset();
    return std::optional{std::move(world)};
}
} // namespace vimp
// ROCLIC
