// ROCLIC
#include "engine/voice/codec.hpp"
#include <chrono>
#include <cmath>
#include <fstream>
#include <string_view>
#include <iostream>

int main(int argc, char **argv) {
    using namespace vimp::voice;
    if (argc == 2 && std::string_view(argv[1]) == "--probe-frame") {
        Pcm tone{};
        for (std::size_t i = 0; i < tone.size(); ++i)
            tone[i] = static_cast<std::int16_t>(12000 * std::sin(0.35 * static_cast<double>(i)));
        const auto bytes = Encoder().compress(tone);
        if (!Decoder().expand(bytes))
            return 2;
        for (auto byte : bytes)
            std::cout << static_cast<unsigned>(byte) << ' ';
        return 0;
    }
    if (argc != 2)
        return 1;
    std::ifstream input(argv[1], std::ios::binary);
    Pcm frame;
    std::vector<Pcm> source;
    while (input.read(reinterpret_cast<char *>(frame.data()), sizeof(frame))) {
        if (source.size() >= 6000)
            return 1;
        source.push_back(frame);
    }
    if (source.size() < 100)
        return 1;
    std::cout << "target_bps,frames,payload_bps,vimp_bps,delay_samples,snr_db,codec_us_per_frame\n";
    // ROCLIC
    for (int rate : {8000, 16000, 24000, 32000, 48000}) {
        Encoder encoder(rate);
        Decoder decoder;
        std::vector<std::int16_t> result;
        result.reserve(source.size() * frame.size());
        std::size_t bytes = 0;
        const auto start = std::chrono::steady_clock::now();
        for (const auto &samples : source) {
            const auto data = encoder.compress(samples);
            bytes += data.size();
            const auto pcm = decoder.expand(data);
            if (!pcm)
                return 2;
            result.insert(result.end(), pcm->begin(), pcm->end());
        }
        const auto elapsed = std::chrono::duration<double, std::micro>(
            std::chrono::steady_clock::now() - start).count();
        const auto delay = static_cast<std::size_t>(encoder.delay());
        double power = 0, noise = 0;
        for (std::size_t i = 0; i + delay < result.size(); ++i) {
            const double expected = source[i / frame.size()][i % frame.size()];
            const double delta = expected - result[i + delay];
            power += expected * expected;
            noise += delta * delta;
        }
        if (noise <= 0 || power <= 0)
            return 3;
        const auto count = static_cast<double>(source.size());
        const auto bps = static_cast<double>(bytes) * 800 / count;
        std::cout << rate << ',' << source.size() << ',' << bps << ',' << bps + 13600 << ','
                  << delay << ',' << 10 * std::log10(power / noise) << ',' << elapsed / count << '\n';
    }
}
// ROCLIC
