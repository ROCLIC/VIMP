// ROCLIC
#include "adapters/mock/mock_game_adapter.hpp"
#include "adapters/mock/mock_scenario.hpp"
#include "engine/entities/entity_store.hpp"
#include <gtest/gtest.h>
#include <limits>

TEST(Entities, ReusedSlotGetsNewGenerationAndRejectsOldId) {
    vimp::EntityStore world(1);
    const auto first = world.spawn({1, 2, 3});
    ASSERT_TRUE(first);
    ASSERT_TRUE(world.despawn(*first));
    const auto replacement = world.spawn({4, 5, 6});
    ASSERT_TRUE(replacement);
    EXPECT_EQ(static_cast<std::uint32_t>(*first), static_cast<std::uint32_t>(*replacement));
    EXPECT_NE(*first, *replacement);
    EXPECT_FALSE(world.position(*first));
    EXPECT_FALSE(world.update(*first, {7, 8, 9}));
    EXPECT_FALSE(world.despawn(*first));
    EXPECT_EQ(world.position(*replacement), (vimp::Position{4, 5, 6}));
}
// ROCLIC

TEST(Entities, ReusedActorSlotClearsEveryOptionalComponentAndRejectsStaleWrites) {
    vimp::EntityStore store(1);
    vimp::EntityId previous = 0;
    for (int cycle = 0; cycle < 1024; ++cycle) {
        const auto id = store.spawn({}, vimp::EntityKind::Npc);
        ASSERT_TRUE(id);
        ASSERT_NE(*id, previous);
        EXPECT_FALSE(store.set_health(previous, 1));
        EXPECT_FALSE(store.set_equipment(previous, vimp::Equipment::Radio));
        EXPECT_FALSE(store.set_animation(previous, {vimp::Clip::Wave, 2}));
        EXPECT_FALSE(store.set_state(previous, vimp::EntityState::Talking));
        const auto fresh = store.find(*id);
        ASSERT_TRUE(fresh);
        EXPECT_EQ(fresh->status, vimp::ActorStatus{});
        EXPECT_EQ(fresh->animation, vimp::Animation{});
        EXPECT_EQ(fresh->state, vimp::EntityState::Idle);
        ASSERT_TRUE(store.set_state(*id, vimp::EntityState::Working));
        ASSERT_TRUE(store.set_equipment(*id, vimp::Equipment::Backpack));
        ASSERT_TRUE(store.set_health(*id, 24));
        ASSERT_TRUE(store.set_animation(*id, {vimp::Clip::Nod, 30}));
        if (cycle % 2)
            store.clear();
        else
            ASSERT_TRUE(store.despawn(*id));
        EXPECT_FALSE(store.find(*id));
        previous = *id;
    }
}

TEST(Entities, LifecycleRejectsInvalidTransitionsBeforeActivationAndAfterRetirement) {
    using namespace std::chrono_literals;
    using enum vimp::EntityState;
    vimp::MockGameAdapter world(false, 1);
    const auto now = vimp::MockGameAdapter::Clock::time_point{};
    EXPECT_THROW(world.spawn_entity({}), std::logic_error);
    world.initialize();
    EXPECT_THROW(world.initialize(), std::logic_error);
    const auto id = world.spawn_temporary({}, vimp::EntityKind::Npc, 1s, now);
    ASSERT_TRUE(id);
    ASSERT_TRUE(world.is_temporary(*id));
    EXPECT_EQ(world.entities().front().state, Idle);
    ASSERT_TRUE(world.set_state(*id, Working));
    EXPECT_FALSE(world.set_state(*id, Driving));
    EXPECT_EQ(world.entities().front().state, Working);
    ASSERT_TRUE(world.set_state(*id, Talking));
    ASSERT_TRUE(world.set_state(*id, Idle));
    EXPECT_EQ(world.expire(now + 999ms), 0U);
    EXPECT_EQ(world.expire(now + 1s), 1U);
    EXPECT_EQ(world.expire(now + 2s), 0U);
    EXPECT_FALSE(world.is_temporary(*id));
    EXPECT_FALSE(world.set_state(*id, Working));
    EXPECT_FALSE(world.despawn_entity(*id));
    EXPECT_TRUE(world.entities().empty());
    world.shutdown();
    EXPECT_THROW(world.update_entity(*id, {}), std::logic_error);
}

TEST(Entities, FleetRetirementKeepsUnrelatedVehiclesAndRejectsRecycledIds) {
    vimp::MockGameAdapter world(false);
    world.initialize();
    vimp::MockScenario fleet(world, 3);
    const auto first = fleet.vehicles()[0], middle = fleet.vehicles()[1], last = fleet.vehicles()[2];
    ASSERT_TRUE(fleet.retire_vehicle(middle));
    EXPECT_FALSE(world.position(middle));
    EXPECT_FALSE(fleet.retire_vehicle(middle));
    const auto external = world.spawn_entity({}, vimp::EntityKind::Vehicle);
    ASSERT_TRUE(external);
    EXPECT_FALSE(fleet.retire_vehicle(*external));
    ASSERT_TRUE(world.despawn_entity(first));
    fleet.tick(std::chrono::milliseconds(1));
    ASSERT_EQ(fleet.vehicles().size(), 1U);
    EXPECT_EQ(fleet.vehicle(), last);
    ASSERT_TRUE(fleet.retire_vehicle(last));
    EXPECT_FALSE(fleet.vehicle());
    EXPECT_TRUE(fleet.vehicles().empty());
    EXPECT_TRUE(world.position(*external));
}

