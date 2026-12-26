// ROCLIC
#include "adapters/mock/mock_game_adapter.hpp"
#include "engine/scripting/script_runtime.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

TEST(ScriptRuntime, UpdatesItsOwnWorldObjectAndCleansUpOnStop) {
    vimp::MockGameAdapter world;
    world.initialize();
    vimp::ScriptRuntime script(world);
    script.start(R"lua(
        local handle
        local x = 1
        function on_start()
            handle = world.spawn_object(x, 2, 3)
        end
        function on_tick(dt)
            x = x + dt
            world.set_position(handle, x, 2, 3)
        end
    )lua");
    ASSERT_TRUE(script.active());
    ASSERT_EQ(world.entities().size(), 2);
    script.tick(0.25);
    EXPECT_EQ(world.position(2), (vimp::Position{1.25, 2, 3}));
    EXPECT_EQ(world.position(1), vimp::Position{});
    script.stop();
    EXPECT_FALSE(script.active());
    EXPECT_EQ(world.entities().size(), 1);
}

TEST(ScriptRuntime, ContractOwnsLuaGenerationAndCleansUpOnDestruction) {
    vimp::MockGameAdapter world(false);
    world.initialize();
    std::unique_ptr<vimp::IResourceRuntime> runtime = std::make_unique<vimp::ScriptRuntime>(world);
    EXPECT_FALSE(runtime->active());
    runtime->start("function on_start() world.spawn_object(1,2,3) end");
    ASSERT_TRUE(runtime->active());
    EXPECT_EQ(world.entities().size(), 1u);
    runtime->begin_event_batch();
    runtime->tick(0.01);
    EXPECT_GT(runtime->heap_usage().bytes, 0u);
    runtime->stop();
    EXPECT_FALSE(runtime->active());
    EXPECT_TRUE(world.entities().empty());
    runtime->start("function on_start() world.spawn_object(4,5,6) end");
    ASSERT_EQ(world.entities().size(), 1u);
    runtime.reset();
    EXPECT_TRUE(world.entities().empty());
}

TEST(ScriptRuntime, EnforcesOwnershipAndProvidesNoFileOrProcessAPIs) {
    vimp::MockGameAdapter world;
    world.initialize();
    vimp::ScriptRuntime script(world);
    script.start(R"lua(
        function on_start()
            if world.set_position(1, 9, 9, 9) then return end
            if os or io or package or debug or load or dofile or coroutine or pcall then return end
            world.spawn_object(4, 0, 0)
        end
    )lua");
    EXPECT_EQ(world.position(1), vimp::Position{});
    EXPECT_EQ(world.position(2), (vimp::Position{4, 0, 0}));
}

// ROCLIC
TEST(ScriptRuntime, StopsAnInfiniteTickAndRemovesItsObjects) {
    vimp::MockGameAdapter world;
    world.initialize();
    vimp::ScriptRuntime script(world);
    script.start("world.spawn_object(0,0,1); function on_tick(dt) while true do end end");
    ASSERT_EQ(world.entities().size(), 2);
    EXPECT_THROW(script.tick(0.01), std::runtime_error);
    EXPECT_FALSE(script.active());
    EXPECT_EQ(world.entities().size(), 1);
}

TEST(ScriptRuntime, DeliversRosterChangesAndLooksUpNamesByIndex) {
    vimp::MockGameAdapter world;
    world.initialize();
    std::vector<std::string> logs;
    vimp::ScriptRuntime script(world, [&](std::string_view text) { logs.emplace_back(text); });
    script.start(R"lua(
        function on_players_changed(count)
            if players.count() ~= count or players.get(0) ~= nil or players.get(count + 1) ~= nil then
                return
            end
            local id, name = players.get(1)
            if id then console.info(id .. ": " .. name) else console.info("Empty") end
        end
    )lua");
    script.tick(0.01);
    EXPECT_TRUE(logs.empty());
    const vimp::PlayerSession one{1, "One"};
    const vimp::PlayerSession two{2, "Two"};
    script.tick(0.01, {{&one, 1}, 1});
    script.tick(0.01, {{&one, 1}, 1});
    script.tick(0.01, {{&two, 1}, 2});
    script.tick(0.01, {{}, 3});
    EXPECT_EQ(logs, (std::vector<std::string>{"1: One", "2: Two", "Empty"}));
}

