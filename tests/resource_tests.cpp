// ROCLIC
#include "adapters/mock/mock_game_adapter.hpp"
#include "engine/resources/resource_manager.hpp"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

namespace {
class ResourceTest : public ::testing::Test {
  protected:
    void SetUp() override {
        const auto sequence = std::chrono::steady_clock::now().time_since_epoch().count();
        root =
            std::filesystem::temp_directory_path() / ("vimp-resources-" + std::to_string(sequence));
        ownsRoot = std::filesystem::create_directory(root);
        ASSERT_TRUE(ownsRoot);
        world.initialize();
    }

    void TearDown() override {
        if (ownsRoot) {
            std::error_code error;
            std::filesystem::remove_all(root, error);
        }
    }

    void add(std::string name, std::string source,
             std::vector<std::string> requiresResources = {}) const {
        const auto directory = root / name;
        std::filesystem::create_directory(directory);
        const nlohmann::json manifest{
            {"name", name}, {"script", "main.lua"}, {"dependencies", requiresResources}};
        std::ofstream(directory / "resource.json") << manifest;
        std::ofstream(directory / "main.lua") << source;
    }

    std::filesystem::path root;
    bool ownsRoot = false;
    vimp::MockGameAdapter world;
};

TEST_F(ResourceTest, BoundsResolvedModulesIndependentlyOfSelectedRoots) {
    std::vector<std::string> modules;
    for (int i = 0; i < 23; ++i) {
        modules.push_back("module" + std::to_string(i));
        add(modules.back(), "started=true");
    }
    add("suite", "started=true", modules);
    add("overflow", "started=true", {"suite"});
    vimp::ResourceManager manager(world);
    manager.start(root, std::vector<std::string>{"suite"});
    EXPECT_EQ(manager.active_resources().size(), 24u);
    manager.stop();
    EXPECT_THROW(manager.start(root, std::vector<std::string>{"overflow"}), std::invalid_argument);
    EXPECT_TRUE(manager.active_resources().empty());
}

TEST_F(ResourceTest, DiscoversAllDirectResourcesInStableOrder) {
    add("zulu", "started=true");
    add("alpha", "started=true");
    std::ofstream(root / "notes.txt") << "Not a resource";
    std::filesystem::create_directory(root / "alpha" / "nested");
    std::ofstream(root / "alpha/nested/resource.json") << "{";
    vimp::ResourceManager manager(world);
    manager.start(root);
    EXPECT_EQ(manager.active_resources(), (std::vector<std::string>{"alpha", "zulu"}));
    manager.stop();
    add("middle", "started=true");
    manager.start(root);
    EXPECT_EQ(manager.active_resources(), (std::vector<std::string>{"alpha", "middle", "zulu"}));
}

TEST_F(ResourceTest, ValidatesAllDiscoveredManifestsBeforeStartingAnyVm) {
    add("first", "console.info('started')");
    add("last", "console.info('started')");
    unsigned starts = 0;
    vimp::ResourceManager manager(world, [&](auto, auto) { ++starts; });
    for (const auto &invalid : {R"({"name":"last","name":"last","script":"main.lua"})",
                                R"({"name":"another","script":"main.lua"})",
                                R"({"name":"last","script":"../main.lua"})",
                                R"({"name":"last","dependencies":42,"script":"main.lua"})"}) {
        std::ofstream(root / "last/resource.json") << invalid;
        EXPECT_THROW(manager.start(root), std::invalid_argument);
        EXPECT_EQ(starts, 0U);
        EXPECT_TRUE(manager.active_resources().empty());
    }
    add("last", "console.info('started')");
    manager.start(root);
    EXPECT_EQ(starts, 2U);
}

TEST_F(ResourceTest, ResolvesVersionConstraintsBeforeActivation) {
    add("lib", "world.spawn_object(1,0,0)");
    add("consumer", "ok=true", {"lib@^1.2.0"});
    vimp::ResourceManager manager(world);
    auto conflict = [&](std::string installed) {
        try {
            manager.start(root);
            FAIL() << "Expected incompatible dependency";
        } catch (const std::invalid_argument &error) {
            EXPECT_EQ(std::string(error.what()), "consumer requires lib@^1.2.0, installed " + installed);
        }
        EXPECT_EQ(world.entities().size(), 1U);
    };
    auto version = [&](std::string value) {
        std::ofstream(root / "lib/resource.json")
            << nlohmann::json{{"name","lib"}, {"script","main.lua"}, {"version",value}};
    };
    conflict("unversioned");
    version("2.0.0");
    conflict("2.0.0");
    version("1.10.0");
    add("other", "ok=true", {"lib@>=1.9.9"});
    manager.start(root);
    EXPECT_EQ(manager.active_resources().size(), 3U);
    manager.stop();
    add("other", "ok=true", {"lib@1.9.9"});
    EXPECT_THROW(manager.start(root), std::invalid_argument);
    add("other", "ok=true", {"lib@1.10.0"});
    manager.start(root);
    manager.stop();
    for (auto invalid : {"01.0.0", "1.0.0-beta", "1.2", "1.0.1000000", "1.0.0."}) {
        version(invalid);
        EXPECT_THROW(manager.start(root), std::invalid_argument);
    }
    for (auto requirement : {"^0.2.3", "^0.0.3"}) {
        add("consumer", "ok=true", {std::string("lib@") + requirement});
        version(requirement + 1);
        manager.start(root, std::vector<std::string>{"consumer"});
        manager.stop();
        version("0.3.0");
        EXPECT_THROW(manager.start(root, std::vector<std::string>{"consumer"}), std::invalid_argument);
    }
    version("0.0.4");
    EXPECT_THROW(manager.start(root, std::vector<std::string>{"consumer"}), std::invalid_argument);
}

TEST_F(ResourceTest, StopsOneBranchAndDiscardsItsPendingWork) {
    add("base", "function on_resource_event() console.info('stale') end");
    add("dock", R"lua(
        world.spawn_object(1,2,3)
        net.listen("ping")
        events.emit("base","ping",true)
        timers.after(0.02,function() console.info("stale") end)
    )lua", {"base"});
    add("child", "world.spawn_object(2,3,4)", {"dock"});
    add("leaf", "world.spawn_object(3,4,5)", {"child"});
    add("solo", "timers.after(0.02,function() console.info('ok') end)");
    std::vector<std::string> logs;
    vimp::ResourceManager manager(world, [&](auto, auto text) { logs.emplace_back(text); });
    manager.start(root);
    EXPECT_EQ(world.entities().size(), 4U);
    ASSERT_TRUE(manager.receive_network_event(7, "dock", "ping", true));
    ASSERT_TRUE(manager.stop_resource("dock"));
    EXPECT_FALSE(manager.stop_resource("dock"));
    EXPECT_FALSE(manager.stop_resource("unknown"));
    EXPECT_FALSE(manager.receive_network_event(7, "dock", "ping", true));
    EXPECT_EQ(manager.active_resources(), (std::vector<std::string>{"base", "solo"}));
    EXPECT_EQ(world.entities().size(), 1U);
    for (const auto &metric : manager.resource_metrics()) {
        if (!metric.active) {
            EXPECT_EQ(metric.heap.bytes, 0U);
            EXPECT_GT(metric.heap.peakBytes, 0U);
        }
    }
    for (int i = 0; i < 5; ++i)
        EXPECT_TRUE(manager.tick(0.02).empty());
    EXPECT_EQ(logs, (std::vector<std::string>{"ok"}));
}

TEST_F(ResourceTest, LuaPairWritesStayAtomicAndRejectMalformedOrUnsupportedRequests) {
    struct Store : vimp::ResourceStorage {
        unsigned submitted = 0;
        std::optional<std::uint64_t> submit(std::uint64_t, std::string_view,
                vimp::StorageOperation, std::string_view, std::optional<vimp::ResourceSetting>) override {
            ADD_FAILURE() << "Pair split into separate writes";
            return {};
        }
        void deliver(const std::function<bool(const vimp::StorageResult &)> &) override {}
    };
    struct AtomicStore final : Store {
        std::optional<std::uint64_t> submit_transaction(std::uint64_t, std::string_view resource,
                std::span<const vimp::StorageChange> changes) override {
            ++submitted;
            EXPECT_EQ(resource, "ledger");
            EXPECT_EQ(changes.size(), 2u);
            if (changes.size() != 2u)
                return {};
            EXPECT_EQ(changes[0].key, "left");
            EXPECT_EQ(changes[1].key, "right");
            EXPECT_EQ(changes[0].value, vimp::ResourceSetting{true});
            EXPECT_EQ(changes[1].value, vimp::ResourceSetting{std::string("paid")});
            return 31;
        }
    } atomic;
    Store unsupported;
    add("ledger", R"lua(
        local write = {key="left", before=false, after="paid"}
        if storage.commit_checked({write, write}) then missing() end
        if storage.commit_checked({write, {key="right", before="old"}}) then missing() end
        if storage.commit_checked({write, [4]=write}) then missing() end
        if storage.commit_checked({{key="left", before=false, after=false}}) then missing() end
        if storage.commit_checked({{key="left", before=true, after="error"}}) then missing() end
        if storage.commit_checked({write, bad=true}) then missing() end
        if storage.put_pair("left",true,"left",1) then missing() end
        if storage.put_pair("left",true,"right",{}) then missing() end
        if storage.put_pair("",true,"right",1) then missing() end
        console.info(storage.put_pair("left",true,"right","paid") or "refused")
    )lua");
    std::vector<std::string> logs;
    vimp::ResourceManager manager(world, [&](auto, auto text) { logs.emplace_back(text); });
    manager.set_storage(unsupported);
    manager.start(root);
    manager.stop();
    manager.set_storage(atomic);
    manager.start(root);
    EXPECT_EQ(atomic.submitted, 1u);
    EXPECT_EQ(logs, (std::vector<std::string>{"refused", "31"}));
}

TEST_F(ResourceTest, RestartsOnlyLiveBranchAndFiltersLateResultsByInstance) {
    struct Store : vimp::ResourceStorage {
        std::vector<vimp::StorageResult> results;
        std::optional<std::uint64_t> submit(std::uint64_t gen, std::string_view owner,
                vimp::StorageOperation, std::string_view, std::optional<vimp::ResourceSetting>) override {
            results.push_back({1, gen, std::string(owner), "ok", std::nullopt});
            return 1;
        }
        void deliver(const std::function<bool(const vimp::StorageResult &)> &consume) override {
            for (const auto &result : results)
                EXPECT_TRUE(consume(result));
            results.clear();
        }
    } storage;
    const auto source = R"lua(
        storage.get("value")
        world.spawn_object(1,0,0)
        net.listen("ping")
        function on_storage_result() console.info("result") end
    )lua";
    add("lib", source);
    add("client", "console.info('start')", {"lib"});
    add("solo", source);
    std::vector<std::string> logs;
    vimp::ResourceManager manager(world, [&](auto name, auto text) {
        logs.push_back(std::string(name) + "/" + std::string(text));
    });
    manager.set_storage(storage);
    manager.start(root);
    ASSERT_EQ(storage.results.size(), 2U);
    add("lib", "missing()");
    manager.restart_resource("lib");
    EXPECT_TRUE(manager.tick(0.02).empty());
    EXPECT_EQ(logs, (std::vector<std::string>{"client/start","client/start","solo/result"}));
    EXPECT_EQ(world.entities().size(), 3U);
    EXPECT_TRUE(manager.receive_network_event(7,"lib","ping",true));
    EXPECT_TRUE(manager.stop_resource("lib"));
    EXPECT_THROW(manager.restart_resource("client"), std::logic_error);
    manager.restart_resource("lib");
    EXPECT_EQ(manager.active_resources(), (std::vector<std::string>{"lib","solo"}));
    manager.restart_resource("client");
    EXPECT_EQ(manager.active_resources().size(), 3U);
    EXPECT_THROW(manager.restart_resource("absent"), std::invalid_argument);
}

