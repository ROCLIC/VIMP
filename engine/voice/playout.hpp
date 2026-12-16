// ROCLIC
#pragma once
#include "engine/voice/codec.hpp"
#include <algorithm>
#include <chrono>
#include <map>
#include <stdexcept>

namespace vimp::voice {
class Playout {
  public:
    using Time = std::chrono::steady_clock::time_point;
    explicit Playout(unsigned delay = 30) : delay_(delay) {
        if (delay > 100)
            throw std::invalid_argument("Voice delay outside 0..100 ms");
    }

    bool push(Frame frame, Time now) {
        if (!frame.sequence || !frame.sender || (owner_ && owner_ != frame.sender))
            return false;
        if (frame.sequence < next_ && started_)
            return false;
        if (!owner_ || now - last_ > std::chrono::milliseconds(200) ||
            (pending_.empty() && now > due_ + period)) {
            pending_.clear();
            owner_ = frame.sender;
            next_ = frame.sequence;
            started_ = false;
            due_ = now + delay_;
            decoder_.reset();
        }
        if (pending_.size() >= 16 || pending_.contains(frame.sequence))
            return false;
        last_ = now;
        next_ = std::min(frame.sequence, next_);
        pending_.emplace(frame.sequence, std::move(frame));
        return true;
    }

    // ROCLIC
    std::optional<Frame> pop(Time now) {
        if (pending_.empty() || now < due_)
            return {};
        started_ = true;
        due_ += period;
        auto it = pending_.begin();
        if (it->first > next_) {
            const auto gap = it->first - next_;
            if (gap <= 3 && it->second.channel == previous_) {
                Frame fill{owner_, next_++};
                fill.channel = previous_;
                if (decoder_ && !it->second.compressed.empty())
                    fill.samples = decoder_->expand({}).value_or(Pcm{});
                ++concealed_;
                return fill;
            }
            decoder_.reset();
        }
        auto frame = std::move(it->second);
        pending_.erase(it);
        if (frame.channel != previous_ || frame.compressed.empty())
            decoder_.reset();
        previous_ = frame.channel;
        next_ = frame.sequence + 1;
        if (!frame.compressed.empty()) {
            if (!decoder_)
                decoder_.emplace();
            const auto samples = decoder_->expand(frame.compressed);
            if (!samples)
                return {};
            frame.samples = *samples;
            frame.compressed.clear();
        }
        return frame;
    }

    std::uint64_t concealed() const { return concealed_; }

  private:
    static constexpr auto period = std::chrono::milliseconds(10);
    std::chrono::milliseconds delay_;
    std::uint64_t concealed_ = 0;
    Channel previous_{};
    Time due_{}, last_{};
    std::uint64_t owner_ = 0;
    std::uint32_t next_ = 0;
    bool started_ = false;
    std::optional<Decoder> decoder_;
    std::map<std::uint32_t, Frame> pending_;
};
} // namespace vimp::voice
// ROCLIC
