// ROCLIC
#include "engine/synchronization/world_assembly.hpp"
#include "engine/synchronization/interest.hpp"
#include <algorithm>
#include <random>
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

TEST(WorldAssembly, ReorderedRefreshConvergesAfterLossAcrossBoundedViews) {
    for (const unsigned count : {16u, 64u, 256u}) {
        SCOPED_TRACE(count);
        std::vector<p::WorldEntity> entities;
        for (unsigned i = 0; i < count; ++i)
            entities.push_back({{i + 1, static_cast<int>(i * 100), 0, 0}, vimp::EntityKind::Object});
        vimp::WorldInterest index(100);
        index.rebuild(entities);
        EXPECT_THROW(index.select(std::span(entities).first(count - 1), {}, 0, {}, 64),
                     std::invalid_argument);
        for (unsigned offset = 0; offset < count; offset += p::max_world_entities) {
            const auto n = std::min<std::size_t>(count - offset, p::max_world_entities);
            const vimp::MotionPoint center{static_cast<int>((offset + n / 2) * 100 - 50), 0, 0};
            const auto view = index.select(entities, center, 0, {}, n);
            ASSERT_EQ(view.size(), n);
            vimp::WorldAssembly receiver;
            std::vector<p::WorldFragment> chunks;
            for (std::size_t i = 0; i < n; i += p::world_fragment_capacity) {
                const auto end = std::min(n, i + p::world_fragment_capacity);
                chunks.push_back({1, 1, static_cast<std::uint8_t>(n), static_cast<std::uint8_t>(i),
                                  {view.data() + i, view.data() + end}});
            }
            const auto delayed = chunks.front();
            unsigned published = 0;
            for (auto &part : chunks) {
                if (part.start != 0) {
                    const auto partial = receiver.accept(part);
                    ASSERT_TRUE(partial && !*partial);
                }
                part.sequence = 2;
                for (auto &entry : part.entities)
                    entry.position.yMm = 123;
            }
            std::ranges::reverse(chunks);
            for (const auto &part : chunks) {
                const auto bytes = p::encode(part);
                const auto packet = p::decode(bytes);
                ASSERT_TRUE(packet);
                const auto result = receiver.accept(std::get<p::WorldFragment>(*packet));
                ASSERT_TRUE(result);
                if (*result) {
                    ++published;
                    const auto &received = (**result).positions.entities;
                    ASSERT_EQ(received.size(), n);
                    for (std::size_t j = 0; j < n; ++j) {
                        auto truth = entities[offset + j].position;
                        truth.yMm = 123;
                        EXPECT_EQ(received[j], truth);
                    }
                }
                const auto stale = receiver.accept(delayed);
                EXPECT_TRUE(stale && !*stale);
            }
            EXPECT_EQ(published, 1u);
        }
    }
}

TEST(WorldAssembly, AttachmentNegotiationPreservesFullAndDeltaGraphs) {
    constexpr auto caps = p::view_capabilities(p::extension_capability, p::attachment_extension);
    static_assert((caps & p::attachment_view) && !(caps & p::extension_capability));
    using enum vimp::EntityKind;
    p::WorldFragment frame{3, 1, 2, 0, {{{1, 0, 0, 0}, Object}, {{2, 3, 0, 0}, Object}},
                           p::attachment_field};
    frame.entities[1].parent = 1;
    const auto bytes = p::encode(frame);
    EXPECT_FALSE(p::decode(bytes, false, p::supported_capabilities));
    const auto decoded = p::decode(bytes, false, caps);
    ASSERT_TRUE(decoded);
    ASSERT_EQ(std::get<p::WorldFragment>(*decoded), frame);
    vimp::WorldAssembly receiver;
    const auto received = receiver.accept(frame, true);
    ASSERT_TRUE(received && *received);
    EXPECT_EQ((*received)->catalog[1].parent, 1u);
    const vimp::WorldBaseline base{1, frame.entities};
    auto changed = frame.entities;
    changed[1].position.xMm = 7;
    const auto delta = vimp::make_world_delta(3, 2, base, changed);
    ASSERT_TRUE(delta);
    const auto encoded = p::encode(*delta);
    EXPECT_FALSE(p::decode(encoded, false, p::supported_capabilities));
    const auto result = p::decode(encoded, false, caps);
    ASSERT_TRUE(result);
    const auto moved = receiver.accept_delta(std::get<p::WorldDelta>(*result));
    ASSERT_TRUE(moved && *moved);
    EXPECT_EQ((*moved)->catalog[1].parent, 1u);
    EXPECT_FALSE(receiver.accept_delta({3, 3, 1, {{1, std::nullopt}}}));
    changed[1].parent = 0;
    const auto detached = receiver.accept_delta(vimp::make_world_delta(3, 4, base, changed).value());
    ASSERT_TRUE(detached && *detached);
    EXPECT_EQ((*detached)->catalog[1].parent, 0u);
    frame.sequence = 5;
    frame.entities[0].parent = 2;
    EXPECT_FALSE(receiver.accept(frame));
    frame.sequence = 6;
    frame.entities[0].parent = 0;
    frame.entities[1].parent = 54;
    EXPECT_FALSE(receiver.accept(frame));
    frame.sequence = 7;
    frame.entities[1].parent = 1;
    frame.entities[1].kind = Player;
    EXPECT_FALSE(receiver.accept(frame));
}

