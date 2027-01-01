// ROCLIC
#include "adapters/mock/mock_game_adapter.hpp"
#include "engine/core/config.hpp"
#include "engine/core/core.hpp"
#include "engine/core/process_usage.hpp"
#include "engine/networking/ping_tracker.hpp"
#include "engine/networking/clock_offset.hpp"
#include "engine/networking/runtime.hpp"
#include <gtest/gtest.h>
#include <spdlog/async.h>
#include <spdlog/sinks/base_sink.h>
#include <spdlog/sinks/callback_sink.h>
#include <condition_variable>
#include <future>
#include <limits>
#include <random>
#include <thread>
// ROCLIC

TEST(Core, ProcessCpuUsesIndependentIntervalsAndRejectsMissingCounters) {
    vimp::CpuMeter meter;
    const vimp::Clock::time_point start{};
    using namespace std::chrono_literals;
    EXPECT_FALSE(meter.observe(start, 10));
    EXPECT_EQ(meter.observe(start + 500ms, 760), 1.5);
    EXPECT_FALSE(meter.observe(start + 500ms, 770));
    EXPECT_FALSE(meter.observe(start + 1s, 0));
    EXPECT_FALSE(meter.observe(start + 2s, std::nullopt));
    EXPECT_FALSE(meter.observe(start + 3s, 100));
    EXPECT_EQ(meter.observe(start + 4s, 100), 0.0);
    vimp::CpuMeter restarted;
    EXPECT_FALSE(restarted.observe(start + 5s, 1200));
}

TEST(Core, RejectsInvalidCpuCountersAndRecoversWithoutFalseSpikes) {
    using namespace std::chrono_literals;
    const auto t = vimp::Clock::time_point{};
    for (const double invalid : {-1.0, std::numeric_limits<double>::infinity(),
                                 -std::numeric_limits<double>::infinity(),
                                 std::numeric_limits<double>::quiet_NaN()}) {
        vimp::CpuMeter meter;
        EXPECT_FALSE(meter.observe(t, 0));
        EXPECT_FALSE(meter.observe(t + 1s, invalid));
        EXPECT_FALSE(meter.observe(t + 2s, 1000));
        EXPECT_EQ(meter.observe(t + 3s, 1250), 0.25);
    }
    vimp::CpuMeter overflow;
    EXPECT_FALSE(overflow.observe(t, 0));
    EXPECT_FALSE(overflow.observe(t + 1us, std::numeric_limits<double>::max()));
}

TEST(Core, InitializationLoopAndShutdown) {
    vimp::Engine engine(vimp::make_logger("core-test", "off"));
    EXPECT_FALSE(engine.initialized());
    EXPECT_THROW(engine.run(30, [] {}, [] { return true; }), std::logic_error);
    engine.initialize();
    EXPECT_TRUE(engine.initialized());
    EXPECT_THROW(engine.initialize(), std::logic_error);
    unsigned count = 0;
    engine.run(240, [&] { ++count; }, [&] { return count == 3; });
    EXPECT_EQ(engine.ticks(), 3);
    EXPECT_GE(engine.uptime().count(), 0);
    engine.shutdown();
    engine.shutdown();
    EXPECT_FALSE(engine.initialized());
}
TEST(Core, ShutdownFromCallbacksStopsAtTheCurrentBoundary) {
    for (int phase = 0; phase < 4; ++phase) {
        SCOPED_TRACE(phase);
        vimp::Engine engine(vimp::make_logger("stop-test", "off"));
        engine.initialize();
        unsigned calls = 0;
        const auto visit = [&](int step) {
            ++calls;
            if (phase == step)
                engine.shutdown();
        };
        engine.run(240, [&] { visit(1); }, [&] {
            visit(0);
            return calls > 4;
        }, [&](const auto &) { visit(3); }, {120, [&] {
            visit(2);
            return true;
        }});
        EXPECT_EQ(calls, static_cast<unsigned>(phase + 1));
        EXPECT_EQ(engine.ticks(), phase == 0 ? 0u : 1u);
        EXPECT_FALSE(engine.initialized());
        engine.initialize();
        EXPECT_EQ(engine.ticks(), 0u);
    }
}

TEST(Core, RejectsNestedRunsAndReleasesOwnershipAfterExceptions) {
    vimp::Engine engine(vimp::make_logger("nested-test", "off"));
    engine.initialize();
    EXPECT_THROW(engine.run(30, {}, [] { return true; }), std::invalid_argument);
    EXPECT_THROW(engine.run(30, [] {}, {}), std::invalid_argument);
    EXPECT_THROW(engine.run(30, [&] {
        EXPECT_THROW(engine.run(30, [] {}, [] { return true; }), std::logic_error);
        throw std::runtime_error("tick failed");
    }, [] { return false; }), std::runtime_error);
    EXPECT_TRUE(engine.initialized());
    EXPECT_EQ(engine.ticks(), 0u);
    engine.run(30, [&] {
        engine.shutdown();
        EXPECT_THROW(engine.initialize(), std::logic_error);
    }, [&] { return engine.ticks() > 0; });
    EXPECT_EQ(engine.ticks(), 1u);
    EXPECT_FALSE(engine.initialized());
}

