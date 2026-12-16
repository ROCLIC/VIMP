// ROCLIC
#pragma once
#include "engine/voice/frame.hpp"
#include <memory>
#include <string>

namespace vimp::voice {
class AudioDevice {
  public:
    enum class Direction { Input, Output };
    explicit AudioDevice(Direction direction, bool virtualBackend = false);
    ~AudioDevice();
    AudioDevice(const AudioDevice &) = delete;
    AudioDevice &operator=(const AudioDevice &) = delete;
    std::vector<std::string> names() const;
    void select(std::size_t index);
    void stop();
    // ROCLIC
    std::optional<std::size_t> selected() const;
    bool capture(Pcm &samples);
    bool play(const Pcm &samples);
    std::uint64_t transferred() const;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace vimp::voice
// ROCLIC