TEST_F(ResourceTest, ReloadsOneBranchWithoutLeakingFailedStartOrOldSubscriptions) {
    add("base", "function on_resource_event() console.info('leak') end");
    add("dock", "net.listen('old') world.spawn_object(1,0,0)", {"base"});
    add("solo", "console.info('solo')");
    std::vector<std::string> logs;
    vimp::ResourceManager manager(world, [&](auto, auto text) { logs.emplace_back(text); });
    manager.start(root);
    add("dock", "events.emit('base','ping',true) world.spawn_object(2,0,0) missing()", {"base"});
    EXPECT_THROW(manager.reload_resource("dock"), std::runtime_error);
    EXPECT_EQ(world.entities().size(), 2U);
    EXPECT_TRUE(manager.tick(0.02).empty());
    EXPECT_TRUE(manager.receive_network_event(7, "dock", "old", true));
    manager.restart_resource("dock");
    add("dock", "net.listen('next')");
    EXPECT_THROW(manager.reload_resource("dock"), std::invalid_argument);
    add("dock", "net.listen('next') function on_network_event() console.info('new') end", {"base"});
    manager.reload_resource("dock");
    EXPECT_EQ(world.entities().size(), 1U);
    EXPECT_FALSE(manager.receive_network_event(7, "dock", "old", true));
    EXPECT_TRUE(manager.receive_network_event(7, "dock", "next", true));
    const std::vector<vimp::PlayerSession> sessions{{7, "Guest"}};
    EXPECT_TRUE(manager.tick(0.01, {sessions, 1}).empty());
    EXPECT_EQ(logs, (std::vector<std::string>{"solo", "new"}));
}