TEST(Core, CallbackFailuresReleaseTheRunAndKeepCompletedTicks) {
    for (int failure = 0; failure != 4; ++failure) {
        for (bool stopFirst : {false, true}) {
            SCOPED_TRACE(failure);
            SCOPED_TRACE(stopFirst);
            vimp::Engine engine(vimp::make_logger("callback-test", "off"));
            engine.initialize();
            const auto visit = [&](int phase) {
                if (phase != failure)
                    return;
                if (stopFirst)
                    engine.shutdown();
                throw std::runtime_error("callback failed");
            };
            EXPECT_THROW(engine.run(240, [&] { visit(1); }, [&] {
                visit(0);
                return engine.ticks() > 0;
            }, [&](const auto &) { visit(3); }, {120, [&] {
                visit(2);
                return true;
            }}), std::runtime_error);
            EXPECT_EQ(engine.ticks(), failure >= 2 ? 1u : 0u);
            EXPECT_EQ(engine.initialized(), !stopFirst);
            if (stopFirst)
                engine.initialize();
            const auto before = engine.ticks();
            engine.run(240, [] {}, [&] { return engine.ticks() > before; });
            EXPECT_EQ(engine.ticks(), before + 1);
        }
    }
}

TEST(Core, FailedLoggerPreservesLastRunAndAllowsCleanRestart) {
    bool reject = false;
    auto sink = std::make_shared<spdlog::sinks::callback_sink_mt>([&](const auto &) {
        if (reject)
            throw std::runtime_error("sink offline");
    });
    auto logger = std::make_shared<spdlog::logger>("sink-test", sink);
    logger->set_error_handler([](const auto &) { throw std::runtime_error("log failed"); });
    vimp::Engine engine(logger);
    engine.initialize();
    engine.run(240, [&] { reject = true; engine.shutdown(); }, [] { return false; });
    EXPECT_THROW(engine.initialize(), std::runtime_error);
    EXPECT_FALSE(engine.initialized());
    EXPECT_EQ(engine.ticks(), 1u);
    reject = false;
    engine.initialize();
    EXPECT_EQ(engine.ticks(), 0u);
}

TEST(Core, LifecycleLoggingCannotReenterInitialization) {
    vimp::Engine *target = nullptr;
    unsigned attempts = 0;
    bool nested = false;
    // A non-locking sink makes accidental recursion observable without hanging the test.
    auto sink = std::make_shared<spdlog::sinks::callback_sink_st>([&](const auto &) {
        if (nested)
            return;
        nested = true;
        ++attempts;
        EXPECT_THROW(target->initialize(), std::logic_error);
        nested = false;
    });
    vimp::Engine engine(std::make_shared<spdlog::logger>("lifecycle", sink));
    target = &engine;
    engine.initialize();
    engine.run(240, [&] { engine.shutdown(); }, [] { return false; });
    EXPECT_FALSE(engine.initialized());
    EXPECT_EQ(engine.ticks(), 1u);
    if (!engine.initialized()) {
        engine.initialize();
        engine.shutdown();
    }
    EXPECT_FALSE(engine.initialized());
    EXPECT_EQ(attempts, 4u);
}

TEST(Core, RepeatedSinkFailuresStillFlushAndRecover) {
    struct UnavailableSink final : spdlog::sinks::base_sink<std::mutex> {
        unsigned flushes = 0;
        bool offline = false;
        void sink_it_(const spdlog::details::log_msg &) override {
            if (offline)
                throw std::runtime_error("offline");
        }
        void flush_() override { ++flushes; }
    };
    auto sink = std::make_shared<UnavailableSink>();
    auto logger = std::make_shared<spdlog::logger>("recover", sink);
    logger->set_error_handler([](const auto &) { throw std::runtime_error("delivery failed"); });
    vimp::Engine engine(logger);
    for (unsigned i = 0; i < 1000; ++i) {
        engine.initialize();
        sink->offline = true;
        engine.shutdown();
        ASSERT_EQ(sink->flushes, i + 1);
        EXPECT_THROW(engine.initialize(), std::runtime_error);
        ASSERT_FALSE(engine.initialized());
        sink->offline = false;
    }
    engine.initialize();
    engine.shutdown();
    EXPECT_EQ(sink->flushes, 1001u);
}