TEST(ScriptRuntime, DeliversOrderedPlayerChangesEvenWhenTheRosterEndsEmpty) {
    vimp::MockGameAdapter world;
    world.initialize();
    std::vector<std::string> logs;
    vimp::ScriptRuntime script(world, [&](std::string_view text) { logs.emplace_back(text); });
    script.start(R"lua(
        function on_player_joined(id, name)
            console.info("join " .. id .. " " .. name .. " " .. players.count())
        end
        function on_player_left(id, name)
            console.info("left " .. id .. " " .. name .. " " .. players.count())
        end
    )lua");
    const vimp::PlayerSession player{9007199254740993ULL, "Visitor"};
    const vimp::PlayerChanges changes{{vimp::PlayerChangeKind::Joined, player},
                                      {vimp::PlayerChangeKind::Left, player}};
    script.tick(0.01, {{}, 2, &changes});
    script.tick(0.01, {{}, 2, &changes});
    EXPECT_EQ(logs, (std::vector<std::string>{"join 9007199254740993 Visitor 0",
                                              "left 9007199254740993 Visitor 0"}));
}

TEST(ScriptRuntime, DefersIncomingEventsAndBoundsQueueAndDispatch) {
    vimp::MockGameAdapter world;
    world.initialize();
    vimp::ScriptRuntime script(world);
    script.start(R"lua(
        local object = world.spawn_object(0, 0, 0)
        local total = 0
        function on_resource_event(sender, topic, value)
            if sender == "sender" and topic == "topic" then
                total = total + value
                world.set_position(object, total, 0, 0)
            end
        end
    )lua");
    script.begin_event_batch();
    for (int i = 0; i < 16; ++i)
        ASSERT_TRUE(script.enqueue_event({"sender", "topic", 1.0}));
    EXPECT_FALSE(script.enqueue_event({"sender", "topic", 100.0}));
    script.tick(0.01);
    EXPECT_EQ(world.position(2), vimp::Position{});
    script.begin_event_batch();
    script.tick(0.01);
    EXPECT_EQ(world.position(2), (vimp::Position{4, 0, 0}));
    script.begin_event_batch();
    script.tick(0.01);
    EXPECT_EQ(world.position(2), (vimp::Position{8, 0, 0}));
}

TEST(ScriptRuntime, BoundsAndSanitizesConsoleMessages) {
    vimp::MockGameAdapter world;
    world.initialize();
    std::vector<std::string> logs;
    vimp::ScriptRuntime script(world, [&](std::string_view text) { logs.emplace_back(text); });
    script.start(R"lua(
        for i = 1, 20 do console.info("line\nnext\27\0") end
        console.info("")
    )lua");
    ASSERT_EQ(logs.size(), 8);
    for (const auto &line : logs)
        EXPECT_EQ(line, "line next  ");
}

TEST(ScriptRuntime, SchedulerOrdersOverdueWorkByDeadlineThenRegistration) {
    std::vector<std::string> logs;
    vimp::ScriptRuntime script(nullptr, [&](std::string_view text) { logs.emplace_back(text); });
    script.start(R"lua(
        timers.after(0.3, function() console.info("last") end)
        timers.after(0.1, function() console.info("first") end)
        timers.after(0.1, function() console.info("second") end)
        function on_tick(dt)
            if timers.now() == 0.5 then console.info("tick") end
        end
    )lua");
    script.tick(0.05);
    EXPECT_TRUE(logs.empty());
    script.tick(0.45);
    EXPECT_EQ(logs, (std::vector<std::string>{"tick", "first", "second", "last"}));
}

TEST(ScriptRuntime, CoroutineRetainsLocalsAndDefersNestedWorkAcrossWaits) {
    std::vector<std::string> log;
    vimp::ScriptRuntime script(nullptr, [&](std::string_view text) { log.emplace_back(text); });
    script.start(R"lua(
        threads.create(function()
            local n = 41
            console.info("start")
            threads.wait(0.2)
            n = n + 1
            console.info("resume " .. n)
            threads.create(function() console.info("nested") end)
            threads.wait(0)
            console.info("end " .. n)
            timers.after(0.1, function() console.info("timer " .. n) end)
        end)
    )lua");
    script.tick(0);
    script.tick(0.19);
    EXPECT_EQ(log, (std::vector<std::string>{"start"}));
    script.tick(0.01);
    EXPECT_EQ(log, (std::vector<std::string>{"start", "resume 42"}));
    script.tick(0);
    script.tick(0.1);
    EXPECT_EQ(log, (std::vector<std::string>{"start", "resume 42", "end 42", "nested", "timer 42"}));
}