TEST(WorldAssembly, GeneratedDeliverySchedulesMatchCompleteFrames) {
    std::mt19937 generator(18026);
    vimp::WorldAssembly assembly;
    unsigned published = 0, skipped = 0;
    for (std::uint64_t sequence = 1; sequence <= 2048; ++sequence) {
        auto a = first(sequence);
        auto b = last(sequence);
        if (generator() % 2)
            std::swap(a, b);
        const auto copies = 1 + generator() % 4;
        for (unsigned copy = 0; copy < copies; ++copy)
            ASSERT_EQ(assembly.accept(a).value(), std::nullopt);
        if (sequence > 1)
            ASSERT_EQ(assembly.accept(last(sequence - 1)).value(), std::nullopt);
        if (generator() % 5 == 0) {
            ++skipped;
            continue;
        }
        const auto frame = assembly.accept(b);
        ASSERT_TRUE(frame && *frame);
        EXPECT_EQ((**frame).positions.sequence, sequence);
        EXPECT_EQ((**frame).positions.entities.size(), 11u);
        EXPECT_EQ(assembly.accept(b).value(), std::nullopt);
        ++published;
    }
    EXPECT_GT(skipped, 0u);
    EXPECT_GT(published, 0u);
    EXPECT_EQ(skipped + published, 2048u);
}

TEST(WorldAssembly, AnimationLayoutsCannotBeMixedInOneView) {
    vimp::WorldAssembly assembly;
    auto start = first(1);
    ASSERT_FALSE(assembly.accept(start).value());
    p::WorldFragment end{1, 1, 11, 9, {{{10, 0, 0, 0}}, {{11, 0, 0, 0}}}, p::animation_field};
    EXPECT_FALSE(assembly.accept(end));
    EXPECT_TRUE(assembly.accept(last(1)).value());
}

TEST(WorldAssembly, MovingEntitiesKeepStateAndTransformTogetherAcrossSkippedDeltas) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    const vimp::WorldBaseline baseline{1, {{{1, 0, 0, 0}, Animal, Idle},
                                           {{2, 0, 0, 0}, Pedestrian, Idle}}};
    vimp::WorldAssembly receiver;
    ASSERT_TRUE(receiver.accept({1, 1, 2, 0, baseline.entities}, true).value());
    std::optional<p::WorldDelta> delayed;
    for (int frame = 2; frame <= 61; ++frame) {
        const std::vector<p::WorldEntity> moving{
            {{1, frame * 100, frame * 50, frame * 5}, Animal, frame % 2 ? Walking : Running},
            {{2, -frame * 50, 0, 0}, Pedestrian, Walking}};
        const auto delta = vimp::make_world_delta(1, static_cast<std::uint64_t>(frame), baseline, moving);
        ASSERT_TRUE(delta);
        const auto wire = p::decode(p::encode(*delta), false, p::entity_capabilities);
        ASSERT_TRUE(wire);
        const auto &incoming = std::get<p::WorldDelta>(*wire);
        if (frame % 3 == 0) {
            delayed = incoming;
            continue;
        }
        const auto complete = receiver.accept_delta(incoming);
        ASSERT_TRUE(complete && *complete);
        ASSERT_EQ((**complete).positions.entities.size(), moving.size());
        ASSERT_EQ((**complete).catalog.size(), moving.size());
        for (std::size_t i = 0; i < moving.size(); ++i) {
            EXPECT_EQ((**complete).positions.entities[i], moving[i].position);
            EXPECT_EQ((**complete).catalog[i].id, moving[i].position.id);
            EXPECT_EQ((**complete).catalog[i].kind, moving[i].kind);
            EXPECT_EQ((**complete).catalog[i].state, moving[i].state);
        }
        if (delayed) {
            EXPECT_FALSE(receiver.accept_delta(*delayed).value());
            delayed.reset();
        }
    }
    EXPECT_EQ(receiver.missing_baselines(), 0U);
}