TEST(Core, AccountsForStopAndIdleChecksInsideTheSameTick) {
    using namespace std::chrono_literals;
    vimp::Engine engine(vimp::make_logger("timing", "off"));
    engine.initialize();
    unsigned observations = 0;
    engine.run(240, [] { std::this_thread::sleep_for(2ms); }, [&] {
        if (observations)
            return true;
        std::this_thread::sleep_for(8ms);
        return false;
    }, [&](const vimp::TickTiming &sample) {
        ++observations;
        EXPECT_GE(sample.stopCheck, 8ms);
        EXPECT_GE(sample.idleCheck, 4ms);
        EXPECT_GE(sample.work, sample.stopCheck + sample.idleCheck + 2ms);
        EXPECT_GT(sample.finishDelay, 0ms);
    }, {120, [] {
        std::this_thread::sleep_for(4ms);
        return true;
    }});
    EXPECT_EQ(observations, 1u);
    engine.run(240, [] {}, [&] { return observations == 2; }, [&](const auto &sample) {
        ++observations;
        EXPECT_EQ(sample.idleCheck, vimp::Clock::duration::zero());
        EXPECT_LE(sample.stopCheck, sample.work);
    });
    EXPECT_EQ(observations, 2u);
}

TEST(Core, SupervisorChecksNeverWaitForAStalledRead) {
    using namespace std::chrono_literals;
    std::promise<void> started, release;
    auto blocked = release.get_future();
    auto entered = started.get_future();
    const auto expiry = vimp::Clock::now() + 15s;
    vimp::SupervisorLease lease([&, first = true]() mutable {
        if (!first) {
            started.set_value();
            blocked.wait_for(3s);
        }
        first = false;
        return expiry;
    });
    EXPECT_EQ(entered.wait_for(2s), std::future_status::ready);
    const auto start = vimp::Clock::now();
    EXPECT_TRUE(lease.active(start));
    EXPECT_FALSE(lease.active(expiry));
    EXPECT_LT(vimp::Clock::now() - start, 500ms);
    release.set_value();
}

TEST(Core, SaturatedLogQueueDrainsInOrderThroughShutdown) {
    using namespace std::chrono_literals;
    std::promise<void> started, resume;
    auto entered = started.get_future();
    auto release = resume.get_future();
    std::vector<std::string> records;
    auto sink = std::make_shared<spdlog::sinks::callback_sink_mt>([&](const auto &message) {
        if (records.empty()) {
            started.set_value();
            release.wait_for(5s);
        }
        records.emplace_back(message.payload.data(), message.payload.size());
    });
    auto pool = std::make_shared<spdlog::details::thread_pool>(8, 1);
    auto logger = std::make_shared<spdlog::async_logger>(
        "queue-test", sink, pool, spdlog::async_overflow_policy::block);
    auto producer = std::async(std::launch::async, [logger] {
        vimp::Engine engine(logger);
        engine.initialize();
        for (int i = 0; i < 128; ++i)
            logger->info("record {}", i);
        engine.shutdown();
    });
    EXPECT_EQ(entered.wait_for(2s), std::future_status::ready);
    const auto limit = vimp::Clock::now() + 1s;
    while (pool->queue_size() < 8 && vimp::Clock::now() < limit)
        std::this_thread::sleep_for(1ms);
    EXPECT_EQ(pool->queue_size(), 8u);
    EXPECT_EQ(producer.wait_for(0ms), std::future_status::timeout);
    resume.set_value();
    producer.get();
    pool.reset();
    ASSERT_EQ(records.size(), 130u);
    EXPECT_EQ(records.front(), "[CORE] Engine initialized");
    for (int i = 0; i < 128; ++i)
        EXPECT_EQ(records[static_cast<std::size_t>(i) + 1], "record " + std::to_string(i));
    EXPECT_EQ(records.back(), "[CORE] Engine stopped after 0 ticks");
}

TEST(Core, SupervisorShutdownCancelsPendingCooperativeProbe) {
    using namespace std::chrono_literals;
    std::promise<void> started;
    auto pending = started.get_future();
    bool cancelled = false;
    {
        vimp::SupervisorLease lease([&](std::stop_token stop) {
            if (!stop.stop_possible())
                return vimp::Clock::now() + 15s;
            std::mutex mutex;
            std::condition_variable_any signal;
            std::unique_lock lock(mutex);
            started.set_value();
            signal.wait_for(lock, stop, 5s, [] { return false; });
            cancelled = stop.stop_requested();
            return vimp::Clock::time_point::min();
        });
        ASSERT_EQ(pending.wait_for(3s), std::future_status::ready);
    }
    EXPECT_TRUE(cancelled);
}