TEST_F(ResourceTest, PreflightsEverySelectedScriptBeforeAnySideEffect) {
    add("alpha", "console.info('unexpected')");
    unsigned starts = 0;
    vimp::ResourceManager manager(world, [&](auto, auto) { ++starts; });
    for (const auto *invalid : {"function bad(", "\x1bLua"}) {
        add("omega", invalid);
        EXPECT_THROW(manager.start(root), std::runtime_error);
        EXPECT_EQ(starts, 0U);
        EXPECT_TRUE(manager.active_resources().empty());
    }
    add("omega", "ready=true");
    std::ofstream(root / "omega/resource.json")
        << R"({"name":"omega","script":"main.lua","sharedScript":"broken.lua"})";
    std::ofstream(root / "omega/broken.lua") << "function bad(";
    EXPECT_THROW(manager.start(root), std::runtime_error);
    EXPECT_EQ(starts, 0U);
}

TEST_F(ResourceTest, IsolatesGlobalsAndTimersBetweenSiblingResources) {
    add("one", "marker='one' timers.after(0.01,function() console.info(marker) end)");
    add("two", R"lua(
        if marker then missing() end
        marker='two'
        timers.after(0.01,function() console.info(marker) end)
    )lua");
    std::vector<std::string> output;
    vimp::ResourceManager manager(world, [&](auto name, auto value) {
        output.emplace_back(std::string(name) + "/" + std::string(value));
    });
    manager.start(root);
    for (int i = 0; i < 3; ++i)
        EXPECT_TRUE(manager.tick(0.02).empty());
    EXPECT_EQ(output, (std::vector<std::string>{"one/one","two/two"}));
}

TEST_F(ResourceTest, IntersectsResourcePermissionsWithHostAndSide) {
    add("restricted", R"lua(
        if players.account or world or storage or net or files or state.subscribe("7","key") then missing() end
        console.info("restricted")
    )lua");
    add("regular", "if players.account then missing() end world.spawn_object(1,2,3) net.listen('hello')");
    const auto manifest = root / "restricted/resource.json";
    std::ofstream(manifest) << R"({
        "name":"restricted","script":"main.lua","clientScript":"client.lua",
        "serverPermissions":["world","storage","accounts"],"clientPermissions":["network"]
    })";
    std::ofstream(root / "restricted/client.lua")
        << "if players.account or world or storage or files or not net.listen('hello') then missing() end";
    vimp::ResourceManager server(world), client(nullptr);
    server.set_permissions("restricted", {false, false, true, true});
    server.start(root);
    EXPECT_EQ(world.entities().size(), 2U);
    EXPECT_TRUE(server.receive_network_event(7, "regular", "hello", true));
    EXPECT_FALSE(server.receive_network_event(7, "restricted", "hello", true));
    EXPECT_THROW(server.set_permissions("regular", {}), std::invalid_argument);
    client.start(root);
    EXPECT_TRUE(client.receive_network_event(7, "restricted", "hello", true));
    client.stop();
    for (auto invalid : {R"(["accounts"])", R"(["storage"])", R"(["world"])", R"(["network","network"])", R"(["all"])"}) {
        std::ofstream(manifest) << R"({"name":"restricted","clientScript":"client.lua","clientPermissions":)"
                                << invalid << "}";
        EXPECT_THROW(client.start(root), std::invalid_argument);
    }
}