TEST(Entities, VehicleAccelerationIntegratesDistanceAndClampsAtCruiseLimit) {
    using namespace std::chrono_literals;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const auto car = world.spawn_entity({}, vimp::EntityKind::Vehicle).value();
    const auto slow = world.spawn_entity({}, vimp::EntityKind::Vehicle).value();
    for (int step = 0; step < 100; ++step)
        ASSERT_TRUE(world.accelerate_vehicle(slow, 1, 10ms));
    EXPECT_EQ(world.vehicle_state(slow)->speedCmPerSec, 1);
    EXPECT_NEAR(world.position(slow)->y, 0.005, 1e-10);
    EXPECT_FALSE(world.accelerate_vehicle(car, 2001, 1s));
    EXPECT_FALSE(world.accelerate_vehicle(car, 100, 0ms));
    EXPECT_FALSE(world.accelerate_vehicle(car, 100, 1001ms));
    ASSERT_TRUE(world.accelerate_vehicle(car, 400, 1s));
    EXPECT_EQ(world.vehicle_state(car)->speedCmPerSec, 400);
    EXPECT_DOUBLE_EQ(world.position(car)->y, 2.0);
    for (int step = 0; step < 20; ++step)
        ASSERT_TRUE(world.accelerate_vehicle(car, 400, 50ms));
    EXPECT_EQ(world.vehicle_state(car)->speedCmPerSec, 800);
    EXPECT_NEAR(world.position(car)->y, 8.0, 1e-9);
    ASSERT_TRUE(world.set_vehicle(car, {0, 0, 0, 14900}));
    ASSERT_TRUE(world.accelerate_vehicle(car, 200, 1s));
    EXPECT_EQ(world.vehicle_state(car)->speedCmPerSec, 15000);
    EXPECT_DOUBLE_EQ(world.position(car)->y, 157.75);
    ASSERT_TRUE(world.update_entity(car, {0, 999999, 0}));
    EXPECT_FALSE(world.accelerate_vehicle(car, 0, 1s));
    EXPECT_EQ(world.position(car)->y, 999999);
}

TEST(Entities, BrakingStopsAtZeroWithoutReverseOrResidualTravel) {
    using namespace std::chrono_literals;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const auto car = world.spawn_entity({}, vimp::EntityKind::Vehicle).value();
    ASSERT_TRUE(world.set_vehicle(car, {9000, 0, 0, 1000}));
    EXPECT_FALSE(world.brake_vehicle(car, -1, 1s));
    EXPECT_FALSE(world.brake_vehicle(car, 2001, 1s));
    EXPECT_FALSE(world.brake_vehicle(car, 500, 0ms));
    EXPECT_FALSE(world.brake_vehicle(car, 0, 1s));
    ASSERT_TRUE(world.brake_vehicle(car, 500, 1s));
    EXPECT_EQ(world.vehicle_state(car)->speedCmPerSec, 500);
    EXPECT_DOUBLE_EQ(world.position(car)->x, 7.5);
    ASSERT_TRUE(world.brake_vehicle(car, 1000, 1s));
    EXPECT_EQ(world.vehicle_state(car)->speedCmPerSec, 0);
    EXPECT_DOUBLE_EQ(world.position(car)->x, 8.75);
    const auto stopped = world.position(car);
    ASSERT_TRUE(world.brake_vehicle(car, 1000, 1s));
    EXPECT_EQ(world.position(car), stopped);
}

TEST(Entities, RepeatedFleetCreationAndRestoreKeepOneLiveVehiclePerSlot) {
    vimp::MockGameAdapter world(false, 4);
    world.initialize();
    vimp::MockScenario fleet(world, 3);
    const auto original = fleet.ensure_vehicle(2).value();
    EXPECT_FALSE(fleet.ensure_vehicle(0));
    EXPECT_FALSE(fleet.ensure_vehicle(4));
    ASSERT_TRUE(world.customize_vehicle(original, 0x233344, 2));
    ASSERT_TRUE(world.update_entity(original, {8, 1, 0}));
    EXPECT_EQ(fleet.ensure_vehicle(2), original);
    ASSERT_TRUE(fleet.retire_vehicle(original));
    const auto blocker = world.spawn_entity({}).value();
    EXPECT_FALSE(fleet.ensure_vehicle(2));
    ASSERT_TRUE(world.despawn_entity(blocker));
    const auto active = fleet.ensure_vehicle(2).value();
    ASSERT_NE(active, original);
    for (int retry = 0; retry < 100; ++retry)
        EXPECT_EQ(fleet.ensure_vehicle(2), active);
    EXPECT_EQ(fleet.vehicles().size(), 3U);
    EXPECT_EQ(fleet.vehicles()[1], active);
    EXPECT_EQ(world.entities().size(), 4U);
    EXPECT_EQ(world.position(active), (vimp::Position{8, 1, 0}));
    EXPECT_EQ(world.vehicle_state(active)->paintRgb, 0x233344U);
}