TEST(ScriptRuntime, CooperativeThreadsRotateFairlyWithoutBlockingTickOrTimers) {
    std::vector<std::string> log;
    vimp::ScriptRuntime script(nullptr, [&](std::string_view text) { log.emplace_back(text); });
    script.start(R"lua(
        local ticks, started, finished = 0, 0, 0
        for i = 1, 16 do
            threads.create(function()
                started = started + 1
                threads.wait(0)
                finished = finished + 1
            end)
        end
        if not threads.create(function() end) then console.info("full") end
        timers.after(0.02, function() console.info("timer " .. ticks) end)
        function on_tick()
            ticks = ticks + 1
            if ticks == 5 or ticks == 9 then
                console.info(ticks .. " " .. started .. " " .. finished)
            end
            if ticks == 9 then threads.create(function() console.info("reused") end) end
        end
    )lua");
    for (int i = 0; i < 9; ++i)
        script.tick(0.01);
    EXPECT_EQ(log, (std::vector<std::string>{"full", "timer 2", "5 16 0", "9 16 16", "reused"}));
}

TEST(ScriptRuntime, CooperativeWatchdogInterruptsRunawayTaskAfterYield) {
    vimp::MockGameAdapter world(false);
    world.initialize();
    vimp::ScriptRuntime script(world);
    script.start(R"lua(
        threads.create(function()
            world.spawn_object(0,0,0)
            threads.wait(0)
            while true do end
        end)
    )lua");
    script.tick(0.01);
    ASSERT_EQ(world.entities().size(), 1U);
    EXPECT_THROW(script.tick(0.01), std::runtime_error);
    EXPECT_FALSE(script.active());
    EXPECT_TRUE(world.entities().empty());
}

TEST(ScriptRuntime, ResetsBudgetBetweenTicksAndRejectsOversizedFiniteWork) {
    vimp::ScriptRuntime script(nullptr);
    script.start(R"lua(
        local n = 0
        function on_tick()
            n = n + 1
            local sum = 0
            for i = 1, (n <= 20 and 2000 or 100000) do sum = sum + i end
        end
    )lua");
    for (int i = 0; i < 20; ++i)
        ASSERT_NO_THROW(script.tick(0.01));
    try {
        script.tick(0.01);
        FAIL() << "Oversized loop completed";
    } catch (const std::runtime_error &e) {
        EXPECT_NE(std::string(e.what()).find("budget exceeded"), std::string::npos);
    }
    EXPECT_FALSE(script.active());
}

TEST(ScriptRuntime, HeapExhaustionReleasesMemoryAndAllowsRestart) {
    vimp::ScriptRuntime script(nullptr);
    script.start(R"lua(
        function on_tick()
            local data = "x"
            for i = 1, 23 do data = data .. data end
        end
    )lua");
    try {
        script.tick(0.01);
        FAIL() << "Allocation exceeded quota";
    } catch (const std::runtime_error &e) {
        EXPECT_NE(std::string(e.what()).find("memory"), std::string::npos);
    }
    EXPECT_FALSE(script.active());
    EXPECT_EQ(script.heap_usage().bytes, 0U);
    EXPECT_GT(script.heap_usage().peakBytes, 512U * 1024U);
    EXPECT_LE(script.heap_usage().peakBytes, 2U * 1024U * 1024U);
    script.start("function on_tick() end");
    script.tick(0.01);
    EXPECT_TRUE(script.active());
}