TEST(Core, SupervisorFailsClosedOnExpiryOrReadFailure) {
    using namespace std::chrono_literals;
    EXPECT_THROW(vimp::SupervisorLease([] { return vimp::Clock::time_point::min(); }),
                 std::invalid_argument);
    for (bool throws : {false, true}) {
        vimp::SupervisorLease lease([throws, count = 0]() mutable {
            if (++count == 1)
                return vimp::Clock::now() + 15s;
            if (throws)
                throw std::runtime_error("probe failed");
            return vimp::Clock::time_point::min();
        });
        const auto deadline = vimp::Clock::now() + 2s;
        while (lease.active(vimp::Clock::now()) && vimp::Clock::now() < deadline)
            std::this_thread::sleep_for(5ms);
        EXPECT_FALSE(lease.active(vimp::Clock::now()));
    }
}

TEST(Core, InvalidTickRate) {
    vimp::Engine engine(vimp::make_logger("core-test", "off"));
    engine.initialize();
    EXPECT_THROW(engine.run(0, [] {}, [] { return true; }), std::invalid_argument);
    EXPECT_THROW(engine.run(30, [] {}, [] { return true; }, {}, {9, [] { return true; }}),
                 std::invalid_argument);
    EXPECT_THROW(engine.run(30, [] {}, [] { return true; }, {}, {30, [] { return true; }}),
                 std::invalid_argument);
}
TEST(Core, SwitchesBetweenBoundedActiveAndIdleTickRates) {
    vimp::Engine engine(vimp::make_logger("adaptive-timing-test", "off"));
    engine.initialize();
    unsigned ticks = 0;
    std::vector<std::uint32_t> rates;
    engine.run(40, [&] { ++ticks; }, [&] { return ticks == 5; },
               [&](const auto &sample) { rates.push_back(sample.rateHz); },
               {20, [&] { return ticks == 1 || ticks >= 4; }});
    EXPECT_EQ(rates, (std::vector<std::uint32_t>{20, 40, 40, 20, 20}));
}
TEST(Core, WaitsForAbsoluteDeadlinesAcrossRateChanges) {
    vimp::Engine engine(vimp::make_logger("clock-test", "off"));
    engine.initialize();
    std::vector<vimp::TickTiming> samples;
    engine.run(120, [] {}, [&] { return samples.size() == 12; },
               [&](const auto &sample) { samples.push_back(sample); },
               {30, [&] { return samples.size() % 2 == 0; }});
    ASSERT_EQ(samples.size(), 12u);
    auto deadline = samples.front().startedAt - samples.front().startDelay;
    for (const auto &sample : samples) {
        EXPECT_GE(sample.startedAt, deadline);
        deadline += std::chrono::nanoseconds(1'000'000'000 / sample.rateHz);
    }
}

TEST(Core, ReportsFullTickAndMissAgainstUnclampedDeadline) {
    using namespace std::chrono_literals;
    vimp::Engine engine(vimp::make_logger("timing-test", "off"));
    engine.initialize();
    unsigned ticks = 0;
    unsigned reports = 0;
    engine.run(240, [&] {
        std::this_thread::sleep_for(12ms);
        ++ticks;
    }, [&] { return ticks == 2; }, [&](const vimp::TickTiming &sample) {
        ++reports;
        EXPECT_GE(sample.work, 12ms);
        EXPECT_GE(sample.startDelay, vimp::Clock::duration::zero());
        EXPECT_GT(sample.finishDelay, 0ms);
    });
    EXPECT_EQ(reports, 2U);
    EXPECT_EQ(engine.ticks(), 2U);
}
TEST(Config, LoadsExampleAndDefaults) {
    const auto config =
        vimp::ServerConfig::load(std::filesystem::path(VIMP_SOURCE_DIR) / "configs/server.json");
    EXPECT_EQ(config.port, 30120);
    EXPECT_EQ(config.host, "127.0.0.1");
    EXPECT_EQ(config.maxPlayers, 32);
    EXPECT_EQ(config.tickRate, 30);
    EXPECT_EQ(config.idleTickRate, 0);
    EXPECT_EQ(config.snapshotRateHz, 10);
    EXPECT_EQ(config.worldBytesPerSecond, 0U);
    EXPECT_EQ(vimp::ServerConfig::parse("{}").port, 30120);
    EXPECT_EQ(vimp::ServerConfig::parse(R"({"idleTickRate":15,"snapshotRateHz":15})").idleTickRate,
              15U);
    EXPECT_EQ(vimp::ServerConfig::parse(R"({"worldBytesPerSecond":2048})").worldBytesPerSecond, 2048U);
}
TEST(Config, GeneratedSettingsFollowDeclaredBounds) {
    std::mt19937 generator(18024);
    struct Range {
        const char *key;
        unsigned low, high;
    };
    for (const auto [key, low, high] : {Range{"port", 1, 65535}, Range{"maxPlayers", 1, 1024},
                                        Range{"tickRate", 10, 240}, Range{"interestRadius", 0, 5000}}) {
        const std::string start = std::string("{\"") + key + "\":";
        for (unsigned i = 0; i < 256; ++i) {
            const auto value = low + generator() % (high - low + 1);
            const auto valid = start + std::to_string(value) + "}";
            EXPECT_NO_THROW(vimp::ServerConfig::parse(valid));
            const auto above = start + std::to_string(high + 1 + generator() % 1000) + "}";
            EXPECT_THROW(vimp::ServerConfig::parse(above), std::invalid_argument);
            EXPECT_THROW(vimp::ServerConfig::parse(start + "false}"), std::invalid_argument);
            EXPECT_THROW(vimp::ServerConfig::parse(valid.substr(0, valid.size() - 1) + "," +
                                                    valid.substr(1)), std::invalid_argument);
        }
    }
}

TEST(Config, RejectsBadValuesAndTypes) {
    for (const auto *text : {R"({"port":0})",
                             R"({"port":65536})",
                             R"({"port":-1})",
                             R"({"port":1.5})",
                             R"({"port":true})",
                             R"({"maxPlayers":0})",
                             R"({"maxPlayers":1025})",
                             R"({"tickRate":0})",
                             R"({"tickRate":241})",
                             R"({"idleTickRate":9})",
                             R"({"idleTickRate":30})",
                             R"({"idleTickRate":10,"snapshotRateHz":11})",
                             R"({"snapshotRateHz":0})",
                             R"({"snapshotRateHz":21})",
                             R"({"snapshotRateHz":4.5})",
                             R"({"tickRate":10,"snapshotRateHz":11})",
                             R"({"logLevel":"verbose"})",
                             R"({"serverName":""})",
                             R"({"serverName":12})",
                             R"({"host":"localhost"})",
                             R"({"host":"999.1.1.1"})",
                             R"({"heartbeatIntervalMs":99})",
                             R"({"clientTimeoutMs":2000})",
                             R"({"handshakeTimeoutMs":0})",
                             R"({"maxMessagesPerSecond":3})",
                             R"({"maxBytesPerSecond":255})",
                             R"({"worldBytesPerSecond":2047})",
                             R"({"worldBytesPerSecond":1048577})",
                             R"({"unknown":1})",
                             R"({"port":1,"port":2})",
                             "[]",
                             "null",
                             "{"}) {
        SCOPED_TRACE(text);
        EXPECT_THROW(vimp::ServerConfig::parse(text), std::exception);
    }
}
TEST(Config, ValidatesOptionalInterestRadius) {
    EXPECT_EQ(vimp::ServerConfig::parse("{}").interestRadius, 0U);
    EXPECT_EQ(vimp::ServerConfig::parse(R"({"interestRadius":250})").interestRadius, 250U);
    for (const auto invalid : {R"({"interestRadius":5001})", R"({"interestRadius":-1})",
                               R"({"interestRadius":0.5})", R"({"interestRadius":"250"})"})
        EXPECT_THROW(vimp::ServerConfig::parse(invalid), std::invalid_argument);
}
TEST(Config, AcceptsOnlyBoundedResourceBudgets) {
    const auto cfg = vimp::ServerConfig::parse(
        R"({"resourceBudgets":{"dock":{"heapKiB":512,"instructionBlocks":2,"cpuUnitsPerTick":4000}}})");
    const auto &limit = cfg.resourceBudgets.at("dock");
    EXPECT_EQ(limit.heapKiB, 512u);
    EXPECT_EQ(limit.instructionBlocks, 2u);
    EXPECT_EQ(limit.cpuUnitsPerTick, 4000u);
    for (auto row : {R"({})", R"({"heapKiB":511})", R"({"heapKiB":2049})",
                     R"({"instructionBlocks":0})", R"({"instructionBlocks":26})",
                     R"({"cpuUnitsPerTick":-1})", R"({"heapKiB":4294967808})", R"({"heap":1})"})
        EXPECT_THROW(vimp::ServerConfig::parse(std::string(R"({"resourceBudgets":{"dock":)") + row + "}}"),
                     std::invalid_argument);
}

TEST(Config, ValidatesOptionalResourceProfilingInterval) {
    EXPECT_EQ(vimp::ServerConfig::parse("{}").resourceProfileIntervalMs, 0U);
    EXPECT_EQ(vimp::ServerConfig::parse(R"({"resourceProfileIntervalMs":1000})")
                  .resourceProfileIntervalMs, 1000U);
    for (const auto invalid : {R"({"resourceProfileIntervalMs":999})",
                               R"({"resourceProfileIntervalMs":60001})",
                               R"({"resourceProfileIntervalMs":"1000"})"})
        EXPECT_THROW(vimp::ServerConfig::parse(invalid), std::invalid_argument);
}
TEST(Config, ValidatesAnOptionalResourceStartupList) {
    EXPECT_FALSE(vimp::ServerConfig::parse("{}").startResources);
    const auto empty = vimp::ServerConfig::parse(R"({"startResources":[]})");
    ASSERT_TRUE(empty.startResources);
    EXPECT_TRUE(empty.startResources->empty());
    const auto selection = vimp::ServerConfig::parse(R"({"startResources":["port-light","base"]})");
    EXPECT_EQ(selection.startResources, (std::vector<std::string>{"port-light", "base"}));
    for (const auto *text :
         {R"({"startResources":null})", R"({"startResources":"base"})",
          R"({"startResources":["../base"]})", R"({"startResources":[1]})",
          R"({"startResources":["base","base"]})", R"({"startResources":[],"startResources":[]})",
          R"({"startResources":["a","b","c","d","e","f","g","h","i"]})"}) {
        SCOPED_TRACE(text);
        EXPECT_THROW(vimp::ServerConfig::parse(text), std::invalid_argument);
    }
}
TEST(Config, RejectsOversizedAndMissingFiles) {
    EXPECT_THROW(vimp::ServerConfig::parse(std::string(16385, ' ')), std::invalid_argument);
    EXPECT_THROW(vimp::ServerConfig::load("does-not-exist-vimp.json"), std::runtime_error);
}
TEST(Config, KeepsTypedSettingsScopedToEachResource) {
    const auto config = vimp::ServerConfig::parse(R"({"resourceSettings":{
        "first":{"height":4.25,"announce":false,"title":"Harbor"},"second":{"height":2}
    }})");
    const auto &settings = config.resourceSettings;
    EXPECT_EQ(std::get<double>(settings.at("first").at("height")), 4.25);
    EXPECT_FALSE(std::get<bool>(settings.at("first").at("announce")));
    EXPECT_EQ(std::get<std::string>(settings.at("first").at("title")), "Harbor");
    EXPECT_EQ(std::get<double>(settings.at("second").at("height")), 2);
    for (const auto *text :
         {R"({"resourceSettings":[]})", R"({"resourceSettings":{"A":{"height":1}}})",
          R"({"resourceSettings":{"first":{"A":true}}})",
          R"({"resourceSettings":{"first":{"height":null}}})",
          R"({"resourceSettings":{"first":{"height":{}}}})",
          R"({"resourceSettings":{"first":{"height":1,"height":2}}})",
          R"({"resourceSettings":{"first":{},"first":{}}})"}) {
        SCOPED_TRACE(text);
        EXPECT_THROW(vimp::ServerConfig::parse(text), std::invalid_argument);
    }
}
TEST(Config, ValidatesCanonicalIpv4) {
    EXPECT_TRUE(vimp::is_ipv4("127.0.0.1"));
    EXPECT_TRUE(vimp::is_ipv4("0.0.0.0"));
    for (const auto *ip :
         {"", "1.2.3", "1.2.3.4.5", "01.2.3.4", "1.2.3.256", "-1.2.3.4", "1.2.3.4:10"})
        EXPECT_FALSE(vimp::is_ipv4(ip));
}
TEST(Adapter, EntityUpdatesAndEventsAreReal) {
    vimp::MockGameAdapter adapter;
    EXPECT_THROW(adapter.entities(), std::logic_error);
    adapter.initialize();
    EXPECT_EQ(adapter.entities().size(), 1);
    EXPECT_TRUE(adapter.update_entity(1, {1, 2, 3}));
    EXPECT_EQ(adapter.position(1), (vimp::Position{1, 2, 3}));
    const vimp::GameEvent event{1, {4, 5, 6}};
    adapter.process_events({&event, 1});
    EXPECT_EQ(adapter.position(1), (vimp::Position{4, 5, 6}));
    EXPECT_FALSE(adapter.position(2));
    EXPECT_FALSE(adapter.update_entity(2, {}));
    EXPECT_THROW(adapter.update_entity(1, {std::numeric_limits<double>::infinity(), 0, 0}),
                 std::invalid_argument);
    adapter.shutdown();
    EXPECT_THROW(adapter.position(1), std::logic_error);
}
TEST(Adapter, RejectsAnInvalidEventBatchBeforeMovingAnyActor) {
    vimp::MockGameAdapter adapter;
    adapter.initialize();
    std::vector<vimp::GameEvent> events{{1, {3, 2, 1}}, {42, {}}};
    EXPECT_THROW(adapter.process_events(events), std::invalid_argument);
    events.back() = {1, {0, 0, std::numeric_limits<double>::quiet_NaN()}};
    EXPECT_THROW(adapter.process_events(events), std::invalid_argument);
    events.assign(vimp::max_simulated_entities + 1, vimp::GameEvent{1, {1, 1, 1}});
    EXPECT_THROW(adapter.process_events(events), std::invalid_argument);
    EXPECT_EQ(adapter.position(1), vimp::Position{});
}