TEST(Entities, VehicleMotionTransitionsPreserveInertiaUntilBraked) {
    using namespace std::chrono_literals;
    using enum vimp::VehicleMotion;
    vimp::MockGameAdapter world(false);
    world.initialize();
    const auto car = world.spawn_entity({}, vimp::EntityKind::Vehicle).value();
    EXPECT_EQ(world.vehicle_motion(car), Idling);
    ASSERT_TRUE(world.set_engine(car, false));
    EXPECT_EQ(world.vehicle_motion(car), Parked);
    ASSERT_TRUE(world.set_engine(car, true));
    ASSERT_TRUE(world.accelerate_vehicle(car, 1, 10ms));
    EXPECT_EQ(world.vehicle_motion(car), Powered);
    ASSERT_TRUE(world.set_engine(car, false));
    EXPECT_EQ(world.vehicle_motion(car), Coasting);
    ASSERT_TRUE(world.brake_vehicle(car, 100, 10ms));
    EXPECT_EQ(world.vehicle_motion(car), Parked);
    ASSERT_TRUE(world.set_engine(car, true));
    ASSERT_TRUE(world.accelerate_vehicle(car, 500, 1s));
    ASSERT_TRUE(world.damage_vehicle(car, 100));
    EXPECT_EQ(world.vehicle_motion(car), Coasting);
    const auto before = world.position(car)->y;
    ASSERT_TRUE(world.accelerate_vehicle(car, 0, 1s));
    EXPECT_NEAR(world.position(car)->y - before, 5.0, 1e-9);
    ASSERT_TRUE(world.brake_vehicle(car, 500, 1s));
    EXPECT_EQ(world.vehicle_motion(car), Disabled);
    ASSERT_TRUE(world.despawn_entity(car));
    EXPECT_FALSE(world.vehicle_motion(car));
}

TEST(Entities, BoundsCapacityAndPreservesWorldOnInvalidPosition) {
    vimp::EntityStore world(1);
    EXPECT_THROW(world.spawn({0, std::numeric_limits<double>::quiet_NaN(), 0}),
                 std::invalid_argument);
    EXPECT_TRUE(world.entities().empty());
    const auto id = world.spawn({1, 2, 3});
    ASSERT_TRUE(id);
    EXPECT_FALSE(world.spawn({4, 5, 6}));
    EXPECT_THROW(world.update(*id, {1'000'001, 0, 0}), std::invalid_argument);
    EXPECT_EQ(world.position(*id), (vimp::Position{1, 2, 3}));
}

TEST(Entities, AdapterRestartInvalidatesEarlierReferences) {
    vimp::MockGameAdapter world;
    world.initialize();
    const auto first = world.entities().front().id;
    world.shutdown();
    world.initialize();
    const auto entities = world.entities();
    ASSERT_EQ(entities.size(), 1);
    EXPECT_NE(entities.front().id, first);
    EXPECT_FALSE(world.position(first));
    EXPECT_FALSE(world.update_entity(first, {}));
}

TEST(Entities, DemoScenarioIsOptionalAndKeepsItsOwnEntities) {
    vimp::MockGameAdapter world(false);
    world.initialize();
    ASSERT_TRUE(world.entities().empty());
    vimp::MockScenario demo(world);
    ASSERT_TRUE(demo.vehicle());
    ASSERT_EQ(world.entities().size(), 2);
    const auto walker = world.spawn_entity({}, vimp::EntityKind::Player);
    ASSERT_TRUE(walker);
    demo.tick(std::chrono::seconds(2));
    EXPECT_EQ(world.entities().size(), 4);
    demo.tick(std::chrono::seconds(4));
    EXPECT_EQ(world.entities().size(), 3);
    EXPECT_EQ(world.position(*walker), (vimp::Position{}));
    EXPECT_EQ(world.position(*demo.vehicle()), (vimp::Position{-4, -4, 0}));
}

TEST(Entities, DemoFleetUsesRestoredPositionsAndClearsPartialSpawnsOnFailure) {
    vimp::MockGameAdapter world(false, 3);
    world.initialize();
    EXPECT_THROW((void)vimp::MockScenario(world, 3), std::runtime_error);
    ASSERT_TRUE(world.entities().empty());
    const std::optional<vimp::Position> restored[]{vimp::Position{7, 5, 1}, std::nullopt};
    const vimp::MockScenario scenario(world, 2, restored);
    ASSERT_EQ(scenario.vehicles().size(), 2U);
    EXPECT_EQ(world.position(scenario.vehicles()[0]), restored[0]);
    EXPECT_EQ(world.position(scenario.vehicles()[1]), (vimp::Position{2, -4, 0}));
}
// ROCLIC