TEST_F(ResourceTest, IsolatesCpuInstructionAndHeapBudgetsAcrossReload) {
    const char *compute = "function on_tick() local n=0 for i=1,2000 do n=n+i end end";
    const char *allocate = "function on_tick() local s='x' for i=1,19 do s=s..s end end";
    add("cycles", compute);
    add("instructions", compute);
    add("heap", allocate);
    add("neighbor", compute);
    add("normal", allocate);
    vimp::ResourceManager manager(world);
    manager.set_budget("cycles", {2048, 25, 1});
    manager.set_budget("instructions", {2048, 1, 0});
    manager.set_budget("heap", {512, 25, 0});
    EXPECT_THROW(manager.set_budget("normal", {0, 1, 1}), std::invalid_argument);
    manager.start(root);
    EXPECT_THROW(manager.set_budget("normal", {}), std::invalid_argument);
    for (int pass = 0; pass < 2; ++pass) {
        if (pass) {
            for (const auto *name : {"cycles", "heap", "instructions"})
                manager.reload_resource(name);
        }
        const auto failures = manager.tick(0.01);
        ASSERT_EQ(failures.size(), 3u);
        const auto rows = manager.resource_metrics();
        ASSERT_EQ(rows.size(), 5u);
        EXPECT_NE(rows[0].failure.find("CPU budget"), std::string::npos);
        EXPECT_NE(rows[1].failure.find("memory"), std::string::npos);
        EXPECT_NE(rows[2].failure.find("execution budget"), std::string::npos);
        EXPECT_TRUE(rows[3].active);
        EXPECT_TRUE(rows[4].active);
        EXPECT_TRUE(manager.tick(0.01).empty());
    }
    manager.stop();
    manager.set_budget("typo", {});
    EXPECT_THROW(manager.start(root), std::invalid_argument);
}

TEST_F(ResourceTest, KeepsFailureVisibleAfterTheFailingTick) {
    add("bad", "function on_tick() missing_function() end");
    add("dependent", "ready=true", {"bad"});
    add("solo", "ready=true");
    vimp::ResourceManager manager(world);
    manager.start(root);
    ASSERT_EQ(manager.tick(0.01).size(), 2U);
    EXPECT_TRUE(manager.tick(0.01).empty());
    const auto report = manager.resource_metrics();
    ASSERT_EQ(report.size(), 3U);
    EXPECT_FALSE(report[0].active);
    EXPECT_NE(report[0].failure.find("missing_function"), std::string::npos);
    EXPECT_FALSE(report[1].active);
    EXPECT_EQ(report[1].failure, "Dependency stopped");
    EXPECT_EQ(report[1].dependencies, (std::vector<std::string>{"bad"}));
    EXPECT_TRUE(report[2].active);
    EXPECT_TRUE(report[2].failure.empty());
}

TEST_F(ResourceTest, RecoversAfterQuotaFailureOnlyWhenExplicitlyReloaded) {
    add("solo", "console.info('started')");
    add("broken", R"lua(
        function on_tick()
            local data="x"
            for i=1,23 do data=data..data end
        end
    )lua");
    unsigned starts = 0;
    vimp::ResourceManager manager(world, [&](auto, auto) { ++starts; });
    manager.start(root);
    ASSERT_EQ(manager.tick(0.01).size(), 1U);
    const auto failed = manager.resource_metrics().front();
    EXPECT_NE(failed.failure.find("memory"), std::string::npos);
    EXPECT_EQ(failed.heap.bytes, 0U);
    add("broken", "bad_start()");
    EXPECT_THROW(manager.reload_resource("broken"), std::runtime_error);
    EXPECT_EQ(manager.resource_metrics().front().failure, failed.failure);
    add("broken", "net.listen('ok')");
    EXPECT_TRUE(manager.tick(0.02).empty());
    EXPECT_FALSE(manager.receive_network_event(7, "broken", "ok", true));
    manager.reload_resource("broken");
    EXPECT_TRUE(manager.resource_metrics().front().failure.empty());
    EXPECT_TRUE(manager.receive_network_event(7, "broken", "ok", true));
    EXPECT_EQ(starts, 1U);
}

TEST_F(ResourceTest, InvokesVersionedNativesWithEffectiveLuaAccess) {
    add("api", R"lua(
        local h=world.spawn_object(0,0,0)
        local v,e=native.call(2,1,1,"bad",4)
        local _,version=native.call(2,2,0,3,4)
        if v or e~="invalid_arguments" or version~="incompatible_version"
           or native.call(2,1,0,3,4)~=5 or not native.call(3,1,0,h)
           or native.call(3,1,0,h+1) then missing() end
        threads.create(function() console.info(native.call(1,1,0)) end)
    )lua");
    add("restricted", R"lua(
        local _,e=native.call(3,1,0,1)
        if e~="permission_denied" then missing() end
    )lua");
    std::ofstream(root / "api/resource.json")
        << R"({"name":"api","script":"main.lua","clientScript":"client.lua"})";
    std::ofstream(root / "api/client.lua") << R"lua(
        local _,e=native.call(3,1,0,1)
        if e~="wrong_context" or native.call(2,1,1,3,4)~=5 then missing() end
    )lua";
    std::vector<std::string> logs;
    vimp::ResourceManager server(world, [&](auto, auto text) { logs.emplace_back(text); });
    server.set_permissions("restricted", {false, false, false, false});
    server.start(root);
    EXPECT_TRUE(server.tick(0.01).empty());
    EXPECT_EQ(logs, (std::vector<std::string>{"VIMP"}));
    vimp::ResourceManager client(nullptr);
    EXPECT_NO_THROW(client.start(root));
}