TEST(Adapter, AttachmentOwnershipAndRecycledIds) {
    vimp::MockGameAdapter world(false);
    world.initialize();
    const auto player = world.spawn_entity({}, vimp::EntityKind::Player).value();
    const auto item = world.spawn_entity({}, vimp::EntityKind::Prop).value();
    const auto other = world.spawn_entity({}).value();
    EXPECT_FALSE(world.attach(player, item, {}));
    EXPECT_FALSE(world.attach(item, item, {}));
    EXPECT_FALSE(world.attach(item, player, {33, 0, 0}));
    EXPECT_FALSE(world.attach(item, player, {0, std::numeric_limits<double>::infinity(), 0}));
    ASSERT_TRUE(world.attach(item, player, {1, 0, 0}));
    EXPECT_FALSE(world.attach(other, item, {}));
    EXPECT_FALSE(world.attach(item, other, {}));
    EXPECT_FALSE(world.update_entity(item, {}));
    const vimp::GameEvent batch[]{{player, {1, 1, 1}}, {item, {}}};
    EXPECT_THROW(world.process_events(batch), std::invalid_argument);
    EXPECT_EQ(world.position(player), vimp::Position{});
    EXPECT_TRUE(world.update_entity(player, {5, 1, 2}));
    EXPECT_EQ(world.position(item), (vimp::Position{6, 1, 2}));
    EXPECT_TRUE(world.despawn_entity(player));
    const auto fresh = world.spawn_entity({}).value();
    EXPECT_NE(fresh, player);
    EXPECT_FALSE(world.attach(item, player, {}));
    EXPECT_FALSE(world.detach(item));
    EXPECT_TRUE(world.attach(item, fresh, {1, 0, 0}));
    EXPECT_TRUE(world.update_entity(fresh, {1000000, 0, 0}));
    EXPECT_EQ(world.position(item), (vimp::Position{1, 0, 0}));
    EXPECT_FALSE(world.detach(item));
    EXPECT_TRUE(world.attach(item, other, {}));
    EXPECT_TRUE(world.despawn_entity(item));
    EXPECT_TRUE(world.update_entity(other, {1, 2, 3}));
}

