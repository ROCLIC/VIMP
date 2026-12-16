// ROCLIC
#include "engine/voice/codec.hpp"
#include <opus/opus.h>
#include <stdexcept>

namespace vimp::voice {
struct Encoder::State {
    Channel channel{};
    OpusEncoder *handle = nullptr;
    ~State() {
        if (handle)
            opus_encoder_destroy(handle);
    }
};

Encoder::Encoder(int bitrate) : state_(std::make_unique<State>()) {
    if (bitrate < 8000 || bitrate > 64000)
        throw std::invalid_argument("Voice bitrate outside 8..64 kbps");
    int error = 0;
    state_->handle = opus_encoder_create(8000, 1, OPUS_APPLICATION_VOIP, &error);
    if (error || !state_->handle ||
        opus_encoder_ctl(state_->handle, OPUS_SET_BITRATE(bitrate)) != OPUS_OK ||
        opus_encoder_ctl(state_->handle, OPUS_SET_COMPLEXITY(5)) != OPUS_OK)
        throw std::runtime_error("Cannot initialize voice encoder");
}
Encoder::~Encoder() = default;
int Encoder::delay() const {
    int samples = 0;
    if (opus_encoder_ctl(state_->handle, OPUS_GET_LOOKAHEAD(&samples)) != OPUS_OK)
        throw std::runtime_error("Cannot read codec delay");
    return samples;
}
void Encoder::reset() {
    if (opus_encoder_ctl(state_->handle, OPUS_RESET_STATE) != OPUS_OK)
        throw std::runtime_error("Cannot reset voice encoder");
    state_->channel = {};
}
std::vector<std::uint8_t> Encoder::compress(const Pcm &pcm, Channel channel) {
    if (state_->channel != channel) {
        reset();
        state_->channel = channel;
    }
    std::vector<std::uint8_t> bytes(160);
    const auto size = opus_encode(state_->handle, pcm.data(), 80, bytes.data(), 160);
    if (size <= 0)
        throw std::runtime_error("Voice encoding failed");
    bytes.resize(static_cast<std::size_t>(size));
    return bytes;
}

// ROCLIC
struct Decoder::State {
    OpusDecoder *handle = nullptr;
    ~State() {
        if (handle)
            opus_decoder_destroy(handle);
    }
};
Decoder::Decoder() : state_(std::make_unique<State>()) {
    int error = 0;
    state_->handle = opus_decoder_create(8000, 1, &error);
    if (error || !state_->handle)
        throw std::runtime_error("Cannot initialize voice decoder");
}
Decoder::~Decoder() = default;

std::optional<Pcm> Decoder::expand(std::span<const std::uint8_t> payload) {
    if (payload.size() > 160)
        return {};
    const int bytes = static_cast<int>(payload.size());
    if (bytes && opus_packet_get_nb_samples(payload.data(), bytes, 8000) != 80)
        return {};
    Pcm samples{};
    if (opus_decode(state_->handle, bytes ? payload.data() : nullptr, bytes,
                    samples.data(), 80, 0) != 80)
        return {};
    return samples;
}
} // namespace vimp::voice
// ROCLIC