TEST(ScriptRuntime, RegisteredHandlersRunOncePerMatchingEvent) {
    std::vector<std::string> logs;
    vimp::ScriptRuntime script(nullptr, [&](auto message) { logs.emplace_back(message); });
    script.start(R"lua(
        events.add("signal", function(source, topic, value)
            console.info(source .. topic .. value)
            events.add("signal", function() console.info("late") end)
        end)
        events.add("signal", function() console.info("second") end)
        events.add("other", function() console.info("bad") end)
    )lua");
    for (auto text : {"one", "two"})
        ASSERT_TRUE(script.enqueue_event({"a", "signal", std::string(text)}));
    script.begin_event_batch();
    script.tick(0.01);
    EXPECT_EQ(logs, (std::vector<std::string>{"asignalone", "second", "asignaltwo", "second", "late"}));
}

TEST(ScriptRuntime, ReleasesRegisteredReferencesBeforeClosingLua) {
    vimp::ScriptRuntime script(nullptr);
    for (int i = 0; i < 50; ++i) {
        script.start(R"lua(
            for i=1,8 do
                events.add("signal", function() return i end)
                timers.after(1, function() return i end)
            end
        )lua");
        script.stop();
        EXPECT_FALSE(script.active());
        EXPECT_EQ(script.heap_usage().bytes, 0U);
        EXPECT_THROW(script.start("events.add('signal',function() end) missing()"),
                     std::runtime_error);
    }
}

TEST(ScriptRuntime, RemovesOnlySelectedHandlerEvenDuringDelivery) {
    std::vector<std::string> logs;
    vimp::ScriptRuntime script(nullptr, [&](auto message) { logs.emplace_back(message); });
    script.start(R"lua(
        local first, second
        first = events.add("signal", function()
            if events.remove(first) and events.remove(second) and not events.remove(second) then
                console.info("removed")
            end
        end)
        second = events.add("signal", function() console.info("bad") end)
        events.add("signal", function() console.info("kept") end)
    )lua");
    for (int i = 0; i < 2; ++i)
        ASSERT_TRUE(script.enqueue_event({"a", "signal", true}));
    script.begin_event_batch();
    script.tick(0.01);
    EXPECT_EQ(logs, (std::vector<std::string>{"removed", "kept", "kept"}));
}

TEST(ScriptRuntime, ExposesOnlyDecimalSessionIdentifierWithoutRounding) {
    std::vector<std::string> logs;
    vimp::ScriptRuntime script(nullptr, [&](auto text) { logs.emplace_back(text); });
    script.start(R"lua(
        function on_tick()
            local id, name, private = players.get(1)
            if name == "Guest" and private == nil then console.info(id) end
        end
    )lua");
    const vimp::PlayerSession guest{18446744073709551615ULL, "Guest"};
    script.tick(0.01, {{&guest, 1}, 1});
    EXPECT_EQ(logs, (std::vector<std::string>{"18446744073709551615"}));
}

TEST(ScriptRuntime, EnumeratesCurrentSessionsWithoutStaleEntries) {
    std::vector<std::string> logs;
    vimp::ScriptRuntime script(nullptr, [&](auto text) { logs.emplace_back(text); });
    script.start(R"lua(
        function on_tick()
            for i = 1, players.count() do
                local id, name = players.get(i)
                console.info(id .. name)
            end
            if players.get(players.count() + 1) then console.info("bad") end
        end
    )lua");
    const vimp::PlayerSession guests[]{{7, "One"}, {42, "Two"}};
    script.tick(0.01, {guests, 1});
    script.tick(0.01, {{guests + 1, 1}, 2});
    script.tick(0.01, {{}, 3});
    EXPECT_EQ(logs, (std::vector<std::string>{"7One", "42Two", "42Two"}));
}

TEST(ScriptRuntime, ResolvesNameBySessionInsteadOfOrdinal) {
    std::vector<std::string> logs;
    vimp::ScriptRuntime script(nullptr, [&](auto text) { logs.emplace_back(text); });
    script.start(R"lua(
        function on_tick()
            if players.name("1") or players.name("042") or players.name("42x") then return end
            console.info(players.name("42") or "gone")
        end
    )lua");
    const vimp::PlayerSession guests[]{{7, "One"}, {42, "Two"}};
    script.tick(0.01, {guests, 1});
    script.tick(0.01, {{guests, 1}, 2});
    EXPECT_EQ(logs, (std::vector<std::string>{"Two", "gone"}));
}

