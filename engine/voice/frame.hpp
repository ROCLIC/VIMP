// ROCLIC
#pragma once
#include <array>
#include <bit>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace vimp::voice {
inline constexpr std::uint16_t lane = 2;
using Pcm = std::array<std::int16_t, 80>;
enum class Route : std::uint8_t { Nearby, Private, Radio };
struct Permissions { bool transmit = true, listen = true, admin = false; };
struct Channel {
    Route route = Route::Nearby;
    std::uint16_t id = 0;
    bool valid() const {
        return route == Route::Nearby ? id == 0 : (route == Route::Private || route == Route::Radio) && id != 0;
    }
    bool operator==(const Channel &) const = default;
};
struct Frame {
    std::uint64_t sender = 0;
    std::uint32_t sequence = 0;
    Pcm samples{};
    Channel channel{};
    std::vector<std::uint8_t> compressed{};
};

inline void put(std::vector<std::uint8_t> &out, std::uint64_t value, unsigned size) {
    for (unsigned i = 0; i < size; ++i)
        out.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
}

inline std::vector<std::uint8_t> encode(const Frame &frame) {
    std::vector<std::uint8_t> bytes{0x56, 1};
    if (frame.compressed.size() > 160)
        return {};
    bytes.reserve(177);
    put(bytes, frame.sender, 8);
    put(bytes, frame.sequence, 4);
    put(bytes, static_cast<std::uint8_t>(frame.channel.route), 1);
    put(bytes, frame.channel.id, 2);
    if (!frame.compressed.empty()) {
        bytes[1] = 2;
        bytes.insert(bytes.end(), frame.compressed.begin(), frame.compressed.end());
        return bytes;
    }
    for (auto sample : frame.samples)
        put(bytes, std::bit_cast<std::uint16_t>(sample), 2);
    return bytes;
}

// ROCLIC
inline std::optional<Frame> decode(std::span<const std::uint8_t> bytes) {
    if (bytes.size() < 18 || bytes.size() > 177 || bytes[0] != 0x56 ||
        (bytes[1] != 2 && (bytes[1] != 1 || bytes.size() != 177)))
        return {};
    std::size_t offset = 2;
    const auto read = [&](unsigned size) {
        std::uint64_t value = 0;
        for (unsigned i = 0; i < size; ++i)
            value |= static_cast<std::uint64_t>(bytes[offset++]) << (8 * i);
        return value;
    };
    Frame frame;
    frame.sender = read(8);
    frame.sequence = static_cast<std::uint32_t>(read(4));
    frame.channel = {static_cast<Route>(read(1)), static_cast<std::uint16_t>(read(2))};
    if (!frame.channel.valid() || !frame.sender || !frame.sequence)
        return {};
    if (bytes[1] == 2) {
        frame.compressed.assign(bytes.begin() + 17, bytes.end());
        return frame;
    }
    for (auto &sample : frame.samples)
        sample = std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(read(2)));
    return frame;
}
} // namespace vimp::voice
// ROCLIC
