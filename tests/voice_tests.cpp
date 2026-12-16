// ROCLIC
#include "engine/voice/mixer.hpp"
#include "engine/voice/codec.hpp"
#include "engine/voice/playout.hpp"
#include "engine/voice/device.hpp"
#include <chrono>
#include <gtest/gtest.h>
#include <thread>

namespace {
using namespace vimp::voice;
using namespace std::chrono_literals;

// ROCLIC
TEST(VoiceDevices, CapturesFromSelectedVirtualInput) {
    AudioDevice device(AudioDevice::Direction::Input, true);
    ASSERT_FALSE(device.names().empty());
    EXPECT_THROW(device.select(device.names().size()), std::out_of_range);
    device.select(0);
    ASSERT_EQ(device.selected(), 0U);
    Pcm audio{};
    const auto deadline = std::chrono::steady_clock::now() + 1s;
    while (device.transferred() < audio.size() && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(2ms);
    EXPECT_TRUE(device.capture(audio));
    EXPECT_FALSE(device.play(audio));
    device.stop();
    EXPECT_FALSE(device.capture(audio));
}

TEST(VoiceDevices, PlaysOnlyThroughSelectedVirtualOutput) {
    AudioDevice output(AudioDevice::Direction::Output, true);
    AudioDevice other(AudioDevice::Direction::Output, true);
    ASSERT_FALSE(output.names().empty());
    EXPECT_THROW(output.select(output.names().size()), std::out_of_range);
    Pcm audio{};
    audio.fill(1500);
    EXPECT_FALSE(output.play(audio));
    output.select(0);
    ASSERT_EQ(output.selected(), 0U);
    ASSERT_TRUE(output.play(audio));
    const auto deadline = std::chrono::steady_clock::now() + 1s;
    while (output.transferred() < audio.size() && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(2ms);
    EXPECT_EQ(output.transferred(), audio.size());
    EXPECT_EQ(other.transferred(), 0U);
    EXPECT_FALSE(output.capture(audio));
    output.stop();
    EXPECT_FALSE(output.play(audio));
}


TEST(VoiceCodec, CompressesAndDecodesBoundedAudio) {
    Encoder encoder;
    Decoder decoder;
    Pcm samples{};
    for (std::size_t i = 0; i < samples.size(); ++i)
        samples[i] = i % 32 < 16 ? 4000 : -4000;
    const auto bytes = encoder.compress(samples);
    EXPECT_LT(bytes.size(), sizeof(samples));
    auto packet = encode(Frame{1,1,{}, {}, bytes});
    const auto frame = decode(packet);
    ASSERT_TRUE(frame);
    EXPECT_EQ(frame->compressed, bytes);
    EXPECT_TRUE(decoder.expand(frame->compressed));
    EXPECT_FALSE(decoder.expand(std::vector<std::uint8_t>(161)));
    EXPECT_THROW(Encoder(7999), std::invalid_argument);
}


TEST(VoicePlayout, SmoothsVariableArrivalAndRejectsLateFrames) {
    const Playout::Time start{};
    EXPECT_THROW(Playout(101), std::invalid_argument);
    for (unsigned delay : {20U, 40U, 100U}) {
        Playout stream(delay);
        const auto base = start + std::chrono::milliseconds(delay);
        EXPECT_TRUE(stream.push({1, 1}, start));
        EXPECT_TRUE(stream.push({1, 3}, start + 12ms));
        EXPECT_TRUE(stream.push({1, 2}, start + 17ms));
        EXPECT_FALSE(stream.push({1, 2}, start + 18ms));
        EXPECT_FALSE(stream.pop(base - 1ms));
        for (unsigned i = 0; i < 3; ++i) {
            auto frame = stream.pop(base + 10ms * i);
            ASSERT_TRUE(frame);
            EXPECT_EQ(frame->sequence, i + 1);
            EXPECT_FALSE(stream.pop(base + 10ms * i));
        }
        EXPECT_FALSE(stream.push({1, 2}, base + 30ms));
    }
}


TEST(VoicePlayout, ConcealsMissingOpusAndResumesWithoutInventingFutureAudio) {
    Encoder encoder;
    Playout stream(30);
    const Playout::Time base{};
    Pcm samples{};
    for (std::size_t i = 0; i < samples.size(); ++i)
        samples[i] = i % 16 < 8 ? 6000 : -6000;
    for (unsigned seq = 1; seq <= 6; ++seq) {
        auto bytes = encoder.compress(samples);
        if (seq != 3 && seq != 4)
            ASSERT_TRUE(stream.push({1, seq, {}, {}, bytes}, base + seq * 5ms));
    }
    for (unsigned seq = 1; seq <= 6; ++seq) {
        const auto frame = stream.pop(base + 35ms + (seq-1) * 10ms);
        ASSERT_TRUE(frame);
        EXPECT_EQ(frame->sequence, seq);
        if (seq >= 5)
            EXPECT_TRUE(std::ranges::any_of(frame->samples, [](auto s) { return s != 0; }));
    }
    EXPECT_EQ(stream.concealed(), 2U);
    EXPECT_FALSE(stream.pop(base + 95ms));
    ASSERT_TRUE(stream.push({1, 100, samples}, base + 500ms));
    EXPECT_FALSE(stream.pop(base + 520ms));
    ASSERT_TRUE(stream.pop(base + 530ms));
    EXPECT_EQ(stream.concealed(), 2U);
}

TEST(VoiceMixer, CombinesTalkersBeforeClipping) {
    std::array<Frame, 3> frames{Frame{1, 1, {30000, -30000, 30000}},
                                Frame{2, 1, {30000, -30000, 30000}},
                                Frame{3, 1, {0, 0, -30000}}};
    const auto result = Mixer::combine(frames);
    EXPECT_EQ(result[0], 32767);
    EXPECT_EQ(result[1], -32768);
    EXPECT_EQ(result[2], 30000);
}

TEST(VoiceCodec, ResetsHistoryAtEveryAudienceBoundary) {
    Encoder encoder(16000);
    const auto silence = Encoder(16000).compress({});
    Pcm tone{};
    tone.fill(8000);
    for (Channel channel : {Channel{Route::Private, 1}, Channel{Route::Private, 2},
                            Channel{Route::Radio, 2}, Channel{}}) {
        EXPECT_EQ(encoder.compress({}, channel), silence);
        encoder.compress(tone, channel);
    }
    encoder.reset();
    EXPECT_EQ(encoder.compress({}), silence);
}

} // namespace
// ROCLIC
