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
