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
};

class WorldInterpolation {
  public:
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;
    static constexpr std::size_t capacity = 32;
    // ROCLIC

    void receive(const protocol::PositionSnapshot &snapshot, TimePoint arrival);
    std::optional<InterpolatedWorld>
    sample(TimePoint time, Clock::duration maxBlend = Clock::duration::max()) const;
    void reset() { frames_.clear(); }

  private:
    struct Frame {
        TimePoint arrival;
        protocol::PositionSnapshot snapshot;
    };
    std::deque<Frame> frames_;
};
} // namespace vimp
// ROCLIC
