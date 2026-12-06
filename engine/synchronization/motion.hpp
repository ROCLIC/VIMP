#pragma once
#include "engine/entities/types.hpp"
#include "engine/protocol/movement.hpp"
#include <chrono>
#include <deque>

namespace vimp {
inline constexpr auto movement_interval = std::chrono::milliseconds(50);
inline constexpr std::size_t max_pending_moves = 32;

struct MoveCommand {
    std::uint64_t sequence;
    MoveDirection direction;
};

MotionPoint advance_position(MotionPoint current, MoveDirection direction);
Position world_units(MotionPoint position);

class LocalPrediction {
  public:
    explicit LocalPrediction(MotionPoint initial) : authoritative_(initial), predicted_(initial) {}

    bool ready_to_issue() const { return pending_.size() < max_pending_moves; }
    std::uint64_t next_sequence() const { return nextSequence_; }
    void record(MoveDirection direction);
    bool reconcile(std::uint64_t acknowledged, MotionPoint authoritative);
    MotionPoint authoritative() const { return authoritative_; }
    MotionPoint predicted() const { return predicted_; }
    std::uint64_t acknowledged() const { return acknowledged_; }

  private:
    MotionPoint authoritative_, predicted_;
    std::deque<MoveCommand> pending_;
    std::uint64_t nextSequence_ = 1;
    std::uint64_t acknowledged_ = 0;
};
} // namespace vimp
