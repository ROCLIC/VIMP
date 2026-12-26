// ROCLIC
#include "engine/synchronization/world_assembly.hpp"
#include <algorithm>
#include <charconv>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string_view>

namespace {
namespace p = vimp::protocol;
void require(bool ok) {
    if (!ok)
        throw std::runtime_error("Snapshot round-trip mismatch");
}

void exercise(std::uint32_t seed) {
    std::mt19937 random(seed);
    const auto size = static_cast<std::uint8_t>(random() % (p::max_world_entities + 1));
    const auto session = static_cast<std::uint64_t>(random()) + 1;
    const auto sequence = static_cast<std::uint64_t>(random()) + 1;
    p::PositionSnapshot truth{session, sequence, {}};
    std::vector<p::WorldFragment> chunks;
    const auto coordinate = [&] -> std::int32_t {
        switch (random() % 6) {
        case 0: return p::max_position_mm;
        case 1: return -p::max_position_mm;
        case 2: return 0;
        default: return static_cast<std::int32_t>(random() % 2000000001u) - p::max_position_mm;
        }
    };
    for (std::size_t start = 0; start == 0 || start < size; start += p::world_fragment_capacity) {
        p::WorldFragment fragment{session, sequence, size, static_cast<std::uint8_t>(start), {}};
        const auto end = std::min<std::size_t>(size, start + p::world_fragment_capacity);
        for (auto i = start; i < end; ++i) {
            p::EntityPosition point{i + 1, coordinate(), coordinate(), coordinate()};
            truth.entities.push_back(point);
            fragment.entities.push_back({point, vimp::EntityKind::Object});
        }
        p::PreparedWorldFragment prepared(fragment);
        const bool adaptive = random() % 2 != 0;
        const auto bytes = prepared.for_session(session, adaptive);
        const auto packet = p::decode(bytes, adaptive);
        require(packet && *packet == p::Packet(fragment));
        chunks.push_back(std::get<p::WorldFragment>(*packet));
    }
    for (std::size_t n = chunks.size(); n > 1; --n)
        std::swap(chunks[n - 1], chunks[random() % n]);
    vimp::WorldAssembly receiver;
    std::size_t complete = 0;
    for (const auto &chunk : chunks) {
        const auto copies = 1 + random() % 3;
        for (unsigned i = 0; i < copies; ++i) {
            const auto frame = receiver.accept(chunk);
            require(frame.has_value());
            if (*frame) {
                require((**frame).positions == truth);
                ++complete;
            }
        }
    }
    require(complete == 1);
}
} // namespace

// ROCLIC
int main(int argc, char **argv) {
    constexpr std::uint32_t first = 0x56494d50;
    std::uint32_t seed = first;
    if (argc == 2) {
        const std::string_view input(argv[1]);
        const auto result = std::from_chars(input.data(), input.data() + input.size(), seed);
        if (result.ec != std::errc{} || result.ptr != input.data() + input.size())
            return 2;
    } else if (argc != 1) {
        return 2;
    }
    const unsigned cases = argc == 2 ? 1 : 10000;
    for (unsigned n = 0; n < cases; ++n, ++seed) {
        if (n % 256 == 0)
            std::cout << "seed " << seed << " through " << seed + std::min(256u, cases - n) - 1 << '\n' << std::flush;
        try {
            exercise(seed);
        } catch (const std::exception &error) {
            std::cerr << "Reproduce with vimp-state-properties " << seed << ": " << error.what() << '\n';
            std::ofstream("state-failures.txt", std::ios::app) << seed << '\n';
            return 1;
        }
    }
    std::cout << "Verified " << cases << " generated worlds\n";
}
// ROCLIC
