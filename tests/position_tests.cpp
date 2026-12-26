// ROCLIC
#include "engine/synchronization/interpolation.hpp"
#include "engine/synchronization/interest.hpp"
#include "engine/synchronization/motion.hpp"
#include "engine/synchronization/positions.hpp"
#include <gtest/gtest.h>
#include <limits>

namespace p = vimp::protocol;

TEST(PositionProtocol, EncodesSignedCoordinatesInNetworkByteOrder) {
    const p::PositionSnapshot snapshot{1, 2, {{3, -1500, 2000, 0}}};
    const std::vector<std::uint8_t> expected{
        0x56, 0x49, 0x4d, 0x50, 0,    2,    7,    0, 0, 0,    0,    37, 0, 0, 0, 0, 0,
        0,    0,    1,    0,    0,    0,    0,    0, 0, 0,    2,    1,  0, 0, 0, 0, 0,
        0,    0,    3,    0xff, 0xff, 0xfa, 0x24, 0, 0, 0x07, 0xd0, 0,  0, 0, 0};
    EXPECT_EQ(p::encode(snapshot), expected);
    const auto decoded = p::decode(expected);
    ASSERT_TRUE(decoded);
    EXPECT_EQ(*decoded, p::Packet{snapshot});
    EXPECT_FALSE(p::reliable(p::Type::PositionSnapshot));
}

TEST(PositionProtocol, ChecksBoundsAndRejectsMalformedSnapshots) {
    p::PositionSnapshot max{1, 1, {}};
    for (std::uint64_t id = 1; id <= 11; ++id)
        max.entities.push_back({id, -p::max_position_mm, p::max_position_mm, 0});
    const auto valid = p::encode(max);
    EXPECT_EQ(valid.size(), 249);
    const auto decoded = p::decode(valid);
    ASSERT_TRUE(decoded);
    EXPECT_EQ(*decoded, p::Packet{max});
    auto malformed = valid;
    malformed[28] = 12;
    EXPECT_FALSE(p::decode(malformed));
    malformed = valid;
    malformed[28] = 10;
    EXPECT_FALSE(p::decode(malformed));
    malformed = valid;
    malformed[56] = 1; // Repeat the ID of the first entity.
    EXPECT_FALSE(p::decode(malformed));
    malformed = valid;
    malformed[37] = 0x7f; // Out-of-range first x coordinate.
    EXPECT_FALSE(p::decode(malformed));
    malformed = valid;
    malformed[19] = 0; // Zero session.
    EXPECT_FALSE(p::decode(malformed));
    EXPECT_FALSE(p::decode(std::span(valid).first(valid.size() - 1)));
    max.entities.push_back({12, 0, 0, 0});
    EXPECT_THROW(p::encode(max), std::invalid_argument);
}

TEST(PositionCapture, SortsAndQuantizesWorldPositions) {
    const vimp::Entity world[]{{42, {-1.2346, 0.0016, 1'000'000}}, {4, {0, 0, -1'000'000}}};
    const auto snapshot = vimp::capture_positions(world);
    ASSERT_TRUE(snapshot);
    const std::vector<p::EntityPosition> expected{{4, 0, 0, -p::max_position_mm},
                                                  {42, -1235, 2, p::max_position_mm}};
    EXPECT_EQ(*snapshot, expected);
}

TEST(PositionCapture, RejectsInvalidWorldInsteadOfSendingPartialState) {
    const vimp::Entity duplicate[]{{1, {}}, {1, {1, 0, 0}}};
    const vimp::Entity zero[]{{0, {}}};
    const vimp::Entity nonFinite[]{{1, {0, 0, std::numeric_limits<double>::infinity()}}};
    const vimp::Entity outOfBounds[]{{1, {1'000'001, 0, 0}}};
    EXPECT_FALSE(vimp::capture_positions(duplicate));
    EXPECT_FALSE(vimp::capture_positions(zero));
    EXPECT_FALSE(vimp::capture_positions(nonFinite));
    EXPECT_FALSE(vimp::capture_positions(outOfBounds));
    EXPECT_FALSE(vimp::capture_positions(std::vector<vimp::Entity>(12, {1, {}})));
}
// ROCLIC