TEST(Traffic, EnforcesMessageAndByteBudgets) {
    const auto now = vimp::Clock::now();
    vimp::TrafficLimiter limiter(2, 100, now);
    EXPECT_TRUE(limiter.allow(60, now));
    EXPECT_FALSE(limiter.allow(41, now));
    EXPECT_TRUE(limiter.allow(40, now));
    EXPECT_FALSE(limiter.allow(0, now));
    EXPECT_TRUE(limiter.allow(100, now + std::chrono::seconds(1)));
}
TEST(PingTracker, FiltersIncomingRequestsIndependentlyOfOutgoingPings) {
    vimp::PingTracker tracker(2);
    const auto now = vimp::Clock::now();
    const auto sequence = tracker.issue(now);
    EXPECT_FALSE(tracker.accept_request(0));
    ASSERT_TRUE(tracker.accept_request(sequence));
    EXPECT_FALSE(tracker.accept_request(sequence));
    EXPECT_TRUE(tracker.acknowledge(sequence, now, std::chrono::milliseconds(50)));
    ASSERT_TRUE(tracker.accept_request(100));
    EXPECT_TRUE(tracker.accept_request(99));
    EXPECT_FALSE(tracker.accept_request(99));
    EXPECT_TRUE(tracker.accept_request(37));
    EXPECT_FALSE(tracker.accept_request(36));
    constexpr auto last = std::numeric_limits<std::uint64_t>::max();
    EXPECT_TRUE(tracker.accept_request(last));
    EXPECT_FALSE(tracker.accept_request(last));
    EXPECT_FALSE(tracker.accept_request(100));
    EXPECT_TRUE(tracker.accept_request(last - 1));
    tracker.reset();
    EXPECT_TRUE(tracker.accept_request(1));
}

