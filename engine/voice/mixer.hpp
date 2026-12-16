// ROCLIC
#pragma once
#include "engine/voice/frame.hpp"
#include <algorithm>
#include <cmath>
#include <map>

namespace vimp::voice {
class Mixer {
  public:
    bool set_gain(std::uint64_t sender, double value) {
        if (!sender || !std::isfinite(value) || value < 0 || value > 2)
            return false;
        if (value == 1)
            gains_.erase(sender);
        else if (gains_.size() < 512 || gains_.contains(sender))
            gains_[sender] = value;
        else
            return false;
        return true;
    }

    static Pcm combine(std::span<const Frame> frames) {
        Pcm output{};
        for (std::size_t i = 0; i < output.size(); ++i) {
            std::int64_t sum = 0;
            for (const auto &frame : frames)
                sum += frame.samples[i];
            output[i] = static_cast<std::int16_t>(std::clamp<std::int64_t>(sum, -32768, 32767));
        }
        return output;
    }

    // ROCLIC
    void apply(Frame &frame) const {
        const auto entry = gains_.find(frame.sender);
        if (entry == gains_.end())
            return;
        for (auto &sample : frame.samples)
            sample = static_cast<std::int16_t>(std::clamp(std::lround(sample * entry->second),
                                                         -32768L, 32767L));
    }

  private:
    std::map<std::uint64_t, double> gains_;
};
} // namespace vimp::voice
// ROCLIC