TEST_F(ResourceTest, DeliversUiOnlyToItsClientOwner) {
    for (std::string name : {"badge", "phone"}) {
        add(name, R"lua(
            if files.read("index.html") ~= "<main>VIMP</main>" then missing() end
            nui.listen("show")
            function on_nui_message(owner, topic, value)
                nui.send("seen", value)
                return owner
            end
        )lua");
        std::ofstream(root / name / "resource.json") << nlohmann::json{
            {"name", name}, {"clientScript","main.lua"}, {"uiPage","index.html"}, {"files",{"index.html"}}};
        std::ofstream(root / name / "index.html") << "<main>VIMP</main>";
    }
    vimp::ResourceManager client(nullptr), server(world);
    client.start(root);
    server.start(root);
    for (std::string name : {"badge", "phone"}) {
        auto reply = client.ui_request(name, "show", true);
        ASSERT_TRUE(reply.result);
        EXPECT_EQ(std::get<std::string>(*reply.result), name);
        ASSERT_EQ(reply.messages.size(), 1U);
        EXPECT_TRUE(std::get<bool>(reply.messages.front().second));
        EXPECT_EQ(server.ui_request(name, "show", true).error, "unavailable");
    }
    EXPECT_TRUE(client.suspend_interface("badge", true));
    EXPECT_EQ(client.ui_request("badge", "show", true).error, "suspended");
    EXPECT_TRUE(client.ui_request("phone", "show", true).result);
    EXPECT_TRUE(client.suspend_interface("badge", false));
    EXPECT_TRUE(client.ui_request("badge", "show", true).result);
    EXPECT_TRUE(client.stop_resource("badge"));
    EXPECT_EQ(client.ui_request("badge", "show", true).error, "unavailable");
}

TEST_F(ResourceTest, StartsInDependencyOrderAndUnloadsOwnedObjects) {
    add("alpha", "world.spawn_object(1,0,0)", {"beta"});
    add("beta", "world.spawn_object(2,0,0)");
    vimp::ResourceManager resources(world);
    resources.start(root);
    EXPECT_EQ(resources.active_resources(), (std::vector<std::string>{"beta", "alpha"}));
    EXPECT_EQ(world.position(2), (vimp::Position{2, 0, 0}));
    EXPECT_EQ(world.position(3), (vimp::Position{1, 0, 0}));
    resources.stop();
    EXPECT_EQ(world.entities().size(), 1);
}

// ROCLIC
TEST_F(ResourceTest, RejectsCyclesAndRollsBackAFailedStart) {
    add("alpha", "world.spawn_object(1,0,0)", {"beta"});
    add("beta", "world.spawn_object(2,0,0)", {"alpha"});
    vimp::ResourceManager resources(world);
    EXPECT_THROW(resources.start(root), std::invalid_argument);
    EXPECT_EQ(world.entities().size(), 1);
    add("beta", "world.spawn_object(2,0,0)");
    add("crash", "world.spawn_object(3,0,0); function not_valid(");
    EXPECT_THROW(resources.start(root), std::runtime_error);
    EXPECT_TRUE(resources.active_resources().empty());
    EXPECT_EQ(world.entities().size(), 1);
}

TEST_F(ResourceTest, StopsDependentsOnTickFailureAndKeepsIndependentResources) {
    add("root", "world.spawn_object(1,0,0); function on_tick(dt) while true do end end");
    add("dependent", "world.spawn_object(2,0,0)", {"root"});
    add("independent", "world.spawn_object(3,0,0)");
    vimp::ResourceManager resources(world);
    resources.start(root);
    const auto errors = resources.tick(0.03);
    ASSERT_EQ(errors.size(), 2);
    EXPECT_EQ(errors.front().name, "root");
    EXPECT_EQ(errors.back().name, "dependent");
    EXPECT_EQ(resources.active_resources(), (std::vector<std::string>{"independent"}));
    EXPECT_EQ(world.entities().size(), 2);
}

TEST_F(ResourceTest, IgnoresPendingStorageResultAfterResourceRestart) {
    class ControlledStorage final : public vimp::ResourceStorage {
      public:
        std::optional<std::uint64_t> submit(std::uint64_t generation, std::string_view resource,
                                            vimp::StorageOperation, std::string_view,
                                            std::optional<vimp::ResourceSetting>) override {
            const auto id = static_cast<std::uint64_t>(requests.size()) + 1;
            requests.push_back({id, generation, std::string(resource), "ok", std::nullopt});
            return id;
        }

        void deliver(const std::function<bool(const vimp::StorageResult &)> &consumer) override {
            while (accepted < available && consumer(requests.at(accepted)))
                ++accepted;
        }

        std::vector<vimp::StorageResult> requests;
        std::size_t available = 0;
        std::size_t accepted = 0;
    } storage;

    add("ledger", R"(
        function on_start()
            storage.get("balance")
        end
        function on_tick(dt)
            world.spawn_object(1, 0, 0)
        end
        function on_storage_result(id, status, value)
            world.spawn_object(12, 0, 0)
        end
    )");
    vimp::ResourceManager resources(world);
    resources.set_storage(storage);
    resources.start(root);
    ASSERT_EQ(storage.requests.size(), 1);
    EXPECT_TRUE(resources.tick(0.03).empty());
    EXPECT_EQ(world.position(2), (vimp::Position{1, 0, 0}));

    resources.stop();
    ASSERT_EQ(world.entities().size(), 1);
    resources.start(root);
    ASSERT_EQ(storage.requests.size(), 2);
    ASSERT_NE(storage.requests.front().generation, storage.requests.back().generation);

    storage.available = 1;
    EXPECT_TRUE(resources.tick(0.03).empty());
    EXPECT_EQ(storage.accepted, 1);
    EXPECT_EQ(world.entities().size(), 2);

    storage.available = 2;
    EXPECT_TRUE(resources.tick(0.03).empty());
    EXPECT_EQ(storage.accepted, 2);
    const auto entities = world.entities();
    EXPECT_EQ(entities.size(), 4);
    EXPECT_EQ(std::ranges::count_if(entities, [](const auto &entity) {
                  return entity.position == vimp::Position{12, 0, 0};
              }), 1);
}