TEST(ScriptRuntime, ReportsOnlyAvailableSessionLatency) {
    std::vector<std::string> logs;
    vimp::ScriptRuntime script(nullptr, [&](auto text) { logs.emplace_back(text); });
    script.start(R"lua(
        function on_tick()
            if players.ping("7") == nil and players.ping("42") == 2.5 and
                players.ping("99") == nil then console.info("measured") end
        end
    )lua");
    const vimp::PlayerSession guests[]{{7, "One"}, {42, "Two", 2.5}};
    script.tick(0.01, {guests, 1});
    EXPECT_EQ(logs, (std::vector<std::string>{"measured"}));
}

TEST(ScriptRuntime, ReadsCoordinatesOnlyForOwnedHandles) {
    vimp::MockGameAdapter world;
    world.initialize();
    std::vector<std::string> logs;
    vimp::ScriptRuntime script(world, [&](auto text) { logs.emplace_back(text); });
    script.start(R"lua(
        if world.get_position(1) ~= nil then console.info("bad") end
        local h = world.spawn_object(1.5, -2, 3)
        local x, y, z = world.get_position(h)
        if x == 1.5 and y == -2 and z == 3 then console.info("read") end
    )lua");
    EXPECT_EQ(logs, (std::vector<std::string>{"read"}));
}

TEST(ScriptRuntime, DistinguishesRemovedHandlesFromReusedSlots) {
    vimp::MockGameAdapter world;
    world.initialize();
    std::vector<std::string> logs;
    vimp::ScriptRuntime script(world, [&](auto text) { logs.emplace_back(text); });
    script.start(R"lua(
        local first = world.spawn_object(0,0,0)
        if world.exists(first) and world.remove(first) then
            local second = world.spawn_object(1,2,3)
            if world.exists(second) and not world.exists(first) and
                not world.remove(first) and world.get_position(first) == nil then
                console.info("valid")
            end
        end
    )lua");
    EXPECT_EQ(logs, (std::vector<std::string>{"valid"}));
}

TEST(ScriptRuntime, SpawnsVehiclesThroughAdapterWithinSharedQuota) {
    vimp::MockGameAdapter world;
    world.initialize();
    std::vector<std::string> logs;
    vimp::ScriptRuntime script(world, [&](auto text) { logs.emplace_back(text); });
    script.start(R"lua(
        if world.spawn_vehicle(1/0,0,0) then console.info("bad") end
        local car = world.spawn_vehicle(4,5,6)
        for i = 1, 3 do world.spawn_object(i,0,0) end
        if car and not world.spawn_vehicle(0,0,0) and
            not world.set_position(car,0,1/0,0) then console.info("bounded") end
    )lua");
    EXPECT_EQ(logs, (std::vector<std::string>{"bounded"}));
    ASSERT_EQ(world.entities().size(), 5U);
    EXPECT_TRUE(world.vehicle_state(2));
    EXPECT_EQ(world.position(2), (vimp::Position{4, 5, 6}));
    script.stop();
    EXPECT_EQ(world.entities().size(), 1U);
}

TEST(ScriptRuntime, PreservesFourArgumentEventSinkWithoutLosingCallbackIds) {
    vimp::MockGameAdapter world;
    world.initialize();
    unsigned received = 0;
    vimp::ScriptRuntime script(world, {}, [&](auto kind, auto target, auto topic, auto value) {
        ++received;
        return kind == vimp::ScriptEventKind::Local && target == "service" && topic == "echo" &&
               value == vimp::ResourceSetting{true};
    });
    script.start(R"lua(
        if not events.emit("service", "echo", true) then missing() end
        if callbacks.call("service", "echo", true, function() end) then missing() end
    )lua");
    EXPECT_EQ(received, 1U);
}

TEST(ScriptRuntime, ResumedThreadReadsAndWritesOnItsOwnLuaStack) {
    vimp::MockGameAdapter world;
    world.initialize();
    std::vector<std::string> logs;
    vimp::ScriptRuntime script(world, [&](auto text) { logs.emplace_back(text); });
    script.start(R"lua(
        threads.create(function()
            local token = "stable"
            threads.wait(0)
            if state.set("msg", token) and state.get("msg") == token and
                state.set("count", 17) and state.get("count") == 17 and
                state.set("flag", false) and state.get("flag") == false then
                console.info(token)
            end
        end)
    )lua");
    script.tick(0.01);
    EXPECT_TRUE(logs.empty());
    script.tick(0.01);
    EXPECT_EQ(logs, (std::vector<std::string>{"stable"}));
}