TEST(PingTracker, AcceptsDelayedAndReorderedRepliesExactlyOnce) {
    vimp::PingTracker tracker;
    const auto now = vimp::Clock::now();
    const auto first = tracker.issue(now);
    const auto second = tracker.issue(now + std::chrono::milliseconds(100));
    const auto secondRtt =
        tracker.acknowledge(second, now + std::chrono::milliseconds(120), std::chrono::seconds(1));
    const auto firstRtt =
        tracker.acknowledge(first, now + std::chrono::milliseconds(150), std::chrono::seconds(1));
    ASSERT_TRUE(secondRtt);
    ASSERT_TRUE(firstRtt);
    EXPECT_DOUBLE_EQ(*secondRtt, 20.0);
    EXPECT_DOUBLE_EQ(*firstRtt, 150.0);
    EXPECT_FALSE(
        tracker.acknowledge(first, now + std::chrono::milliseconds(160), std::chrono::seconds(1)));
    const auto discarded = tracker.issue(now + std::chrono::milliseconds(160));
    tracker.discard_last();
    EXPECT_FALSE(
        tracker.acknowledge(discarded, now + std::chrono::milliseconds(170), std::chrono::seconds(1)));
    EXPECT_FALSE(tracker.acknowledge(999, now, std::chrono::seconds(1)));
}
TEST(PingTracker, ExpiresRepliesAndBoundsMemoryAfterLoss) {
    vimp::PingTracker tracker;
    const auto now = vimp::Clock::now();
    const auto expired = tracker.issue(now);
    EXPECT_FALSE(
        tracker.acknowledge(expired, now + std::chrono::seconds(2), std::chrono::seconds(1)));
    const auto evicted = tracker.issue(now);
    std::uint64_t newest = 0;
    for (std::size_t i = 0; i < vimp::PingTracker::capacity; ++i)
        newest = tracker.issue(now);
    EXPECT_FALSE(tracker.acknowledge(evicted, now, std::chrono::seconds(1)));
    EXPECT_TRUE(tracker.acknowledge(newest, now, std::chrono::seconds(1)));
    tracker.reset();
    EXPECT_FALSE(tracker.acknowledge(newest, now, std::chrono::seconds(1)));
}