TEST_F(ResourceTest, RejectsScriptsOutsideTheDeclaredFolder) {
    add("alpha", "world.spawn_object(1,0,0)");
    std::ofstream(root / "alpha/resource.json") << R"({"name":"alpha","script":"../foreign.lua"})";
    std::ofstream(root / "foreign.lua") << "world.spawn_object(7,0,0)";
    vimp::ResourceManager resources(world);
    EXPECT_THROW(resources.start(root), std::invalid_argument);
    EXPECT_EQ(world.entities().size(), 1);
}

TEST_F(ResourceTest, StartsOnlySelectedResourcesAndTheirTransitiveDependencies) {
    add("base", "world.spawn_object(1,0,0)");
    add("layout", "world.spawn_object(2,0,0)", {"base"});
    add("beacon", "world.spawn_object(3,0,0)", {"layout"});
    add("extra", "world.spawn_object(4,0,0)");
    add("broken", "world.spawn_object(5,0,0)");
    std::ofstream(root / "broken/resource.json") << "{";
    vimp::ResourceManager resources(world);
    const std::vector<std::string> selected{"extra", "beacon", "base"};
    resources.start(root, selected);
    EXPECT_EQ(resources.active_resources(),
              (std::vector<std::string>{"extra", "base", "layout", "beacon"}));
    EXPECT_EQ(world.entities().size(), 5);
    resources.stop();
    resources.start(root, {});
    EXPECT_TRUE(resources.active_resources().empty());
    EXPECT_EQ(world.entities().size(), 1);
}

TEST_F(ResourceTest, RejectsAnIncompleteOrOversizedSelectionBeforeStartingAnyScript) {
    add("independent", "world.spawn_object(1,0,0)");
    add("broken", "world.spawn_object(2,0,0)", {"missing"});
    vimp::ResourceManager resources(world);
    const std::vector<std::string> missing{"independent", "broken"};
    EXPECT_THROW(resources.start(root, missing), std::invalid_argument);
    add("root", "world.spawn_object(3,0,0)", {"a", "b", "c", "d", "e", "f", "g"});
    std::vector<std::string> nested;
    for (int i = 0; i < 16; ++i) {
        nested.push_back("extra" + std::to_string(i));
        add(nested.back(), "world.spawn_object(5,0,0)");
    }
    add("a", "world.spawn_object(4,0,0)", nested);
    for (const auto *name : {"b", "c", "d", "e", "f", "g"})
        add(name, "world.spawn_object(4,0,0)");
    const std::vector<std::string> oversized{"independent", "root"};
    EXPECT_THROW(resources.start(root, oversized), std::invalid_argument);
    EXPECT_TRUE(resources.active_resources().empty());
    EXPECT_EQ(world.entities().size(), 1);
}

TEST_F(ResourceTest, ExposesOnlyTheSettingsOfTheRunningResource) {
    add("alpha", "world.spawn_object(settings.number('height') or -1,0,0)");
    add("beta", "world.spawn_object(settings.number('height') or -2,0,0)");
    const vimp::ResourceProfiles profiles{{"alpha", {{"height", 7.0}}}};
    vimp::ResourceManager resources(world, {}, profiles);
    resources.start(root);
    EXPECT_EQ(world.position(2), (vimp::Position{7, 0, 0}));
    EXPECT_EQ(world.position(3), (vimp::Position{-2, 0, 0}));
}

TEST_F(ResourceTest, RoutesTypedEventsOnlyToDirectDependencies) {
    add("receiver", R"lua(
        function on_resource_event(sender, topic, value)
            if sender ~= "emitter" then return end
            if topic == "flag" and value == false then console.info("flag received") end
            if topic == "number" and value == 123.5 then console.info("number received") end
            if topic == "text" and value == "quay" then console.info("text received") end
        end
    )lua",
        {"indirect"});
    add("indirect", "function on_resource_event() console.info('unexpected delivery') end");
    add("emitter", R"lua(
        function on_start()
            if events.emit("receiver", "flag", false)
                and events.emit("receiver", "number", 123.5)
                and events.emit("receiver", "text", "quay")
                and not events.emit("indirect", "text", "quay")
                and not events.emit("emitter", "text", "quay")
                and not events.emit("receiver", "flag", {})
                and not events.emit("receiver", "number", 1 / 0)
                and not events.emit("receiver", "text", nil)
                and not events.emit("receiver", "not valid", 1)
                and not events.emit("receiver", "number", 123.5) then
                console.info("validated")
            end
        end
    )lua",
        {"receiver"});
    std::vector<std::string> logs;
    vimp::ResourceManager resources(world, [&](std::string_view name, std::string_view message) {
        logs.emplace_back(std::string(name) + ": " + std::string(message));
    });
    resources.start(root);
    EXPECT_EQ(logs, (std::vector<std::string>{"emitter: validated"}));
    EXPECT_TRUE(resources.tick(0.01).empty());
    EXPECT_EQ(logs,
              (std::vector<std::string>{"emitter: validated", "receiver: flag received",
                                        "receiver: number received", "receiver: text received"}));
}

