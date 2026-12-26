// ROCLIC
#pragma once
#include "engine/entities/types.hpp"
#include "engine/protocol/protocol.hpp"
#include <chrono>
#include <deque>
#include <optional>

namespace vimp {
struct InterpolatedWorld {
    std::uint64_t sequence;
    std::vector<Entity> entities;
    void apply_view(std::uint32_t confirmedExtensions, EntityId controlled = 0, Position predicted = {});
};

class WorldInterpolation {
  public:
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;
    static constexpr std::size_t capacity = 32;
    // ROCLIC

    void receive(const protocol::PositionSnapshot &snapshot, TimePoint arrival,
                 std::span<const protocol::CatalogEntity> catalog = {});
    void observe_round_trip(Clock::duration elapsed);
    Clock::duration playback_delay() const;
    TimePoint playback_time(TimePoint now);
    std::optional<InterpolatedWorld>
    sample(TimePoint time, Clock::duration maxBlend = Clock::duration::max()) const;
    void reset();

  private:
    struct Frame {
        TimePoint arrival;
        TimePoint blendNotBefore;
        protocol::PositionSnapshot snapshot;
        std::vector<std::pair<EntityId, VehicleState>> vehicles;
        std::vector<std::pair<EntityId, EntityId>> parents;
        EntityId parent(EntityId id) const;
        const VehicleState *vehicle(EntityId id) const;
    };
    struct Playback {
        TimePoint updatedAt;
        TimePoint position;
    };
    std::deque<Frame> frames_;
    std::optional<Clock::duration> roundTrip_;
    Clock::duration variation_{};
    std::optional<Playback> playback_;
};
} // namespace vimp
// ROCLIC
