// ROCLIC
#include "engine/voice/device.hpp"
#include <algorithm>
#include <atomic>
#include <stdexcept>
#define MA_NO_ENGINE
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_NODE_GRAPH
#define MA_NO_GENERATION
#define MA_NO_DECODING
#define MA_NO_ENCODING
#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>

namespace vimp::voice {
struct AudioDevice::Impl {
    ma_context context{};
    ma_device device{};
    ma_device_type type;
    std::vector<ma_device_info> choices;
    std::optional<std::size_t> index;
    static constexpr std::size_t capacity = 1600;
    std::array<std::int16_t, capacity> queue{};
    std::atomic<std::uint64_t> head{}, tail{}, count{};

    Impl(Direction direction, bool isolated)
        : type(direction == Direction::Input ? ma_device_type_capture : ma_device_type_playback) {
        const ma_backend backend = ma_backend_null;
        if (ma_context_init(isolated ? &backend : nullptr, isolated ? 1U : 0U, nullptr, &context) != MA_SUCCESS)
            throw std::runtime_error("Cannot initialize audio backend");
        try {
            ma_device_info *input = nullptr, *output = nullptr;
            ma_uint32 inputs = 0, outputs = 0;
            if (ma_context_get_devices(&context, &output, &outputs, &input, &inputs) != MA_SUCCESS)
                throw std::runtime_error("Cannot enumerate audio devices");
            if (direction == Direction::Input && inputs)
                choices.assign(input, input + inputs);
            if (direction == Direction::Output && outputs)
                choices.assign(output, output + outputs);
        } catch (...) {
            ma_context_uninit(&context);
            throw;
        }
    }

    void stop() {
        if (index)
            ma_device_uninit(&device);
        index.reset();
        head = tail = count = 0;
    }

    ~Impl() {
        stop();
        ma_context_uninit(&context);
    }

    // Single producer and single consumer. Audio callbacks never allocate or run game logic.
    bool write(std::span<const std::int16_t> samples) {
        const auto end = tail.load();
        if (samples.size() > capacity - (end - head.load()))
            return false;
        for (std::size_t i = 0; i < samples.size(); ++i)
            queue[(end + i) % capacity] = samples[i];
        tail.store(end + samples.size());
        return true;
    }

    std::size_t read(std::span<std::int16_t> samples) {
        const auto begin = head.load();
        const auto size = std::min<std::size_t>(samples.size(), tail.load() - begin);
        for (std::size_t i = 0; i < size; ++i)
            samples[i] = queue[(begin + i) % capacity];
        head.store(begin + size);
        return size;
    }

    // ROCLIC
    static void transfer(ma_device *dev, void *out, const void *in, ma_uint32 size) {
        auto &self = *static_cast<Impl *>(dev->pUserData);
        if (in && self.write({static_cast<const std::int16_t *>(in), size}))
            self.count += size;
        if (out) {
            auto *pcm = static_cast<std::int16_t *>(out);
            const auto used = self.read({pcm, size});
            std::fill(pcm + used, pcm + size, 0);
            self.count += used;
        }
    }
};

AudioDevice::AudioDevice(Direction direction, bool isolated)
    : impl_(std::make_unique<Impl>(direction, isolated)) {}
AudioDevice::~AudioDevice() = default;
std::vector<std::string> AudioDevice::names() const {
    std::vector<std::string> names;
    for (const auto &entry : impl_->choices)
        names.emplace_back(entry.name);
    return names;
}
void AudioDevice::select(std::size_t index) {
    auto &io = *impl_;
    const auto &id = io.choices.at(index).id;
    io.stop();
    auto config = ma_device_config_init(io.type);
    config.sampleRate = 8000;
    config.periodSizeInFrames = 80;
    config.capture.format = config.playback.format = ma_format_s16;
    config.capture.channels = config.playback.channels = 1;
    const bool input = io.type == ma_device_type_capture;
    if (input)
        config.capture.pDeviceID = &id;
    else
        config.playback.pDeviceID = &id;
    config.pUserData = &io;
    config.dataCallback = Impl::transfer;
    if (ma_device_init(&io.context, &config, &io.device) != MA_SUCCESS)
        throw std::runtime_error("Cannot open selected audio device");
    io.index = index;
    const auto *opened = input ? io.device.capture.pID : io.device.playback.pID;
    if (!opened || !ma_device_id_equal(opened, &id) || ma_device_start(&io.device) != MA_SUCCESS) {
        io.stop();
        throw std::runtime_error("Selected audio device unavailable");
    }
}
void AudioDevice::stop() { impl_->stop(); }
std::optional<std::size_t> AudioDevice::selected() const { return impl_->index; }
std::uint64_t AudioDevice::transferred() const { return impl_->count.load(); }
bool AudioDevice::capture(Pcm &samples) {
    auto &io = *impl_;
    return io.index && io.type == ma_device_type_capture && io.tail.load() - io.head.load() >= samples.size()
        && io.read(samples) == samples.size();
}
bool AudioDevice::play(const Pcm &samples) {
    return impl_->index && impl_->type == ma_device_type_playback && impl_->write(samples);
}
} // namespace vimp::voice
// ROCLIC