TEST(PingTracker, RetainsTheTimeoutBoundaryAndRejectsOverwrittenSequences) {
    using namespace std::chrono_literals;
    vimp::PingTracker tracker(4);
    const auto now = vimp::Clock::now();
    const auto first = tracker.issue(now);
    const auto second = tracker.issue(now + 100ms);
    const auto third = tracker.issue(now + 200ms);
    const auto fourth = tracker.issue(now + 300ms);
    EXPECT_FALSE(tracker.acknowledge(fourth + 1, now + 300ms, 300ms));
    EXPECT_EQ(tracker.acknowledge(fourth, now + 300ms, 300ms), 0.0);
    EXPECT_EQ(tracker.acknowledge(first, now + 300ms, 300ms), 300.0);
    tracker.issue(now + 400ms);
    tracker.issue(now + 500ms);
    EXPECT_FALSE(tracker.acknowledge(second, now + 500ms, 500ms));
    EXPECT_EQ(tracker.acknowledge(third, now + 500ms, 300ms), 300.0);
    tracker.reset();
    EXPECT_FALSE(tracker.acknowledge(first, now + 600ms, 300ms));
    EXPECT_EQ(tracker.issue(now + 600ms), first);
    EXPECT_EQ(tracker.acknowledge(first, now + 601ms, 300ms), 1.0);
}

TEST(ClockOffsetTracker, ConvergesTowardTheLowestDelaySampleAndExpiresOldSamples) {
    vimp::ClockOffsetTracker clock;
    EXPECT_FALSE(clock.estimate());
    ASSERT_TRUE(clock.record(1'000'000, 7'050'000, 7'052'000, 1'062'000));
    ASSERT_TRUE(clock.estimate());
    EXPECT_EQ(clock.estimate()->offsetUs, 6'020'000);
    EXPECT_EQ(clock.estimate()->uncertaintyUs, 30'000U);

    ASSERT_TRUE(clock.record(2'000'000, 8'002'000, 8'003'000, 2'005'000));
    EXPECT_EQ(clock.estimate()->offsetUs, 6'000'000);
    EXPECT_EQ(clock.estimate()->roundTripUs, 4'000U);
    EXPECT_EQ(clock.estimate()->uncertaintyUs, 2'000U);

    EXPECT_FALSE(clock.record(2, 10, 15, 3));
    EXPECT_FALSE(clock.record(10, 20, 19, 21));
    EXPECT_EQ(clock.estimate()->offsetUs, 6'000'000);
    for (std::size_t i = 0; i < vimp::ClockOffsetTracker::capacity; ++i)
        ASSERT_TRUE(clock.record(20'000'000, 13'990'000, 13'991'000, 20'041'000));
    EXPECT_EQ(clock.estimate()->offsetUs, -6'030'000);
    EXPECT_EQ(clock.estimate()->uncertaintyUs, 20'000U);
}
// ROCLIC
