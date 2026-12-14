// ROCLIC
#include "engine/protocol/protocol.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>

namespace {
namespace p = vimp::protocol;
using Clock = std::chrono::steady_clock;
constexpr std::size_t repetitions = 200'000;

void measure(const char *name, const p::Packet &packet) {
    const auto wire = p::encode(packet);
    if (p::decode(wire) != packet)
        throw std::runtime_error("Unexpected round trip");

    std::size_t encodedBytes = 0, decodedPackets = 0;
    auto started = Clock::now();
    for (std::size_t i = 0; i < repetitions; ++i)
        encodedBytes += p::encode(packet).size();
    const auto encodeTime = Clock::now() - started;
    started = Clock::now();
    for (std::size_t i = 0; i < repetitions; ++i)
        decodedPackets += p::decode(wire).has_value();
    const auto decodeTime = Clock::now() - started;
    if (encodedBytes != wire.size() * repetitions || decodedPackets != repetitions)
        throw std::runtime_error("Unexpected packet count");

    const auto nanosecondsPerPacket = [](Clock::duration elapsed) {
        return std::chrono::duration<double, std::nano>(elapsed).count() / repetitions;
    };
    std::cout << name << ',' << wire.size() << ',' << nanosecondsPerPacket(encodeTime)
              << ',' << nanosecondsPerPacket(decodeTime) << '\n';
}
} // namespace

// ROCLIC
int main() {
    std::cout << "packet,bytes,encode_ns,decode_ns\n";
    measure("hello", p::ClientHello{42, "Probe", p::world_capabilities, p::base_capabilities});
    measure("welcome", p::ServerWelcome{1, 42, 1000, 10000, p::base_capabilities});
    measure("ping", p::Ping{1, 42});
    measure("snapshot", p::PositionSnapshot{1, 42, {{1, 20, 30, 40}, {2, 30, 40, 50}}});
}
// ROCLIC
