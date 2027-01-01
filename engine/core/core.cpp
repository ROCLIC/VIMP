// ROCLIC
#include "engine/core/core.hpp"
#include <algorithm>
#include <condition_variable>
#include <mutex>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <stdexcept>
#include <thread>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
// ROCLIC

namespace vimp {
namespace {
// One timer per run. Never change global clock resolution or spin on the tick thread.
class TickWait {
#if defined(_WIN32) && defined(CREATE_WAITABLE_TIMER_HIGH_RESOLUTION)
    HANDLE timer_ = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                            TIMER_MODIFY_STATE | SYNCHRONIZE);
#endif
  public:
    TickWait() = default;
    TickWait(const TickWait &) = delete;
    TickWait &operator=(const TickWait &) = delete;
    ~TickWait() {
#if defined(_WIN32) && defined(CREATE_WAITABLE_TIMER_HIGH_RESOLUTION)
        if (timer_)
            CloseHandle(timer_);
#endif
    }

    void until(Clock::time_point deadline) const {
#if defined(_WIN32) && defined(CREATE_WAITABLE_TIMER_HIGH_RESOLUTION)
        if (timer_) {
            const auto left = deadline - Clock::now();
            if (left <= Clock::duration::zero())
                return;
            using TimerUnit = std::chrono::duration<LONGLONG, std::ratio<1, 10000000>>;
            LARGE_INTEGER due{};
            due.QuadPart = -std::chrono::ceil<TimerUnit>(left).count();
            if (SetWaitableTimer(timer_, &due, 0, nullptr, nullptr, FALSE)
                && WaitForSingleObject(timer_, INFINITE) == WAIT_OBJECT_0 && Clock::now() >= deadline)
                return;
        }
#endif
        std::this_thread::sleep_until(deadline);
    }
};

// Synchronous sinks can call back into the same engine before a transition completes.
struct LifecycleLogGuard {
    bool &active;
    explicit LifecycleLogGuard(bool &flag) : active(flag) { active = true; }
    ~LifecycleLogGuard() { active = false; }
};
} // namespace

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
SupervisorLease::SupervisorLease(Probe probe)
    : SupervisorLease([check = std::move(probe)](std::stop_token) { return check(); }) {}

SupervisorLease::SupervisorLease(CancellableProbe probe)
    : expiry_(probe(std::stop_token{}).time_since_epoch().count()) {
    if (!active(Clock::now()))
        throw std::invalid_argument("The supervisor lease is missing or expired");
    worker_ = std::jthread([this, check = std::move(probe)](std::stop_token stop) {
        try {
            std::mutex mutex;
            std::condition_variable_any wake;
            std::unique_lock lock(mutex);
            while (!stop.stop_requested()) {
                wake.wait_for(lock, stop, std::chrono::milliseconds(250), [] { return false; });
                if (stop.stop_requested() || !active(Clock::now()))
                    return;
                const auto next = check(stop);
                const auto now = Clock::now();
                if (stop.stop_requested() || !active(now) || next <= now)
                    break;
                expiry_.store(next.time_since_epoch().count(), std::memory_order_relaxed);
            }
        } catch (...) {
            // Fail closed on probe errors, including filesystem exceptions.
        }
        expiry_.store(Clock::duration::min().count(), std::memory_order_relaxed);
    });
}

Engine::Engine(std::shared_ptr<spdlog::logger> logger) : logger_(std::move(logger)) {
    if (!logger_)
        throw std::invalid_argument("Engine requires a logger");
}
Engine::~Engine() { shutdown(); }
void Engine::initialize() {
    if (initialized_ || running_ || loggingLifecycle_)
        throw std::logic_error("Engine already initialized or stopping");
    // Preserve the last completed run if a custom logging backend rejects startup.
    LifecycleLogGuard guard(loggingLifecycle_);
    logger_->info("[CORE] Engine initialized");
    started_ = Clock::now();
    ticks_ = 0;
    initialized_ = true;
}
void Engine::run(std::uint32_t tickRate, const std::function<void()> &tick,
                 const std::function<bool()> &shouldStop,
                 const std::function<void(const TickTiming &)> &observe,
                 const IdleTickPacing &idle) {
    if (!initialized_)
        throw std::logic_error("Engine is not initialized");
    if (running_)
        throw std::logic_error("Engine loop already running");
    if (!tick || !shouldStop)
        throw std::invalid_argument("Engine requires tick and stop callbacks");
    if (tickRate < 10 || tickRate > 240)
        throw std::invalid_argument("Invalid tick rate");
    if (idle.rateHz && (idle.rateHz < 10 || idle.rateHz >= tickRate || !idle.canIdle))
        throw std::invalid_argument("Invalid idle tick pacing");
    // Finish an in-flight tick before reporting its count, including on exceptional exit.
    struct RunGuard {
        Engine &engine;
        ~RunGuard() {
            engine.running_ = false;
            if (!engine.initialized_)
                engine.log_shutdown();
        }
    } guard{*this};
    running_ = true;
    const auto activePeriod = std::chrono::nanoseconds(1'000'000'000 / tickRate);
    const auto idlePeriod = std::chrono::nanoseconds(1'000'000'000 / std::max(1U, idle.rateHz));
    const TickWait wait;
    auto deadline = Clock::now();
    while (true) {
        const auto start = observe ? Clock::now() : Clock::time_point{};
        if (shouldStop() || !initialized_)
            break;
        const auto tickStart = observe ? Clock::now() : Clock::time_point{};
        tick();
        ++ticks_;
        if (!initialized_)
            break;
        const auto idleStart = observe && idle.rateHz ? Clock::now() : Clock::time_point{};
        const bool idling = idle.rateHz && idle.canIdle();
        if (!initialized_)
            break;
        const auto period = idling ? idlePeriod : activePeriod;
        deadline += period;
        if (observe) {
            const auto finish = Clock::now();
            const auto scheduledStart = deadline - period;
            observe({finish - start, std::max(Clock::duration::zero(), start - scheduledStart),
                     std::max(Clock::duration::zero(), finish - deadline),
                     idling ? idle.rateHz : tickRate, start, tickStart - start,
                     idle.rateHz ? finish - idleStart : Clock::duration::zero()});
            if (!initialized_)
                break;
        }
        const auto ready = Clock::now();
        if (ready >= deadline)
            deadline = ready;
        else
            wait.until(deadline);
    }
}
void Engine::shutdown() noexcept {
    if (!initialized_)
        return;
    initialized_ = false;
    if (!running_)
        log_shutdown();
}
void Engine::log_shutdown() noexcept {
    LifecycleLogGuard guard(loggingLifecycle_);
    try {
        logger_->info("[CORE] Engine stopped after {} ticks", ticks_);
    } catch (...) {
        // A failed final message must not prevent draining earlier buffered records.
    }
    try {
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
