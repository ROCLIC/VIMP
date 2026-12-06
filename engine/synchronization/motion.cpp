// ROCLIC
#include "engine/synchronization/motion.hpp"
#include "engine/protocol/protocol.hpp"
#include <algorithm>
#include <stdexcept>

namespace vimp {
MotionPoint advance_position(MotionPoint current, MoveDirection direction, MoveMode mode) {
    const std::int32_t distance = mode == MoveMode::Drive ? 500 : 250;
    switch (direction) {
    case MoveDirection::North:
        current.yMm += distance;
        break;
    case MoveDirection::East:
        current.xMm += distance;
        break;
    case MoveDirection::South:
        current.yMm -= distance;
        break;
    case MoveDirection::West:
        current.xMm -= distance;
        break;
    }
    current.xMm = std::clamp(current.xMm, -protocol::max_position_mm, protocol::max_position_mm);
    current.yMm = std::clamp(current.yMm, -protocol::max_position_mm, protocol::max_position_mm);
    return current;
}
// ROCLIC

Position world_units(MotionPoint position) {
    return {position.xMm / 1000.0, position.yMm / 1000.0, position.zMm / 1000.0};
}

void LocalPrediction::record(MoveDirection direction) {
    if (!ready_to_issue() || !nextSequence_)
        throw std::logic_error("Cannot record another pending movement command");
    pending_.push_back({nextSequence_++, direction});
    predicted_ = advance_position(predicted_, direction, mode_);
}

bool LocalPrediction::reconcile(std::uint64_t acknowledged, MotionPoint authoritative) {
    if (acknowledged < acknowledged_ || acknowledged >= nextSequence_)
        return false;
    acknowledged_ = acknowledged;
    authoritative_ = predicted_ = authoritative;
    while (!pending_.empty() && pending_.front().sequence <= acknowledged)
        pending_.pop_front();
    for (const auto &command : pending_)
        predicted_ = advance_position(predicted_, command.direction, mode_);
    return true;
}
} // namespace vimp
// ROCLIC
