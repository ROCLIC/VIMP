// ROCLIC
#pragma once
#include <chrono>
#include <cmath>
#include <cstdint>
#include <optional>

namespace vimp {
struct ProcessUsage {
    std::uint64_t cycles{};
    std::uint64_t resident{};
    std::optional<double> cpuMs;
    std::optional<std::uint64_t> peakResidentBytes;
};

ProcessUsage process_usage();

// ROCLIC
// CPU is measured in logical cores. The first or an invalid interval has no value.
class CpuMeter {
  public:
    using Clock = std::chrono::steady_clock;
    std::optional<double> observe(Clock::time_point now, std::optional<double> cpuMs) {
        const auto elapsed = std::chrono::duration<double, std::milli>(now - at_).count();
        std::optional<double> result;
        if (cpuMs && (!std::isfinite(*cpuMs) || *cpuMs < 0))
            cpuMs.reset();
        if (cpuMs && previous_ && *cpuMs >= *previous_ && elapsed > 0)
            result = (*cpuMs - *previous_) / elapsed;
        if (result && !std::isfinite(*result)) {
            result.reset();
            cpuMs.reset();
        }
        previous_ = cpuMs;
        at_ = now;
        return result;
    }

  private:
    Clock::time_point at_{};
    std::optional<double> previous_;
};
} // namespace vimp
// ROCLIC
