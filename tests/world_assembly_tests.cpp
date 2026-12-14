// ROCLIC
#include "engine/synchronization/world_assembly.hpp"
#include <gtest/gtest.h>

namespace {
namespace p = vimp::protocol;

p::WorldFragment first(std::uint64_t sequence) {
    p::WorldFragment fragment{1, sequence, 11, 0, {}};
    for (std::uint64_t id = 1; id <= p::world_fragment_capacity; ++id)
        fragment.entities.push_back({{id, 0, 0, 0}, vimp::EntityKind::Object});
    return fragment;
}

p::WorldFragment last(std::uint64_t sequence) {
    return {1, sequence, 11, 10, {{{11, 1200, 0, 0}, vimp::EntityKind::Vehicle}}};
}

TEST(WorldAssembly, AcceptsReorderingAndPublishesOnlyACompleteFrame) {
    vimp::WorldAssembly assembly;
    EXPECT_EQ(assembly.accept(last(1)).value(), std::nullopt);
    EXPECT_EQ(assembly.accept(last(1)).value(), std::nullopt);
    const auto complete = assembly.accept(first(1));
    ASSERT_TRUE(complete && *complete);
    EXPECT_EQ((**complete).positions.entities.size(), 11);
    EXPECT_EQ((**complete).catalog.back().kind, vimp::EntityKind::Vehicle);
    EXPECT_EQ(assembly.accept(first(1)).value(), std::nullopt);
}

// ROCLIC
TEST(WorldAssembly, SupersedesLostFragmentsWithoutMixingSequences) {
    vimp::WorldAssembly assembly;
    EXPECT_EQ(assembly.accept(first(1)).value(), std::nullopt);
    EXPECT_EQ(assembly.accept(last(2)).value(), std::nullopt);
    EXPECT_EQ(assembly.accept(last(1)).value(), std::nullopt);
    const auto complete = assembly.accept(first(2));
    ASSERT_TRUE(complete && *complete);
    EXPECT_EQ((**complete).positions.sequence, 2);
    const auto empty = assembly.accept({1, 3, 0, 0, {}});
    ASSERT_TRUE(empty && *empty);
    EXPECT_TRUE((**empty).positions.entities.empty());
}

TEST(WorldAssembly, RejectsConflictingDuplicatesAndCrossFragmentIds) {
    vimp::WorldAssembly assembly;
    auto fragment = last(1);
    EXPECT_EQ(assembly.accept(fragment).value(), std::nullopt);
    fragment.entities.front().position.xMm = 100;
    EXPECT_FALSE(assembly.accept(fragment));
    fragment = last(2);
    fragment.entities.front().position.id = 10;
    EXPECT_EQ(assembly.accept(fragment).value(), std::nullopt);
    EXPECT_FALSE(assembly.accept(first(2)));
}

TEST(WorldAssembly, RejectsInvalidBoundsWithoutReplacingPendingWorld) {
    vimp::WorldAssembly assembly;
    EXPECT_EQ(assembly.accept(last(1)).value(), std::nullopt);
    auto oversized = first(2);
    oversized.total = static_cast<std::uint8_t>(p::max_world_entities + 1);
    EXPECT_FALSE(assembly.accept(oversized));
    auto invalidOffset = last(2);
    invalidOffset.start = 11;
    EXPECT_FALSE(assembly.accept(invalidOffset));
    auto differentSession = first(1);
    differentSession.session = 2;
    EXPECT_FALSE(assembly.accept(differentSession));

    const auto complete = assembly.accept(first(1));
    ASSERT_TRUE(complete && *complete);
    EXPECT_EQ((**complete).positions.session, 1U);
    EXPECT_EQ((**complete).positions.entities.size(), 11);
}

TEST(WorldAssembly, ReconstructsIndependentDeltasFromAnUnchangedBaseline) {
    using vimp::EntityKind;
    const vimp::WorldBaseline baseline{1, {{{1, 0, 0, 0}, EntityKind::Object},
                                           {{2, 1000, 0, 0}, EntityKind::Unknown}}};
    vimp::WorldAssembly assembly;
    const auto full = assembly.accept({1, 1, 2, 0, baseline.entities}, true);
    ASSERT_TRUE(full && *full);
    std::vector<p::WorldEntity> changed{{{2, 2000, 0, 0}, EntityKind::Vehicle},
                                        {{3, 3000, 0, 0}, EntityKind::Player}};
    const auto delta = vimp::make_world_delta(1, 4, baseline, changed);
    ASSERT_TRUE(delta);
    const auto updated = assembly.accept_delta(*delta);
    ASSERT_TRUE(updated && *updated);
    EXPECT_EQ((**updated).positions.entities,
              (std::vector<p::EntityPosition>{{2, 2000, 0, 0}, {3, 3000, 0, 0}}));
    EXPECT_EQ((**updated).catalog, (std::vector<p::CatalogEntity>{{2, EntityKind::Vehicle},
                                                                  {3, EntityKind::Player}}));
    EXPECT_EQ(assembly.accept_delta(*delta).value(), std::nullopt);
    EXPECT_FALSE(assembly.accept_delta({1, 5, 1, {{4, std::nullopt}}}));
    const auto revert = assembly.accept_delta({1, 6, 1, {}});
    ASSERT_TRUE(revert && *revert);
    EXPECT_EQ((**revert).positions.entities, (**full).positions.entities);
    EXPECT_EQ((**revert).catalog, (**full).catalog);

    EXPECT_EQ(assembly.accept_delta({1, 8, 7, {}}).value(), std::nullopt);
    EXPECT_EQ(assembly.missing_baselines(), 1U);
    ASSERT_TRUE(assembly.accept({1, 9, 0, 0, {}}, true).value());
    const auto recovered = assembly.accept_delta({1, 10, 9, {{4, vimp::MotionPoint{}}}});
    ASSERT_TRUE(recovered && *recovered);
    EXPECT_EQ((**recovered).positions.entities, (std::vector<p::EntityPosition>{{4, 0, 0, 0}}));
}

TEST(WorldAssembly, FallsBackWhenAWorldDeltaWouldExceedThePacketLimit) {
    std::vector<p::WorldEntity> entities;
    for (std::uint64_t id = 1; id <= 10; ++id)
        entities.push_back({{id, 1, 2, 3}, vimp::EntityKind::Vehicle});
    const vimp::WorldBaseline baseline{1, {}};
    ASSERT_TRUE(vimp::make_world_delta(1, 2, baseline, entities));
    entities.push_back({{11, 1, 2, 3}, vimp::EntityKind::Vehicle});
    EXPECT_FALSE(vimp::make_world_delta(1, 2, baseline, entities));
}
} // namespace
// ROCLIC
