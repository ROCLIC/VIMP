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
