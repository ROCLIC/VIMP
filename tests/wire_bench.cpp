// ROCLIC
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <windows.h>
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <ctime>
#endif
#if defined(__SSE2__) || defined(_M_X64)
#include <emmintrin.h>
#endif
#include "engine/protocol/protocol.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <iostream>
#include <stdexcept>

namespace {
namespace p = vimp::protocol;
using Clock = std::chrono::steady_clock;
using Bytes = std::vector<std::uint8_t>;
void check(bool ok) {
    if (!ok)
        throw std::runtime_error("Wire benchmark invariant failed");
}
double us(Clock::time_point start) {
    return std::chrono::duration<double, std::micro>(Clock::now() - start).count();
}
double cpu() {
#ifdef _WIN32
    FILETIME created{}, exited{}, kernel{}, user{};
    check(GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user));
    const auto ticks = [](FILETIME time) {
        return (std::uint64_t{time.dwHighDateTime} << 32) | time.dwLowDateTime;
    };
    return static_cast<double>(ticks(kernel) + ticks(user)) / 10;
#else
    return 1e6 * std::clock() / CLOCKS_PER_SEC;
#endif
}

p::WorldFragment sample(bool dense) {
    p::WorldFragment packet{1, 1, 8, 0, {}};
    for (std::uint64_t i = 1; i <= 8; ++i) {
        const auto id = dense ? 0x1111111111111100ULL + i : i;
        const int coord = dense ? 0x12121212 : 0;
        packet.entities.push_back({{id, coord, coord, coord}, vimp::EntityKind::Object});
    }
    return packet;
}

void transfers(std::size_t rounds) {
    auto packet = sample(false);
    p::PreparedWorldFragment prepared(packet);
    const auto first = prepared.for_session(1);
    const Bytes retained(first.begin(), first.end());
    for (bool copy : {true, false}) {
        std::size_t bytes = 0;
        const auto start = Clock::now();
        for (std::size_t i = 0; i < rounds; ++i) {
            const auto view = prepared.for_session(i + 2);
            const auto consume = [&](std::span<const std::uint8_t> data) {
                packet.session = i + 2;
                check(p::decode(data) == p::Packet(packet));
                bytes += data.size();
            };
            if (copy)
                consume(Bytes(view.begin(), view.end()));
            else
                consume(view);
        }
        std::cout << (copy ? "owned" : "borrowed") << ',' << rounds << ','
                  << us(start) << ',' << bytes << ',' << (copy ? bytes : 0) << ",,\n";
    }
    packet.session = 1;
    check(p::decode(retained) == p::Packet(packet));
}

void distances(std::size_t rounds) {
#if defined(__SSE2__) || defined(_M_X64)
    std::array<double, 1024> x{}, y{}, scalar{}, vectorized{};
    for (std::size_t i = 0; i < x.size(); ++i) {
        x[i] = static_cast<double>(i % 32) * 1800 - 24000;
        y[i] = static_cast<double>(i / 32) * 1800 - 27000;
    }
    double baseline = 0, simd = 0;
    for (std::size_t r = 0; r < rounds; ++r) {
        const auto center = static_cast<double>(r % 1000);
        auto start = Clock::now();
#if defined(__clang__)
#pragma clang loop vectorize(disable) interleave(disable)
#elif defined(_MSC_VER)
#pragma loop(no_vector)
#elif defined(__GNUC__) && __GNUC__ >= 14
#pragma GCC novector
#endif
        for (std::size_t i = 0; i < x.size(); ++i) {
            const double dx = x[i] - center;
            scalar[i] = dx * dx + y[i] * y[i];
        }
        baseline += us(start);
        start = Clock::now();
        const auto offset = _mm_set1_pd(center);
        for (std::size_t i = 0; i < x.size(); i += 2) {
            const auto dx = _mm_sub_pd(_mm_loadu_pd(&x[i]), offset);
            const auto dy = _mm_loadu_pd(&y[i]);
            _mm_storeu_pd(&vectorized[i], _mm_add_pd(_mm_mul_pd(dx, dx), _mm_mul_pd(dy, dy)));
        }
        simd += us(start);
        check(vectorized == scalar);
    }
    std::cout << "portable," << rounds << ',' << baseline << ",,,,\nsse2," << rounds << ','
              << simd << ",,,,\n";
#else
    (void)rounds;
    std::cout << "unsupported_sse2,,,,,,\n";
#endif
}

// ROCLIC
class Loopback {
#ifdef _WIN32
    SOCKET fd = INVALID_SOCKET;
#else
    int fd = -1;
#endif
    sockaddr_in address{};
  public:
    Loopback() {
#ifdef _WIN32
        WSADATA info{};
        check(WSAStartup(MAKEWORD(2, 2), &info) == 0);
#endif
        fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        check(bind(fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)) == 0);
#ifdef _WIN32
        int length = sizeof(address);
        const DWORD timeout = 1000;
#else
        socklen_t length = sizeof(address);
        const timeval timeout{1, 0};
#endif
        check(getsockname(fd, reinterpret_cast<sockaddr *>(&address), &length) == 0);
        check(setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char *>(&timeout),
                         sizeof(timeout)) == 0);
        check(connect(fd, reinterpret_cast<sockaddr *>(&address), length) == 0);
    }
    ~Loopback() {
#ifdef _WIN32
        closesocket(fd);
        WSACleanup();
#else
        close(fd);
#endif
    }
    void verify(std::span<const std::uint8_t> wire, const p::WorldFragment &expected, bool adaptive) {
        std::array<std::uint8_t, 256> data{};
        const auto size = static_cast<int>(wire.size());
        check(send(fd, reinterpret_cast<const char *>(wire.data()), size, 0) == size);
        check(recv(fd, reinterpret_cast<char *>(data.data()), 256, 0) == size);
        check(p::decode(std::span(data).first(wire.size()), adaptive) == p::Packet(expected));
    }
};

void network(Loopback &loop, bool dense, bool adaptive, std::size_t rounds) {
    auto packet = sample(dense);
    std::vector<double> latency;
    latency.reserve(rounds);
    std::size_t bytes = 0;
    const auto beginCpu = cpu();
    const auto begin = Clock::now();
    for (std::size_t i = 1; i <= rounds; ++i) {
        packet.sequence = i;
        const auto start = Clock::now();
        p::PreparedWorldFragment prepared(packet);
        const auto wire = prepared.for_session(1, adaptive);
        check(wire.size() <= prepared.size());
        bytes += wire.size();
        loop.verify(wire, packet, adaptive);
        latency.push_back(us(start));
    }
    const auto elapsed = us(begin), cpuUs = cpu() - beginCpu;
    std::ranges::sort(latency);
    std::cout << (dense ? "dense" : "zero") << (adaptive ? "_adaptive" : "_plain")
              << ',' << rounds << ',' << elapsed << ',' << bytes << ",," << cpuUs
              << ',' << latency[(rounds * 95 - 1) / 100] << '\n';
}
} // namespace

int main(int argc, char **) {
    std::cout << "mode,rounds,wall_us,bytes,copied_bytes,cpu_us,p95_us\n";
    transfers(argc > 1 ? 100 : 200000);
    distances(argc > 1 ? 16 : 10000);
    Loopback loop;
    for (bool dense : {false, true})
        for (bool adaptive : {false, true})
            network(loop, dense, adaptive, argc > 1 ? 32 : 30000);
}
// ROCLIC