TEST(ScriptRuntime, AppliesServerStateEvenWhenEventQueueIsFull) {
    std::vector<std::string> logs;
    vimp::ScriptRuntime script(nullptr, [&](auto text) { logs.emplace_back(text); });
    script.start("function on_tick() console.info(state.get('msg')) end");
    for (int i = 0; i < 16; ++i)
        ASSERT_TRUE(script.enqueue_event({"a", "signal", true}));
    EXPECT_FALSE(script.enqueue_event({"a", "signal", true}));
    EXPECT_FALSE(script.enqueue_event({{}, "vimpbag_msg", true, vimp::ScriptEventKind::Network, 1}));
    ASSERT_TRUE(script.enqueue_event({{}, "vimpbag_msg", std::string("fresh"),
                                      vimp::ScriptEventKind::Network, 0}));
    EXPECT_FALSE(script.enqueue_event({"a", "signal", true}));
    script.tick(0.01);
    EXPECT_EQ(logs, (std::vector<std::string>{"fresh"}));
}

TEST(ScriptRuntime, ReadsTypedSettingsAndRunsCancellableOneShotTimers) {
    vimp::MockGameAdapter world;
    world.initialize();
    std::vector<std::string> logs;
    vimp::ScriptRuntime script(world, [&](std::string_view text) { logs.emplace_back(text); });
    script.start(R"lua(
        if settings.flag("enabled") == false and settings.number("enabled") == nil then
            local cancelled = timers.after(0.125, function() console.info("Cancelled") end)
            if timers.cancel(cancelled) and not timers.cancel(cancelled) then
                timers.after(settings.number("delay"), function()
                    console.info(settings.text("message"))
                    timers.after(0.125, function() console.info("Later") end)
                end)
            end
        end
    )lua",
                 {{"enabled", false}, {"delay", 0.25}, {"message", std::string("Ready")}});
    script.tick(0.125);
    EXPECT_TRUE(logs.empty());
    script.tick(0.125);
    EXPECT_EQ(logs, (std::vector<std::string>{"Ready"}));
    script.tick(0.125);
    EXPECT_EQ(logs, (std::vector<std::string>{"Ready", "Later"}));
}

TEST(ScriptRuntime, SpreadsExpiredTimersAcrossTicksAndCapsPendingWork) {
    vimp::MockGameAdapter world;
    world.initialize();
    std::vector<std::string> logs;
    vimp::ScriptRuntime script(world, [&](std::string_view text) { logs.emplace_back(text); });
    script.start(R"lua(
        for i = 1, 16 do
            timers.after(0.125, function() console.info("Timer " .. i) end)
        end
        if timers.after(0.125, function() end) == nil then console.info("Full") end
    )lua");
    ASSERT_EQ(logs, (std::vector<std::string>{"Full"}));
    script.tick(0.125);
    EXPECT_EQ(logs, (std::vector<std::string>{"Full", "Timer 1", "Timer 2", "Timer 3", "Timer 4"}));
    script.tick(0.0);
    ASSERT_EQ(logs.size(), 8);
    EXPECT_EQ(logs.back(), "Timer 7");
}

TEST(ScriptRuntime, RejectsBytecodeMalformedScriptsAndMemoryExhaustion) {
    vimp::MockGameAdapter world;
    world.initialize();
    vimp::ScriptRuntime script(world);
    EXPECT_THROW(script.start("function on_start("), std::runtime_error);
    const std::string bytecode = "\x1bLua";
    EXPECT_THROW(script.start(bytecode), std::runtime_error);
    EXPECT_THROW(script.start(std::string(vimp::max_script_bytes + 1, ' ')), std::invalid_argument);
    EXPECT_THROW(script.start(R"lua(
        local data = "x"
        for i = 1, 23 do
            data = data .. data
        end
    )lua"),
                 std::runtime_error);
    EXPECT_FALSE(script.active());
    EXPECT_EQ(world.entities().size(), 1);
}
// ROCLIC
