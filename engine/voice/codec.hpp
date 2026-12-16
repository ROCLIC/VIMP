// ROCLIC
#pragma once
#include "engine/voice/frame.hpp"
#include <memory>

namespace vimp::voice {
class Encoder {
  public:
    explicit Encoder(int bitrate = 24000);
    ~Encoder();
    std::vector<std::uint8_t> compress(const Pcm &pcm, Channel channel = {});
    void reset();
    int delay() const;

  private:
    struct State;
    std::unique_ptr<State> state_;
};

// ROCLIC
class Decoder {
  public:
    Decoder();
    ~Decoder();
    std::optional<Pcm> expand(std::span<const std::uint8_t> payload);

  private:
    struct State;
    std::unique_ptr<State> state_;
};
} // namespace vimp::voice
// ROCLIC