TEST(PositionReplica, ReplacesFullStateAcrossLossAndIgnoresOldSequences) {
    std::optional<p::PositionSnapshot> state;
    ASSERT_TRUE(vimp::apply_latest_snapshot(state, {1, 3, {{7, 0, 0, 0}}}));
    EXPECT_FALSE(vimp::apply_latest_snapshot(state, {1, 2, {{7, 400, 0, 0}}}));
    EXPECT_FALSE(vimp::apply_latest_snapshot(state, {1, 3, {{7, 400, 0, 0}}}));
    ASSERT_EQ(state->entities.front().xMm, 0);
    const auto empty = p::decode(p::encode(p::PositionSnapshot{1, 9, {}}));
    ASSERT_TRUE(empty);
    ASSERT_TRUE(vimp::apply_latest_snapshot(state, std::get<p::PositionSnapshot>(*empty)));
    EXPECT_EQ(state->sequence, 9);
    EXPECT_TRUE(state->entities.empty());
}

TEST(WorldInterest, UsesCircularDistanceAndRetainsPreviouslyVisibleKindsNearTheBoundary) {
    using vimp::EntityKind;
    const std::vector<p::WorldEntity> world{
        {{1, -20000, -12000, 0}, EntityKind::Player},
        {{2, -12000, -4000, 50000}, EntityKind::Object},
        {{3, -6000, -6000, 0}, EntityKind::Vehicle},
        {{4, -12000, -3001, 0}, EntityKind::Unknown},
        {{5, -12000, -2999, 0}, EntityKind::Object},
    };
    vimp::WorldInterest interest(8);
    interest.rebuild(world);
    const vimp::MotionPoint center{-12000, -12000, 0};
    const std::span<const p::WorldEntity> entities(world);
    EXPECT_TRUE(std::ranges::equal(interest.select(world, center, 0, {}, world.size()),
                                   entities.first(2)));
    EXPECT_TRUE(std::ranges::equal(
        interest.select(world, center, 0, entities.subspan(2), world.size()), entities.first(4)));
}

TEST(WorldInterest, EqualDistanceCutoffUsesIdAndPreservesWireOrder) {
    using namespace vimp;
    const std::vector<protocol::WorldEntity> world{
        {{1, 0, -8000, 0}}, {{2, 8000, 0, 0}}, {{3, -8000, 0, 0}},
        {{4, 0, 8000, 0}}, {{5, 9000, 0, 0}}, {{6, 9001, 0, 0}}};
    WorldInterest index(8);
    index.rebuild(world);
    const auto all = std::span(world);
    EXPECT_TRUE(std::ranges::equal(index.select(world, {}, 0, {}, 2), all.first(2)));
    EXPECT_TRUE(std::ranges::equal(index.select(world, {}, 0, {}, 6), all.first(4)));
    EXPECT_TRUE(std::ranges::equal(index.select(world, {}, 0, world, 6), all.first(5)));
    const auto pinned = index.select(world, {}, 6, world, 3, 5);
    ASSERT_EQ(pinned.size(), 3u);
    EXPECT_EQ(pinned[0].position.id, 1u);
    EXPECT_EQ(pinned[1].position.id, 5u);
    EXPECT_EQ(pinned[2].position.id, 6u);
}

TEST(WorldInterest, BoundaryChurnAgainstFixedRadiusAtEqualCapacity) {
    constexpr std::size_t count = 48;
    constexpr int radius = 150;
    std::vector<p::WorldEntity> world, view;
    for (std::uint64_t id = 1; id <= count; ++id)
        world.push_back({{id, 0, 0, 0}, vimp::EntityKind::Pedestrian});
    vimp::WorldInterest interest(radius);
    bool prior = false;
    std::size_t fixedChanges = 0, changes = 0, retained = 0;
    for (int frame = 0; frame <= 100; ++frame) {
        const int x = frame == 100 ? 169000 : (frame % 2 ? 151000 : 149000);
        for (auto &entity : world)
            entity.position.xMm = x;
        interest.rebuild(world);
        const bool inside = x <= radius * 1000;
        auto next = interest.select(world, {}, 0, view, count);
        ASSERT_TRUE(next.empty() || next == world);
        if (frame > 0) {
            if (inside != prior)
                fixedChanges += count;
            if (next.empty() != view.empty())
                changes += count;
        }
        if (!inside)
            retained += next.size();
        prior = inside;
        view = std::move(next);
    }
    EXPECT_TRUE(view.empty());
    EXPECT_EQ(fixedChanges, 4752U);
    EXPECT_EQ(changes, 48U);
    EXPECT_EQ(retained, 2400U);
}

