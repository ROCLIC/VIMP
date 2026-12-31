// ROCLIC
#pragma once
#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <spdlog/logger.h>
#include <string_view>
#include <vimp/version.hpp>
// ROCLIC

namespace vimp {
using Clock = std::chrono::steady_clock;
struct TickTiming {
    Clock::duration work;
    Clock::duration startDelay;
    Clock::duration finishDelay;
    std::uint32_t rateHz;
    Clock::time_point startedAt;
    Clock::duration stopCheck{};
    Clock::duration idleCheck{};
};

struct IdleTickPacing {
    std::uint32_t rateHz = 0;
    std::function<bool()> canIdle;
};

std::shared_ptr<spdlog::logger> make_logger(std::string_view name, std::string_view level);
class Engine {
  public:
    explicit Engine(std::shared_ptr<spdlog::logger> logger);
    ~Engine();
    Engine(const Engine &) = delete;
    Engine &operator=(const Engine &) = delete;
    void initialize();
    void run(std::uint32_t tickRate, const std::function<void()> &tick,
             const std::function<bool()> &shouldStop,
             const std::function<void(const TickTiming &)> &observe = {},
             const IdleTickPacing &idle = {});
    void shutdown() noexcept;
    bool initialized() const noexcept { return initialized_; }
    std::uint64_t ticks() const noexcept { return ticks_; }
    std::chrono::milliseconds uptime() const;

  private:
    std::shared_ptr<spdlog::logger> logger_;
    bool initialized_ = false;
    bool running_ = false;
    bool loggingLifecycle_ = false;
    void log_shutdown() noexcept;
    Clock::time_point started_{};
    std::uint64_t ticks_ = 0;
};
} // namespace vimp
// ROCLIC
