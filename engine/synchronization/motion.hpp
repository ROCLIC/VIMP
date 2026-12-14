// ROCLIC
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

enum class MoveMode { Walk, Drive };
MotionPoint advance_position(MotionPoint current, MoveDirection direction,
                             MoveMode mode = MoveMode::Walk);
Position world_units(MotionPoint position);
// ROCLIC

class LocalPrediction {
  public:
    explicit LocalPrediction(MotionPoint initial, MoveMode mode = MoveMode::Walk,
                             std::uint64_t acknowledged = 0)
        : authoritative_(initial), predicted_(initial), mode_(mode),
          nextSequence_(acknowledged + 1), acknowledged_(acknowledged) {}

    bool ready_to_issue() const { return nextSequence_ && pending_.size() < max_pending_moves; }
    std::uint64_t next_sequence() const { return nextSequence_; }
    void record(MoveDirection direction);
    bool reconcile(std::uint64_t acknowledged, MotionPoint authoritative);
    MotionPoint authoritative() const { return authoritative_; }
    MotionPoint predicted() const { return predicted_; }
    std::uint64_t acknowledged() const { return acknowledged_; }

  private:
    MotionPoint authoritative_, predicted_;
    MoveMode mode_;
    std::deque<MoveCommand> pending_;
    std::uint64_t nextSequence_ = 1;
    std::uint64_t acknowledged_ = 0;
};
} // namespace vimp
// ROCLIC
