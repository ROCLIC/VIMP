// ROCLIC
#pragma once
#include "engine/core/core.hpp"
#include <algorithm>
#include <bitset>
#include <optional>
#include <stdexcept>
#include <vector>

namespace vimp {
class PingTracker {
  public:
    static constexpr std::size_t capacity = 64;
    explicit PingTracker(std::size_t retained = capacity) : retained_(retained) {
        if (retained_ == 0 || retained_ > capacity)
            throw std::invalid_argument("Invalid ping history size");
    }

    std::uint64_t issue(Clock::time_point now) {
        if (next_ == 0)
            throw std::overflow_error("Ping sequence exhausted");
        if (sentAt_.empty())
            sentAt_.resize(retained_);
        const auto sequence = next_++;
        const auto slot = index(sequence);
        sentAt_[slot] = now;
        pending_.set(slot);
        return sequence;
    }
    std::optional<double> acknowledge(std::uint64_t sequence, Clock::time_point now,
                                      std::chrono::milliseconds timeout,
                                      Clock::time_point *sentAt = nullptr) {
        const auto newest = next_ - 1;
        if (!sequence || sequence > newest || newest - sequence >= retained_ || sentAt_.empty())
            return std::nullopt;
        const auto slot = index(sequence);
        if (!pending_.test(slot) || now < sentAt_[slot])
            return std::nullopt;
        pending_.reset(slot);
        const auto elapsed = now - sentAt_[slot];
        if (elapsed > timeout)
            return std::nullopt;
        if (sentAt)
            *sentAt = sentAt_[slot];
        return std::chrono::duration<double, std::milli>(elapsed).count();
    }
    // Incoming requests have a separate sequence space from our outgoing RTT samples.
    bool accept_request(std::uint64_t sequence) noexcept {
        if (!sequence)
            return false;
        if (sequence > newestRequest_) {
            const auto gap = sequence - newestRequest_;
            received_ <<= static_cast<std::size_t>(std::min<std::uint64_t>(gap, capacity));
            newestRequest_ = sequence;
        }
        const auto age = newestRequest_ - sequence;
        if (age >= capacity || received_[static_cast<std::size_t>(age)])
            return false;
        received_.set(static_cast<std::size_t>(age));
        return true;
    }
    void reset() noexcept {
        pending_.reset();
        received_.reset();
        newestRequest_ = 0;
        next_ = 1;
    }
    void discard_last() {
        if (next_ != 1)
            pending_.reset(index(next_ - 1));
    }
    // ROCLIC

  private:
    std::size_t index(std::uint64_t sequence) const { return (sequence - 1) % retained_; }

    std::vector<Clock::time_point> sentAt_;
    std::bitset<capacity> pending_;
    std::bitset<capacity> received_;
    std::uint64_t newestRequest_ = 0;
    std::size_t retained_;
    std::uint64_t next_ = 1;
};
} // namespace vimp
// ROCLIC