TEST_F(ResourceTest, ClientScriptRunsCommandsWithNoWorldOrPrivateStorage) {
    const auto original = world.entities().front();
    add("localui", "world.spawn_object(1,2,3)");
    std::ofstream(root / "localui/resource.json")
        << R"({"name":"localui","script":"main.lua","clientScript":"view.lua"})";
    std::ofstream(root / "localui/view.lua") << R"lua(
        if not world and not storage and not io and not os then
            commands.listen("show")
            function on_start() commands.run("show","ready") end
            function on_command(name,text) console.info(name .. " " .. text) end
        end
    )lua";
    std::vector<std::string> logs;
    vimp::ResourceManager client(nullptr, [&](std::string_view, std::string_view item) {
        logs.emplace_back(item);
    });
    client.start(root);
    ASSERT_TRUE(client.tick(0.01).empty());
    EXPECT_EQ(logs, (std::vector<std::string>{"show ready"}));
    ASSERT_EQ(world.entities().size(), 1U);
    EXPECT_EQ(world.position(original.id), original.position);
}

TEST_F(ResourceTest, SharedModulePrecedesEachSideAndStartWithIndependentState) {
    add("order", R"lua(mark("server")
        function on_start() mark("start") end)lua");
    std::ofstream(root / "order/resource.json")
        << R"({"name":"order","script":"main.lua","clientScript":"view.lua","sharedScript":"base.lua"})";
    std::ofstream(root / "order/base.lua") << R"lua(
        local seen = 0
        function mark(stage)
            seen = seen + 1
            console.info(stage .. seen)
        end
        mark("shared")
    )lua";
    std::ofstream(root / "order/view.lua") << R"lua(mark("client")
        function on_start() mark("start") end)lua";
    std::vector<std::string> logs;
    const auto log = [&](std::string_view, std::string_view item) { logs.emplace_back(item); };
    vimp::ResourceManager server(world, log), client(nullptr, log);
    server.start(root);
    client.start(root);
    EXPECT_EQ(logs, (std::vector<std::string>{"shared1", "server2", "start3",
                                              "shared1", "client2", "start3"}));
}

TEST_F(ResourceTest, SuspendedTaskCancellationIsLocalAndCannotCancelRunningSelf) {
    add("one", R"lua(
        local id
        id = threads.create(function()
            if not threads.cancel(id) then console.info("started") end
            threads.wait(0.02)
            console.info("unexpected")
        end)
        timers.after(0.02, function()
            if threads.cancel(id) and not threads.cancel(id) then console.info("cancelled") end
        end)
    )lua");
    add("two", R"lua(
        threads.create(function()
            threads.wait(0.02)
            console.info("completed")
        end)
    )lua", {"one"});
    std::vector<std::string> log;
    vimp::ResourceManager manager(world, [&](std::string_view resource, std::string_view message) {
        log.emplace_back(std::string(resource) + "/" + std::string(message));
    });
    manager.start(root);
    for (int i = 0; i < 5; ++i)
        ASSERT_TRUE(manager.tick(0.01).empty());
    EXPECT_EQ(log, (std::vector<std::string>{"one/started", "one/cancelled", "two/completed"}));
}

TEST_F(ResourceTest, RoutesConcurrentCallbacksAndErrorsToOriginalCaller) {
    add("service", R"lua(
        exports.provide("echo")
        function on_export(source, method, value)
            if value then return source .. value end
        end
    )lua");
    for (auto name : {"left", "right"})
        add(name, R"lua(
            local function done(provider, status, value)
                console.info(provider .. status .. (value or "empty"))
            end
            if callbacks.call("service", "missing", false, done) then console.info("bad") end
            callbacks.call("service", "echo", "first", done)
            callbacks.call("service", "echo", false, done)
            callbacks.call("service", "echo", "last", done)
            function on_export_result() console.info("bad") end
        )lua", {"service"});
    std::map<std::string, std::vector<std::string>> logs;
    vimp::ResourceManager manager(world, [&](std::string_view source, std::string_view text) {
        logs[std::string(source)].emplace_back(text);
    });
    manager.start(root);
    for (int i = 0; i < 5; ++i)
        ASSERT_TRUE(manager.tick(0.01).empty());
    for (std::string name : {"left", "right"})
        EXPECT_EQ(logs[name], (std::vector<std::string>{"serviceok" + name + "first",
                                                       "serviceno_resultempty",
                                                       "serviceok" + name + "last"}));
}

TEST_F(ResourceTest, DiagnosticsIdentifyResourceSourceAndLineWithoutStoppingNeighbor) {
    add("broken", R"lua(function on_tick()
        missing_function()
    end)lua");
    add("neighbor", "function on_tick() console.info('alive') end");
    unsigned alive = 0;
    vimp::ResourceManager manager(world, [&](auto name, auto message) {
        if (name == "neighbor" && message == "alive")
            ++alive;
    });
    manager.start(root);
    const auto failures = manager.tick(0.01);
    ASSERT_EQ(failures.size(), 1U);
    EXPECT_EQ(failures[0].name, "broken");
    EXPECT_NE(failures[0].reason.find("resource:2:"), std::string::npos);
    EXPECT_NE(failures[0].reason.find("missing_function"), std::string::npos);
    EXPECT_LE(failures[0].reason.size(), 240U);
    EXPECT_TRUE(manager.tick(0.01).empty());
    EXPECT_GE(alive, 1U);
}

