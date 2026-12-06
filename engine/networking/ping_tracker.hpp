// ROCLIC
#pragma once
#include "engine/core/core.hpp"
#include <array>
#include <optional>
#include <stdexcept>

namespace vimp {
class PingTracker {
  public:
    static constexpr std::size_t capacity = 64;
    std::uint64_t issue(Clock::time_point now) {
        if (next_ == 0)
            throw std::overflow_error("Ping sequence exhausted");
        const auto sequence = next_++;
        samples_[cursor_] = {sequence, now};
        cursor_ = (cursor_ + 1) % capacity;
        return sequence;
    }
    std::optional<double> acknowledge(std::uint64_t sequence, Clock::time_point now,
                                      std::chrono::milliseconds timeout) {
        if (!sequence)
            return std::nullopt;
        for (auto &sample : samples_) {
            if (sample.sequence != sequence)
                continue;
            if (now < sample.sentAt)
                return std::nullopt;
            sample.sequence = 0;
            if (now - sample.sentAt > timeout)
                return std::nullopt;
            return std::chrono::duration<double, std::milli>(now - sample.sentAt).count();
        }
        return std::nullopt;
    }
    void reset() noexcept {
        samples_ = {};
        cursor_ = 0;
        next_ = 1;
    }
    // ROCLIC

  private:
    struct Sample {
        std::uint64_t sequence = 0;
        Clock::time_point sentAt{};
    };
    std::array<Sample, capacity> samples_{};
    std::size_t cursor_ = 0;
    std::uint64_t next_ = 1;
};
} // namespace vimp
// ROCLIC
