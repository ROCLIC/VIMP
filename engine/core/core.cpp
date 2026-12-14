// ROCLIC
#include "engine/core/core.hpp"
#include <algorithm>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <stdexcept>
#include <thread>
// ROCLIC

namespace vimp {
std::shared_ptr<spdlog::logger> make_logger(std::string_view name, std::string_view level) {
    const auto parsed = spdlog::level::from_str(std::string(level));
    if (parsed == spdlog::level::off && level != "off")
        throw std::invalid_argument("Unsupported log level");
    auto sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
    auto logger = std::make_shared<spdlog::logger>(std::string(name), std::move(sink));
    logger->set_pattern("[%H:%M:%S.%e] [%l] %v");
    logger->set_level(parsed);
    logger->flush_on(spdlog::level::info);
    return logger;
}
Engine::Engine(std::shared_ptr<spdlog::logger> logger) : logger_(std::move(logger)) {
    if (!logger_)
        throw std::invalid_argument("Engine requires a logger");
}
Engine::~Engine() { shutdown(); }
void Engine::initialize() {
    if (initialized_)
        throw std::logic_error("Engine already initialized");
    started_ = Clock::now();
    ticks_ = 0;
    initialized_ = true;
    logger_->info("[CORE] Engine initialized");
}
void Engine::run(std::uint32_t tickRate, const std::function<void()> &tick,
                 const std::function<bool()> &shouldStop,
                 const std::function<void(const TickTiming &)> &observe,
                 const IdleTickPacing &idle) {
    if (!initialized_)
        throw std::logic_error("Engine is not initialized");
    if (tickRate < 10 || tickRate > 240)
        throw std::invalid_argument("Invalid tick rate");
    if (idle.rateHz && (idle.rateHz < 10 || idle.rateHz >= tickRate || !idle.canIdle))
        throw std::invalid_argument("Invalid idle tick pacing");
    const auto activePeriod = std::chrono::nanoseconds(1'000'000'000 / tickRate);
    const auto idlePeriod = std::chrono::nanoseconds(1'000'000'000 / std::max(1U, idle.rateHz));
    auto deadline = Clock::now();
    while (true) {
        const auto start = observe ? Clock::now() : Clock::time_point{};
        if (shouldStop())
            break;
        tick();
        ++ticks_;
        const bool idling = idle.rateHz && idle.canIdle();
        const auto period = idling ? idlePeriod : activePeriod;
        deadline += period;
        if (observe) {
            const auto finish = Clock::now();
            const auto scheduledStart = deadline - period;
            observe({finish - start, std::max(Clock::duration::zero(), start - scheduledStart),
                     std::max(Clock::duration::zero(), finish - deadline),
                     idling ? idle.rateHz : tickRate, start});
        }
        if (deadline < Clock::now())
            deadline = Clock::now();
        std::this_thread::sleep_until(deadline);
    }
}
void Engine::shutdown() noexcept {
    if (!initialized_)
        return;
    initialized_ = false;
    try {
        logger_->info("[CORE] Engine stopped after {} ticks", ticks_);
        logger_->flush();
    } catch (...) { /* Destruction must not propagate sink failures. */
    }
}
std::chrono::milliseconds Engine::uptime() const {
    if (!initialized_)
        return std::chrono::milliseconds::zero();
    return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - started_);
}
} // namespace vimp
// ROCLIC
