#pragma once
#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <spdlog/logger.h>
#include <string_view>

namespace vimp {
inline constexpr std::string_view version = "0.0.1 Alpha";
using Clock = std::chrono::steady_clock;
std::shared_ptr<spdlog::logger> make_logger(std::string_view name, std::string_view level);
class Engine {
  public:
    explicit Engine(std::shared_ptr<spdlog::logger> logger);
    ~Engine();
    Engine(const Engine &) = delete;
    Engine &operator=(const Engine &) = delete;
    void initialize();
    void run(std::uint32_t tickRate, const std::function<void()> &tick,
             const std::function<bool()> &shouldStop);
    void shutdown() noexcept;
    bool initialized() const noexcept { return initialized_; }
    std::uint64_t ticks() const noexcept { return ticks_; }
    std::chrono::milliseconds uptime() const;

  private:
    std::shared_ptr<spdlog::logger> logger_;
    bool initialized_ = false;
    Clock::time_point started_{};
    std::uint64_t ticks_ = 0;
};
} // namespace vimp