TEST(WorldAssembly, RecoversAfterLostBaselineWithMovingAndReplacedEntities) {
    vimp::WorldAssembly receiver;
    auto deliver = [&](const p::WorldFragment &part) {
        const auto wire = p::decode(p::encode(part));
        return receiver.accept(std::get<p::WorldFragment>(wire.value()), true).value();
    };
    auto deltaFor = [](const p::WorldFragment &head, const p::WorldFragment &tail) {
        vimp::WorldBaseline base{head.sequence, head.entities};
        base.entities.push_back(tail.entities.front());
        auto next = base.entities;
        next.erase(next.begin());
        next.front().position.xMm += 500;
        next.push_back({{12, 400, 0, 0}, vimp::EntityKind::Object});
        const auto delta = vimp::make_world_delta(1, head.sequence + 1, base, next).value();
        const auto wire = p::decode(p::encode(delta), false, p::entity_capabilities);
        return std::pair{std::get<p::WorldDelta>(wire.value()), next};
    };
    ASSERT_FALSE(deliver(first(1)));
    ASSERT_TRUE(deliver(last(1)));
    for (std::uint64_t round = 0; round < 60; ++round) {
        SCOPED_TRACE(round);
        const auto sequence = 2 + round * 4;
        auto head = first(sequence);
        auto tail = last(sequence);
        head.entities[1].position.xMm = static_cast<int>(sequence * 100);
        const auto lost = deltaFor(head, tail);
        ASSERT_FALSE(deliver(head));
        ASSERT_FALSE(receiver.accept_delta(lost.first).value());
        EXPECT_EQ(receiver.missing_baselines(), round + 1);

        head.sequence += 2;
        tail.sequence += 2;
        head.entities[1].position.xMm += 200;
        tail.entities.front().position.yMm = static_cast<int>(sequence * 50);
        ASSERT_FALSE(deliver(tail));
        ASSERT_FALSE(deliver(last(sequence)));
        ASSERT_FALSE(deliver(tail));
        const auto refresh = deliver(head);
        ASSERT_TRUE(refresh);
        ASSERT_EQ(refresh->positions.entities.size(), 11U);
        EXPECT_EQ(refresh->positions.entities.front().id, 1U);
        EXPECT_EQ(refresh->positions.entities.back(), tail.entities.front().position);
        const auto [delta, truth] = deltaFor(head, tail);
        const auto recovered = receiver.accept_delta(delta).value();
        ASSERT_TRUE(recovered);
        ASSERT_EQ(recovered->positions.entities.size(), truth.size());
        ASSERT_EQ(recovered->catalog.size(), truth.size());
        for (std::size_t i = 0; i < truth.size(); ++i) {
            EXPECT_EQ(recovered->positions.entities[i], truth[i].position);
            EXPECT_EQ(recovered->catalog[i].id, truth[i].position.id);
            EXPECT_EQ(recovered->catalog[i].kind, truth[i].kind);
        }
        EXPECT_FALSE(receiver.accept_delta(lost.first).value());
        EXPECT_FALSE(receiver.accept_delta(delta).value());
        EXPECT_EQ(receiver.missing_baselines(), round + 1);
    }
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
