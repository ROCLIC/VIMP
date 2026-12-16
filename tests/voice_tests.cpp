// ROCLIC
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

} // namespace
// ROCLIC