TEST_F(ResourceTest, LiveReloadSwapsSubscriptionsAndRollsBackFailedStart) {
    add("dock", R"lua(
        world.spawn_object(1,2,3)
        net.listen("old")
        function on_network_event() console.info("old") end
    )lua");
    std::vector<std::string> logs;
    vimp::ResourceManager manager(world, [&](auto, auto text) { logs.emplace_back(text); });
    std::vector<std::string> selected{"dock"};
    unsigned sent = 0;
    manager.set_network_sender([&](auto, auto, auto, auto) { ++sent; return true; });
    const std::vector<vimp::PlayerSession> sessions{{7, "Guest"}};
    manager.start(root);
    ASSERT_TRUE(manager.receive_network_event(7, "dock", "old", true));
    add("dock", "world.spawn_object(4,5,6) net.send('7','test',true) missing()");
    EXPECT_THROW(manager.reload(root, selected), std::runtime_error);
    ASSERT_EQ(world.entities().size(), 2U);
    EXPECT_EQ(sent, 0U);
    EXPECT_TRUE(manager.tick(0.01, {sessions, 1}).empty());
    ASSERT_TRUE(manager.receive_network_event(7, "dock", "old", true));
    add("dock", R"lua(
        net.listen("new")
        function on_network_event(peer, key, value)
            console.info(key)
            net.send(peer, "test", value)
        end
    )lua");
    manager.reload(root, selected);
    EXPECT_EQ(world.entities().size(), 1U);
    EXPECT_FALSE(manager.receive_network_event(7, "dock", "old", true));
    EXPECT_TRUE(manager.receive_network_event(7, "dock", "new", true));
    EXPECT_TRUE(manager.tick(0.01, {sessions, 1}).empty());
    EXPECT_EQ(sent, 1U);
    EXPECT_EQ(logs, (std::vector<std::string>{"old", "new"}));
}

TEST_F(ResourceTest, LoadsOnlyTheLocalSideAndLimitsNetworkTopics) {
    add("layout", "world.spawn_object(4,0,0)");
    add("harbor", R"lua(
        net.listen("status")
        function on_network_event(peer, topic, value)
            if world and topic == "status" and value == 12 then
                console.info("server " .. peer .. " count " .. next_status_count())
            end
        end
    )lua",
        {"layout"});
    std::ofstream(root / "harbor/resource.json")
        << R"({"name":"harbor","script":"main.lua","clientScript":"client.lua","sharedScript":"shared.lua","dependencies":["layout"]})";
    std::ofstream(root / "harbor/client.lua") << R"lua(
        net.listen("status")
        function on_network_event(peer, topic, value)
            if not world and topic == "status" and value == 12 then
                console.info("client " .. peer .. " count " .. next_status_count())
            end
        end
    )lua";
    std::ofstream(root / "harbor/shared.lua") << R"lua(
        local count = 0
        function next_status_count()
            count = count + 1
            return count
        end
    )lua";
    std::vector<std::string> logs;
    const auto log = [&](std::string_view name, std::string_view message) {
        logs.emplace_back(std::string(name) + ": " + std::string(message));
    };
    vimp::ResourceManager server(world, log);
    vimp::ResourceManager client(nullptr, log);
    server.start(root);
    client.start(root);
    EXPECT_EQ(server.active_resources(), (std::vector<std::string>{"layout", "harbor"}));
    EXPECT_EQ(client.active_resources(), (std::vector<std::string>{"harbor"}));
    const vimp::PlayerSession player{17, "Player"};
    EXPECT_FALSE(server.receive_network_event(17, "harbor", "unregistered", 12.0));
    EXPECT_FALSE(client.receive_network_event(0, "layout", "status", 12.0));
    EXPECT_TRUE(server.receive_network_event(18, "harbor", "status", 12.0));
    EXPECT_TRUE(server.receive_network_event(17, "harbor", "status", 12.0));
    EXPECT_TRUE(client.receive_network_event(0, "harbor", "status", 12.0));
    EXPECT_TRUE(logs.empty());
    EXPECT_TRUE(server.tick(0.01, {{&player, 1}, 1}).empty());
    EXPECT_TRUE(client.tick(0.01).empty());
    EXPECT_EQ(logs,
              (std::vector<std::string>{"harbor: server 17 count 1", "harbor: client 0 count 1"}));
}

TEST_F(ResourceTest, CommandsInvokeDependencyExportsInLaterTicks) {
    add("service", R"lua(
        exports.provide("double")
        function on_export(source, name, value)
            if source == "caller" and name == "double" and value == 6 then return value * 2 end
        end
    )lua");
    add("unrelated", R"lua(exports.provide("double"))lua");
    add("caller", R"lua(
        commands.listen("calculate")
        commands.listen("echo")
        function on_command(name, text)
            if name == "echo" then console.info(text) end
            if name == "calculate" and text == "try" and
                not exports.call("unrelated", "double", 6) and
                not exports.call("service", "missing", 6) and
                exports.call("service", "double", 6) and
                exports.call("service", "double", 3) and
                commands.run("echo", "deferred") then
                console.info("queued")
            end
        end
        function on_export_result(provider, name, value)
            if provider == "service" and name == "double" then
                console.info(value == nil and "empty" or ("result " .. math.floor(value)))
            end
        end
    )lua",
        {"service"});
    std::vector<std::string> logs;
    vimp::ResourceManager resources(
        world, [&](std::string_view, std::string_view message) { logs.emplace_back(message); });
    resources.start(root);
    EXPECT_FALSE(resources.queue_command("caller:missing", ""));
    EXPECT_FALSE(resources.queue_command("caller:calculate", std::string(129, 'x')));
    EXPECT_TRUE(resources.queue_command("caller:calculate", "try"));
    EXPECT_TRUE(logs.empty());
    EXPECT_TRUE(resources.tick(0.02).empty());
    EXPECT_EQ(logs, (std::vector<std::string>{"queued"}));
    EXPECT_TRUE(resources.tick(0.02).empty());
    EXPECT_EQ(logs, (std::vector<std::string>{"queued", "deferred"}));
    EXPECT_TRUE(resources.tick(0.02).empty());
    EXPECT_EQ(logs, (std::vector<std::string>{"queued", "deferred", "result 12", "empty"}));
}
} // namespace
// ROCLIC