TEST(WorldInterest, PriorityBudgetTracksChangingNearestAcrossDenseFrames) {
    using vimp::EntityKind;
    std::vector<p::WorldEntity> world;
    for (std::uint64_t id = 1; id <= 1022; ++id)
        world.push_back({{id, static_cast<int>(id), 0, 0}, EntityKind::Object});
    world.push_back({{1023, 7000, 0, 0}, EntityKind::Player});
    world.push_back({{1024, 7000, 0, 0}, EntityKind::Vehicle});
    vimp::WorldInterest interest(8);
    interest.rebuild(world);
    std::vector<p::WorldEntity> view;
    for (int frame = 0; frame < 128; ++frame) {
        const int x = frame % 2 ? 1022 : 1;
        view = interest.select(world, {x, 0, 0}, 1023, view, 3, 1024);
        ASSERT_EQ(view.size(), 3U);
        EXPECT_EQ(view[0].position.xMm, x);
        EXPECT_EQ(view[1].position.id, 1023U);
        EXPECT_EQ(view[2].position.id, 1024U);
    }
    EXPECT_TRUE(interest.select(world, {}, 1023, view, 0, 1024).empty());
}

TEST(WorldInterest, PinsOwnedAndOccupiedEntitiesWithinTheRecipientLimit) {
    using vimp::EntityKind;
    const std::vector<p::WorldEntity> world{
        {{1, 0, 2000, 0}, EntityKind::Object},
        {{2, 0, -2000, 0}, EntityKind::Object},
        {{3, 20000, 0, 0}, EntityKind::Player},
        {{4, -20000, 0, 0}, EntityKind::Vehicle},
    };
    vimp::WorldInterest interest(8);
    interest.rebuild(world);
    EXPECT_EQ(interest.select(world, {}, 3, {}, 2, 4),
              (std::vector<p::WorldEntity>{world[2], world[3]}));
    EXPECT_EQ(interest.select(world, {}, 4, {}, 2, 4),
              (std::vector<p::WorldEntity>{world[0], world[3]}));
    EXPECT_EQ(interest.select(world, {}, 3, {}, 1, 4), (std::vector<p::WorldEntity>{world[2]}));
}

TEST(WorldInterpolation, PendingAndDeclinedExtensionsHideEarlyLinksWithoutLosingTheFrame) {
    vimp::WorldInterpolation playback;
    const auto origin = vimp::WorldInterpolation::TimePoint{};
    p::CatalogEntity item{1, vimp::EntityKind::Object};
    item.parent = 2;
    playback.receive({1, 1, {{1, 1000, 0, 0}, {2, 0, 0, 0}}}, origin, {&item, 1});
    for (auto mask : {0u, p::world_events_extension, p::attachment_extension}) {
        auto view = playback.sample(origin).value();
        view.apply_view(mask, 2, {0.25, 0, 0});
        const bool accepted = mask == p::attachment_extension;
        EXPECT_EQ(view.entities[0].parent, accepted ? 2u : 0u);
        EXPECT_EQ(view.entities[0].position.x, accepted ? 1.25 : 1.0);
        EXPECT_EQ(view.entities[1].position.x, 0.25);
    }
    EXPECT_EQ(playback.sample(origin)->entities[0].position.x, 1.0);
}

TEST(WorldInterpolation, VehicleBlendsShortestArcAndHoldsDiscretePartsUntilArrival) {
    using namespace std::chrono_literals;
    vimp::WorldInterpolation playback;
    const auto origin = vimp::WorldInterpolation::TimePoint{};
    p::CatalogEntity car{7, vimp::EntityKind::Vehicle};
    car.vehicle = {35900, 100, 300, 500};
    playback.receive({1, 1, {{7, 0, 0, 0}}}, origin, {&car, 1});
    car.vehicle = {100, 35900, 500, 1000};
    car.vehicle.openDoors = 3;
    playback.receive({1, 2, {{7, 10000, 0, 0}}}, origin + 100ms, {&car, 1});
    for (int t = 0; t < 100; ++t) {
        const auto current = playback.sample(origin + std::chrono::milliseconds(t));
        ASSERT_TRUE(current);
        const auto &item = current->entities.at(0);
        EXPECT_NEAR(item.position.x, t / 10.0, 1e-9);
        EXPECT_EQ(item.vehicle.yaw, (35900 + t * 2) % 36000);
        EXPECT_EQ(item.vehicle.pitch, (36100 - t * 2) % 36000);
        EXPECT_EQ(item.vehicle.roll, 300 + t * 2);
        EXPECT_EQ(item.vehicle.speedCmPerSec, 500 + t * 5);
        EXPECT_EQ(item.vehicle.openDoors, 0);
    }
    EXPECT_EQ(playback.sample(origin + 100ms)->entities[0].vehicle, car.vehicle);
}

