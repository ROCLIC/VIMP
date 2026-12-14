// ROCLIC
#pragma once
#include "engine/core/core.hpp"
#include <algorithm>
#include <array>
#include <limits>
#include <numeric>
#include <optional>
#include <span>

namespace vimp {
inline std::uint64_t clock_microseconds(Clock::time_point time) {
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(time.time_since_epoch()).count());
}

struct ClockOffsetEstimate {
    std::int64_t offsetUs;
    std::uint64_t roundTripUs;
    std::uint64_t uncertaintyUs;
};

// ROCLIC
class ClockOffsetTracker {
  public:
    static constexpr std::size_t capacity = 8;
    bool record(std::uint64_t sent, std::uint64_t remoteReceived, std::uint64_t remoteSent,
                std::uint64_t received) {
        constexpr auto limit = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        if (received > limit || remoteSent > limit || received < sent || remoteSent < remoteReceived)
            return false;
        const auto localElapsed = received - sent;
        const auto remoteElapsed = remoteSent - remoteReceived;
        if (remoteElapsed > localElapsed)
            return false;
        const auto delay = localElapsed - remoteElapsed;
        const auto lower = static_cast<std::int64_t>(remoteSent) - static_cast<std::int64_t>(received);
        const auto upper = static_cast<std::int64_t>(remoteReceived) - static_cast<std::int64_t>(sent);
        samples_[next_] = {std::midpoint(lower, upper), delay, (delay + 1) / 2};
        next_ = (next_ + 1) % capacity;
        count_ = std::min(count_ + 1, capacity);
        return true;
    }

    std::optional<ClockOffsetEstimate> estimate() const {
        if (count_ == 0)
            return std::nullopt;
        const auto samples = std::span(samples_).first(count_);
        return *std::ranges::min_element(samples, {}, &ClockOffsetEstimate::roundTripUs);
    }

  private:
    std::array<ClockOffsetEstimate, capacity> samples_{};
    std::size_t next_ = 0;
    std::size_t count_ = 0;
};
} // namespace vimp
// ROCLIC