TEST(WorldInterpolation, InterpolatesSharedEntitiesAndPreservesLifecycleBoundaries) {
    using namespace std::chrono_literals;
    vimp::WorldInterpolation interpolation;
    const auto now = vimp::WorldInterpolation::TimePoint{};
    EXPECT_FALSE(interpolation.sample(now));
    interpolation.receive({1, 2, {{1, 0, 0, 0}, {2, 0, 0, 0}}}, now);
    interpolation.receive({1, 5, {{1, 2000, -1000, 0}, {3, 0, 0, 0}}}, now + 100ms);
    interpolation.receive({1, 4, {{1, 4000, 0, 0}}}, now + 110ms);
    const auto half = interpolation.sample(now + 50ms);
    ASSERT_TRUE(half);
    EXPECT_EQ(half->sequence, 2);
    ASSERT_EQ(half->entities.size(), 2);
    EXPECT_EQ(half->entities.front().position, (vimp::Position{1.0, -0.5, 0}));
    EXPECT_EQ(half->entities.back().id, 2);
    const auto end = interpolation.sample(now + 200ms);
    ASSERT_TRUE(end);
    EXPECT_EQ(end->entities.front().position, (vimp::Position{2.0, -1.0, 0}));
    EXPECT_EQ(end->entities.back().id, 3);
}

TEST(WorldInterpolation, HoldsThePreviousPositionUntilTheShortBlendWindow) {
    using namespace std::chrono_literals;
    vimp::WorldInterpolation interpolation;
    const auto now = vimp::WorldInterpolation::TimePoint{};
    interpolation.receive({1, 1, {{1, 0, 0, 0}}}, now);
    interpolation.receive({1, 2, {{1, 1000, 0, 0}}}, now + 500ms);
    const auto holding = interpolation.sample(now + 349ms, 150ms);
    const auto blending = interpolation.sample(now + 425ms, 150ms);
    const auto arrived = interpolation.sample(now + 500ms, 150ms);
    ASSERT_TRUE(holding && blending && arrived);
    EXPECT_DOUBLE_EQ(holding->entities.front().position.x, 0.0);
    EXPECT_DOUBLE_EQ(blending->entities.front().position.x, 0.5);
    EXPECT_DOUBLE_EQ(arrived->entities.front().position.x, 1.0);
}

TEST(WorldInterpolation, ClampsToOldestRetainedFrameAndResets) {
    using namespace std::chrono_literals;
    vimp::WorldInterpolation interpolation;
    const auto now = vimp::WorldInterpolation::TimePoint{};
    for (std::uint64_t sequence = 1; sequence <= vimp::WorldInterpolation::capacity + 2; ++sequence)
        interpolation.receive({1, sequence, {}}, now + std::chrono::milliseconds(sequence));
    ASSERT_TRUE(interpolation.sample(now));
    EXPECT_EQ(interpolation.sample(now)->sequence, 3);
    interpolation.reset();
    EXPECT_FALSE(interpolation.sample(now + 100ms));
}

TEST(WorldInterpolation, AdjustsItsTargetWithoutRewindingPlayback) {
    using namespace std::chrono_literals;
    vimp::WorldInterpolation interpolation;
    const auto now = vimp::WorldInterpolation::TimePoint{};
    EXPECT_EQ(interpolation.playback_delay(), 150ms);
    EXPECT_EQ(interpolation.playback_time(now), now - 150ms);
    interpolation.observe_round_trip(20ms);
    EXPECT_EQ(interpolation.playback_delay(), 160ms);
    for (int i = 0; i < 12; ++i)
        interpolation.observe_round_trip(220ms);
    EXPECT_GT(interpolation.playback_delay(), 250ms);
    EXPECT_LE(interpolation.playback_delay(), 300ms);
    const auto slowed = interpolation.playback_time(now + 20ms);
    EXPECT_EQ(slowed, now - 135ms);
    EXPECT_EQ(interpolation.playback_time(now + 19ms), slowed);
    for (int i = 0; i < 80; ++i)
        interpolation.observe_round_trip(20ms);
    const auto settled = std::chrono::duration<double, std::milli>(interpolation.playback_delay());
    EXPECT_NEAR(settled.count(), 160.0, 0.1);
    EXPECT_EQ(interpolation.playback_time(now + 2s), now + 2s - interpolation.playback_delay());
    interpolation.reset();
    EXPECT_EQ(interpolation.playback_delay(), 150ms);
    EXPECT_EQ(interpolation.playback_time(now), now - 150ms);
}

TEST(WorldInterpolation, ResumesContinuouslyAfterHoldingAnIrregularStream) {
    using namespace std::chrono_literals;
    vimp::WorldInterpolation interpolation;
    const auto now = vimp::WorldInterpolation::TimePoint{};
    interpolation.receive({1, 1, {{1, 0, 0, 0}}}, now);
    interpolation.receive({1, 3, {{1, 1000, 0, 0}}}, now + 70ms);
    interpolation.receive({1, 2, {{1, 9000, 0, 0}}}, now + 100ms);
    const auto midway = interpolation.sample(interpolation.playback_time(now + 185ms));
    ASSERT_TRUE(midway);
    EXPECT_EQ(midway->sequence, 1);
    EXPECT_DOUBLE_EQ(midway->entities.front().position.x, 0.5);

    const auto heldTime = interpolation.playback_time(now + 475ms);
    const auto held = interpolation.sample(heldTime);
    ASSERT_TRUE(held);
    EXPECT_EQ(held->sequence, 3);
    EXPECT_DOUBLE_EQ(held->entities.front().position.x, 1.0);
    interpolation.receive({1, 6, {{1, 3000, 0, 0}, {2, 0, 0, 0}}}, now + 480ms);
    interpolation.receive({1, 7, {{1, 4100, 0, 0}, {2, 0, 0, 0}}}, now + 480ms);
    interpolation.receive({1, 7, {{1, 9000, 0, 0}}}, now + 490ms);
    const auto anchor = interpolation.sample(heldTime);
    const auto resumed = interpolation.sample(interpolation.playback_time(now + 480ms));
    ASSERT_TRUE(anchor && resumed);
    ASSERT_EQ(resumed->entities.size(), 1);
    EXPECT_DOUBLE_EQ(anchor->entities.front().position.x, held->entities.front().position.x);
    EXPECT_DOUBLE_EQ(resumed->entities.front().position.x, 1.1);
    const auto complete = interpolation.sample(interpolation.playback_time(now + 630ms));
    ASSERT_TRUE(complete);
    EXPECT_EQ(complete->sequence, 7);
    ASSERT_EQ(complete->entities.size(), 2);
    EXPECT_DOUBLE_EQ(complete->entities.front().position.x, 4.1);
    EXPECT_EQ(complete->entities.back().id, 2);
}

TEST(MotionPrediction, CorrectsStateAndReplaysOnlyUnacknowledgedCommands) {
    vimp::LocalPrediction prediction({0, 0, 0});
    prediction.record(vimp::MoveDirection::East);
    prediction.record(vimp::MoveDirection::North);
    EXPECT_EQ(prediction.predicted(), (vimp::MotionPoint{250, 250, 0}));
    ASSERT_TRUE(prediction.reconcile(1, {100, 0, 0}));
    EXPECT_EQ(prediction.predicted(), (vimp::MotionPoint{100, 250, 0}));
    EXPECT_FALSE(prediction.reconcile(0, {0, 0, 0}));
    EXPECT_FALSE(prediction.reconcile(3, {0, 0, 0}));
    ASSERT_TRUE(prediction.reconcile(2, {100, 250, 0}));
    EXPECT_EQ(prediction.predicted(), prediction.authoritative());
}

TEST(MotionPrediction, LimitsPendingCommandsAndClampsCoordinates) {
    vimp::LocalPrediction prediction({p::max_position_mm - 100, 0, 0});
    for (std::size_t i = 0; i < vimp::max_pending_moves; ++i)
        prediction.record(vimp::MoveDirection::East);
    EXPECT_EQ(prediction.predicted().xMm, p::max_position_mm);
    EXPECT_FALSE(prediction.ready_to_issue());
    ASSERT_TRUE(prediction.reconcile(1, {p::max_position_mm, 0, 0}));
    EXPECT_TRUE(prediction.ready_to_issue());
}
// ROCLIC
