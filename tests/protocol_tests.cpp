// ROCLIC
#include "engine/protocol/protocol.hpp"
#include <gtest/gtest.h>
#include <limits>
#include <random>
// ROCLIC

namespace p = vimp::protocol;
TEST(Protocol, RoundTripsAllSixMessages) {
    const std::vector<p::Packet> packets{p::ClientHello{123, "Player"},
                                         p::ServerWelcome{7, 123, 1000, 10000},
                                         p::ClientDisconnect{7},
                                         p::Ping{7, 42},
                                         p::Pong{7, 42},
                                         p::Error{p::ErrorCode::InvalidPacket, "Invalid packet"}};
    for (const auto &packet : packets) {
        const auto decoded = p::decode(p::encode(packet));
        ASSERT_TRUE(decoded) << decoded.error();
        EXPECT_EQ(*decoded, packet);
    }
}
TEST(Protocol, GoldenPingUsesNetworkByteOrder) {
    const std::vector<std::uint8_t> expected{0x56, 0x49, 0x4d, 0x50, 0, 2, 4, 0, 0, 0, 0, 16, 1, 2,
                                             3,    4,    5,    6,    7, 8, 0, 0, 0, 0, 0, 0,  0, 9};
    EXPECT_EQ(p::encode(p::Ping{0x0102030405060708ULL, 9}), expected);
}
TEST(Protocol, RoundTripsBoundedValuesInReliableResourceEvents) {
    const std::vector<vimp::ResourceSetting> values{
        false,
        true,
        -3.125,
        std::string{},
        std::string("data\0binary", 11),
        std::string(vimp::max_resource_event_text_bytes, 'x')};
    for (const auto &value : values) {
        const p::Packet packet = p::ResourceEvent{42, "harbor-beacon", "request-status", value};
        const auto bytes = p::encode(packet);
        const auto roundTrip = p::decode(bytes);
        ASSERT_TRUE(roundTrip);
        EXPECT_EQ(*roundTrip, packet);
        EXPECT_TRUE(p::reliable(p::Type::ResourceEvent));
        for (std::size_t size = p::header_size; size < bytes.size(); ++size)
            EXPECT_FALSE(p::decode(std::span(bytes).first(size)));
    }
    EXPECT_THROW(p::encode(p::ResourceEvent{0, "harbor", "status", false}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::ResourceEvent{1, "../harbor", "status", false}),
                 std::invalid_argument);
    EXPECT_THROW(
        p::encode(p::ResourceEvent{1, "harbor", "status", std::numeric_limits<double>::infinity()}),
        std::invalid_argument);
    EXPECT_THROW(
        p::encode(p::ResourceEvent{1, "harbor", "status",
                                   std::string(vimp::max_resource_event_text_bytes + 1, 'x')}),
        std::invalid_argument);
}
TEST(Protocol, RejectsEveryTruncatedPrefix) {
    const auto bytes = p::encode(p::ServerWelcome{1, 2, 1000, 10000});
    for (std::size_t size = 0; size < bytes.size(); ++size)
        EXPECT_FALSE(p::decode(std::span(bytes).first(size)));
}
TEST(Protocol, RejectsCorruptHeaderAndPayload) {
    const auto original = p::encode(p::Ping{1, 2});
    for (const auto index : {0, 5, 6, 7, 11}) {
        auto bytes = original;
        bytes[static_cast<std::size_t>(index)] = 255;
        EXPECT_FALSE(p::decode(bytes));
    }
    auto zeroSession = original;
    std::fill(zeroSession.begin() + 12, zeroSession.begin() + 20, 0);
    EXPECT_FALSE(p::decode(zeroSession));
    auto extra = original;
    extra.push_back(0);
    extra[11] = 17;
    EXPECT_FALSE(p::decode(extra));
    EXPECT_FALSE(p::decode(std::vector<std::uint8_t>(257, 0)));
}
TEST(Protocol, RejectsInvalidStringsAndSemanticValues) {
    EXPECT_THROW(p::encode(p::ClientHello{0, "Player"}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::ClientHello{1, ""}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::ClientHello{1, "bad\nname"}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::ClientHello{1, std::string(33, 'a')}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::ServerWelcome{0, 1, 1000, 10000}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::ClientDisconnect{1, 2}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::Pong{1, 0}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::Error{static_cast<p::ErrorCode>(99), "Error"}),
                 std::invalid_argument);
    auto bytes = p::encode(p::ClientHello{1, "Name"});
    bytes[28] = 255;
    EXPECT_FALSE(p::decode(bytes));
}
TEST(Protocol, SingleBitMutationsOfValidFramesRejectOrRoundTrip) {
    const p::WorldFragment world{1, 2, 1, 0, {{{7, 0, 0, 0}, vimp::EntityKind::Vehicle}}};
    const std::vector<p::Packet> seeds{
        p::ClientHello{42, "Probe", p::world_capabilities, p::base_capabilities},
        p::ServerWelcome{7, 42, 1000, 10000}, p::Ping{7, 1},
        p::Pong{7, 42, p::PongStamps{100, 102}},
        p::ResourceEvent{7, "harbor", "test", std::string("a\0b", 3)},
        p::WorldDelta{7, 3, 2, {{11, std::nullopt}}}, world};
    std::vector<std::vector<std::uint8_t>> corpus;
    for (const auto &seed : seeds)
        corpus.push_back(p::encode(seed));
    p::PreparedWorldFragment prepared(world);
    const auto compressed = prepared.for_session(1, true);
    ASSERT_LT(compressed.size(), corpus.back().size());
    corpus.emplace_back(compressed.begin(), compressed.end());

    const auto caps = p::view_capabilities(p::supported_capabilities, p::supported_extensions);
    for (auto &wire : corpus) {
        SCOPED_TRACE(static_cast<int>(wire[6]));
        ASSERT_TRUE(p::decode(wire, true, caps));
        for (std::size_t i = 0; i < wire.size(); ++i) {
            for (unsigned bit = 0; bit < 8; ++bit) {
                const auto mask = static_cast<std::uint8_t>(1u << bit);
                wire[i] ^= mask;
                const auto result = p::decode(wire, true, caps);
                wire[i] ^= mask;
                if (i < 6 || (i >= 8 && i < p::header_size))
                    ASSERT_FALSE(result);
                if (!result)
                    continue;
                const auto canonical = p::encode(*result);
                ASSERT_LE(canonical.size(), p::max_packet_size);
                const auto again = p::decode(canonical, false, caps);
                ASSERT_TRUE(again);
                EXPECT_EQ(*again, *result);
            }
        }
    }
}

TEST(Protocol, OptionalExtensionsRequireTheirCompleteDependencyChain) {
    for (std::uint32_t request = 0; request <= p::supported_extensions; ++request) {
        const auto accepted = p::negotiated_extensions(request | 0x80000000u);
        EXPECT_EQ(accepted & ~request, 0u);
        EXPECT_EQ(p::negotiated_extensions(accepted), accepted);
        const auto state = p::vehicle_state_extension;
        const auto dynamics = state | p::vehicle_dynamics_extension;
        const auto details = dynamics | p::vehicle_details_extension;
        EXPECT_EQ(bool(accepted & state), bool(request & state));
        EXPECT_EQ(bool(accepted & p::vehicle_dynamics_extension), (request & dynamics) == dynamics);
        EXPECT_EQ(bool(accepted & p::vehicle_details_extension), (request & details) == details);
    }
}

TEST(Protocol, RandomInputsStayBounded) {
    std::mt19937 random(0x56494d50);
    for (int trial = 0; trial < 10000; ++trial) {
        std::vector<std::uint8_t> bytes(random() % 300);
        for (auto &byte : bytes)
            byte = static_cast<std::uint8_t>(random());
        const auto result = p::decode(bytes);
        if (result)
            EXPECT_LE(p::encode(*result).size(), p::max_packet_size);
    }
}
TEST(Protocol, GeneratedEventSizesPreserveBinaryPayloads) {
    std::mt19937 generator(18025);
    for (std::size_t size = 0; size <= vimp::max_resource_event_text_bytes + 1; ++size) {
        for (unsigned iteration = 0; iteration < 16; ++iteration) {
            std::string data(size, ' ');
            for (auto &byte : data)
                byte = static_cast<char>(generator() & 255u);
            const p::Packet event = p::ResourceEvent{1, "example", "message", data};
            if (size > vimp::max_resource_event_text_bytes) {
                EXPECT_THROW(p::encode(event), std::invalid_argument);
                continue;
            }
            const auto encoded = p::encode(event);
            ASSERT_LE(encoded.size(), p::max_packet_size);
            const auto decoded = p::decode(encoded);
            ASSERT_TRUE(decoded);
            EXPECT_EQ(*decoded, event);
            EXPECT_EQ(p::encode(*decoded), encoded);
        }
    }
}

TEST(Protocol, ValidatesCapabilityRequirements) {
    EXPECT_THROW(p::encode(p::ClientHello{1, "Name", 1, 3}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::ClientHello{1, "Name", 3, 0}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::ServerWelcome{1, 2, 1000, 10000, 0}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::ServerWelcome{1, 2, 1000, 10000, 17}), std::invalid_argument);
    const p::Packet request = p::ClientHello{1, "Name", 0x80000003U, 3};
    ASSERT_TRUE(p::decode(p::encode(request)));
    EXPECT_EQ(*p::decode(p::encode(request)), request);
    const auto error = p::Error{p::ErrorCode::UnsupportedCapabilities, "Unavailable"};
    EXPECT_EQ(*p::decode(p::encode(error)), p::Packet{error});
}

TEST(Protocol, EncodesResumeCredentialsAndPreservesLegacyWelcome) {
    const p::ServerWelcome legacy{1, 2, 1000, 10000, p::base_capabilities};
    EXPECT_EQ(p::encode(legacy).size(), 40U);
    p::ResumeToken token{};
    token.front() = 0x80;
    token.back() = 0xff;
    const p::ClientResume request{1, 3, token};
    auto data = p::encode(request);
    EXPECT_EQ(data.size(), 60U);
    EXPECT_EQ(p::decode(data), p::Packet(request));
    EXPECT_TRUE(p::reliable(p::Type::ClientResume));
    for (std::size_t size = 0; size < data.size(); ++size)
        EXPECT_FALSE(p::decode(std::span(data).first(size)));
    EXPECT_THROW(p::encode(p::ClientResume{1, 3, {}}), std::invalid_argument);
    const auto caps = p::world_capabilities | p::resume_session_capability;
    const p::ResumePlayerState driver{2, 2, p::driver_seat, {1000, 0, 0}};
    const p::ServerWelcome resumed{1, 3, 1000, 10000, caps, token, driver};
    EXPECT_EQ(p::decode(p::encode(resumed)), p::Packet(resumed));
    EXPECT_THROW(p::encode(p::ServerWelcome{1, 3, 1000, 10000, caps}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::ServerWelcome{1, 3, 1000, 10000, p::base_capabilities, token}),
                 std::invalid_argument);
}

TEST(Protocol, EncodesClockStampsWithoutChangingLegacyHeartbeats) {
    EXPECT_EQ(p::encode(p::Pong{1, 2}).size(), 28U);
    const p::Pong stamped{1, 2, p::PongStamps{20, 24}};
    const auto wire = p::encode(stamped);
    EXPECT_EQ(wire.size(), 44U);
    EXPECT_EQ(p::decode(wire), p::Packet(stamped));
    EXPECT_THROW(p::encode(p::Pong{1, 2, p::PongStamps{24, 20}}), std::invalid_argument);
    auto truncated = wire;
    truncated.resize(36);
    truncated[11] = 24;
    EXPECT_FALSE(p::decode(truncated));
}
TEST(Protocol, RejectsLegacyWireVersion) {
    auto bytes = p::encode(p::Ping{1, 2});
    bytes[5] = 1;
    const auto result = p::decode(bytes);
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error(), "Unsupported protocol version");
}
TEST(Protocol, ValidatesMovementAndAuthoritativeState) {
    const std::vector<p::Packet> packets{p::MoveInput{1, 3, vimp::MoveDirection::West},
                                         p::PlayerAssigned{1, 2, {-250, 0, 120}},
                                         p::PlayerState{1, 0, {250, -125, 0}}};
    for (const auto &packet : packets) {
        const auto decoded = p::decode(p::encode(packet));
        ASSERT_TRUE(decoded);
        EXPECT_EQ(*decoded, packet);
    }
    EXPECT_THROW(p::encode(p::MoveInput{1, 0, vimp::MoveDirection::East}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::MoveInput{1, 3, static_cast<vimp::MoveDirection>(9)}),
                 std::invalid_argument);
    EXPECT_THROW(p::encode(p::PlayerAssigned{1, 0, {}}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::PlayerState{1, 3, {p::max_position_mm + 1, 0, 0}}),
                 std::invalid_argument);
}
TEST(Protocol, WorldCatalogValidatesKindsAndCanonicalOrder) {
    const p::Packet catalog =
        p::WorldCatalog{7, {{1, vimp::EntityKind::Object}, {2, vimp::EntityKind::Vehicle}}};
    const auto decoded = p::decode(p::encode(catalog));
    ASSERT_TRUE(decoded);
    EXPECT_EQ(*decoded, catalog);
    EXPECT_THROW(p::encode(p::WorldCatalog{1, {{1, vimp::EntityKind::Unknown}}}),
                 std::invalid_argument);
    EXPECT_THROW(p::encode(p::WorldCatalog{
                     1, {{2, vimp::EntityKind::Object}, {1, vimp::EntityKind::Vehicle}}}),
                 std::invalid_argument);
    const auto requested = p::base_capabilities | p::vehicle_control_capability;
    EXPECT_THROW(p::encode(p::ClientHello{1, "NoMovement", requested, requested}),
                 std::invalid_argument);
}
TEST(Protocol, JoinInvitationIsARequiredCapabilityAndHasFixedEncoding) {
    const auto capabilities = p::base_capabilities | p::join_ticket_capability;
    const auto invitation = std::string(p::join_ticket_size, 'a');
    const p::Packet hello =
        p::ClientHello{1, "PrivatePlayer", capabilities, capabilities, invitation};
    const auto bytes = p::encode(hello);
    const auto decoded = p::decode(bytes);
    ASSERT_TRUE(decoded);
    EXPECT_EQ(*decoded, hello);
    EXPECT_THROW(p::encode(p::ClientHello{1, "PrivatePlayer", capabilities, capabilities}),
                 std::invalid_argument);
    EXPECT_THROW(p::encode(p::ClientHello{1, "PrivatePlayer", capabilities, p::base_capabilities,
                                          invitation}),
                 std::invalid_argument);
    EXPECT_THROW(p::encode(p::ClientHello{1, "PrivatePlayer", capabilities, capabilities,
                                          std::string(p::join_ticket_size, 'x')}),
                 std::invalid_argument);
}
TEST(Protocol, VehicleSpeedRejectsUnsupportedFieldsAndOutOfRangeValues) {
    constexpr auto caps = p::view_capabilities(p::supported_capabilities, p::supported_extensions);
    p::WorldFragment frame{1, 2, 1, 0, {{{7, 1, 2, 3}, vimp::EntityKind::Vehicle}},
                           p::vehicle_field | p::dynamics_field};
    frame.entities.front().vehicle.speedCmPerSec = 15000;
    auto bytes = p::encode(frame);
    EXPECT_FALSE(p::decode(bytes, false, p::extension_capability));
    ASSERT_TRUE(p::decode(bytes, false, caps));
    bytes[bytes.size() - 15] += 1;
    EXPECT_FALSE(p::decode(bytes, false, caps));
    frame.entities.front().vehicle.speedCmPerSec = 15001;
    EXPECT_THROW(p::encode(frame), std::invalid_argument);
    EXPECT_FALSE(p::valid_world_fragment_shape(1, 0, 1, p::dynamics_field));
}

TEST(Protocol, VehicleRotationRequiresNegotiationAndValidAxes) {
    p::WorldFragment fragment{1, 2, 1, 0, {{{11, -400, 50, 0}, vimp::EntityKind::Vehicle}},
                              p::vehicle_field};
    auto &car = fragment.entities.front();
    car.vehicle = {35999, 1, 9000};
    const auto bytes = p::encode(fragment);
    EXPECT_FALSE(p::decode(bytes));
    const auto decoded = p::decode(bytes, false, p::extension_capability);
    ASSERT_TRUE(decoded);
    EXPECT_EQ(std::get<p::WorldFragment>(*decoded), fragment);
    car.vehicle.roll = 36000;
    EXPECT_THROW(p::encode(fragment), std::invalid_argument);
    car.vehicle.roll = 0;
    car.kind = vimp::EntityKind::Object;
    EXPECT_THROW(p::encode(fragment), std::invalid_argument);
}

TEST(Protocol, WorldFragmentUsesBoundedCanonicalLayout) {
    const p::WorldFragment fragment{1, 2, 11, 10, {{{11, -400, 50, 0}, vimp::EntityKind::Vehicle}}};
    const auto bytes = p::encode(fragment);
    EXPECT_FALSE(p::reliable(p::Type::WorldFragment));
    EXPECT_EQ(bytes.size(), p::header_size + p::world_fragment_header_size + p::world_entity_size);
    const auto decoded = p::decode(bytes);
    ASSERT_TRUE(decoded);
    EXPECT_EQ(*decoded, p::Packet(fragment));
    auto invalid = fragment;
    invalid.start = 9;
    EXPECT_THROW(p::encode(invalid), std::invalid_argument);
    invalid = fragment;
    invalid.total = 65;
    EXPECT_THROW(p::encode(invalid), std::invalid_argument);
    EXPECT_THROW(p::encode(p::ClientHello{1, "NoPositions",
                                          p::base_capabilities | p::fragmented_world_capability,
                                          p::base_capabilities}),
                 std::invalid_argument);
}

TEST(Protocol, PreparedWorldFragmentMatchesNormalEncodingForEveryRecipient) {
    p::WorldFragment fragment{0, 12, 1, 0, {{{42, -40, 100, 5}, vimp::EntityKind::Vehicle}}};
    p::PreparedWorldFragment prepared(fragment);
    for (const auto session : {0x10b3adc51276007fULL, 17ULL, 0xffffffffffffffffULL}) {
        fragment.session = session;
        const auto bytes = prepared.for_session(session);
        EXPECT_EQ((std::vector<std::uint8_t>{bytes.begin(), bytes.end()}), p::encode(fragment));
    }
    EXPECT_THROW(prepared.for_session(0), std::invalid_argument);
    fragment.start = 10;
    EXPECT_THROW(p::PreparedWorldFragment{fragment}, std::invalid_argument);
}

TEST(Protocol, IdleWorldCapabilityRequiresFragmentedWorld) {
    const auto incomplete =
        p::base_capabilities | p::position_snapshot_capability | p::idle_world_capability;
    EXPECT_THROW(p::encode(p::ClientHello{1, "Incomplete", incomplete, p::base_capabilities}),
                 std::invalid_argument);
    const auto complete = incomplete | p::fragmented_world_capability;
    const p::ClientHello hello{1, "Complete", complete, p::base_capabilities};
    const auto decoded = p::decode(p::encode(hello));
    ASSERT_TRUE(decoded);
    EXPECT_EQ(*decoded, p::Packet(hello));
}

TEST(Protocol, WorldCompressionRequiresNegotiationAndSmallerWireData) {
    const auto incomplete =
        p::base_capabilities | p::position_snapshot_capability | p::compressed_world_capability;
    EXPECT_THROW(p::encode(p::ClientHello{1, "Incomplete", incomplete, p::base_capabilities}),
                 std::invalid_argument);
    const p::WorldFragment compressible{4, 2, 1, 0, {{{1, 0, 0, 0}, vimp::EntityKind::Object}}};
    EXPECT_EQ(compressible.uncompressed_size(), p::encode(compressible).size());
    p::PreparedWorldFragment prepared(compressible);
    const auto compressed = prepared.for_session(4, true);
    EXPECT_LT(compressed.size(), p::encode(compressible).size());
    EXPECT_FALSE(p::decode(compressed));
    EXPECT_EQ(p::decode(compressed, true), p::Packet(compressible));
    auto nextRecipient = compressible;
    nextRecipient.session = 9;
    EXPECT_EQ(p::decode(prepared.for_session(9, true), true), p::Packet(nextRecipient));
    EXPECT_EQ(p::decode(prepared.for_session(4)), p::Packet(compressible));

    const p::WorldFragment dense{4, 0x1111111111111111ULL, 1, 0,
                               {{{0x1111111111111111ULL, 0x11111111, 0x22222222, 0x33333333},
                                 vimp::EntityKind::Vehicle}}};
    const auto canonical = p::encode(dense);
    EXPECT_EQ(dense.uncompressed_size(), canonical.size());
    p::PreparedWorldFragment fallback(dense);
    const auto selected = fallback.for_session(dense.session, true);
    EXPECT_EQ((std::vector<std::uint8_t>{selected.begin(), selected.end()}), canonical);
}

TEST(Protocol, EncodesBoundedWorldDeltasAndNegotiatesTheirDependencies) {
    const p::WorldDelta delta{1, 9, 4,
                              {{2, std::nullopt}, {5, vimp::MotionPoint{-1, 2, -3},
                                                   vimp::EntityKind::Vehicle}}};
    const auto encoded = p::encode(delta);
    ASSERT_EQ(encoded.size(), p::world_delta_header_size + p::world_delta_removal_size +
                                  p::world_delta_update_size);
    EXPECT_EQ(encoded[6], static_cast<std::uint8_t>(p::Type::WorldDelta));
    EXPECT_FALSE(p::reliable(p::Type::WorldDelta));
    EXPECT_EQ(p::decode(encoded).value(), p::Packet{delta});

    auto copied = encoded;
    copied[35] = 9;
    EXPECT_FALSE(p::decode(copied));
    copied = encoded;
    copied[45] = 99;
    EXPECT_FALSE(p::decode(copied));
    copied = encoded;
    copied[53] = 2;
    EXPECT_FALSE(p::decode(copied));
    copied = encoded;
    copied.back() = 0;
    copied[55] = 0x7f;
    EXPECT_FALSE(p::decode(copied));

    const auto required = p::observation_capabilities | p::world_delta_capability;
    EXPECT_NO_THROW(p::encode(p::ClientHello{1, "Delta", required, required}));
    const auto incomplete = required & ~p::idle_world_capability;
    EXPECT_THROW(p::encode(p::ClientHello{1, "Delta", incomplete, incomplete}), std::invalid_argument);
}

TEST(Protocol, WorldEventsUseBoundedValuesAndReliableExtensionNegotiation) {
    const p::Packet mask = p::Extensions{2, p::world_events_extension};
    const p::Packet event = p::WorldEvent{2, 4, "activity", std::string(128, 'x')};
    for (const auto &value : {mask, event}) {
        EXPECT_TRUE(p::reliable(p::type(value)));
        EXPECT_EQ(p::decode(p::encode(value)).value(), value);
    }
    EXPECT_THROW(p::encode(p::WorldEvent{2, 4, "activity", std::string(129, 'x')}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::Extensions{0, 1}), std::invalid_argument);
}

TEST(Protocol, InteractionHasDistinctParticipantsAndCanonicalBoolean) {
    const p::Packet request = p::PropRequest{2, 4, true};
    const p::Packet event = p::PropInteraction{2, 3, 4, false};
    for (const auto &value : {request, event}) {
        auto bytes = p::encode(value);
        EXPECT_EQ(p::decode(bytes).value(), value);
        EXPECT_TRUE(p::reliable(p::type(value)));
        bytes.back() = 2;
        EXPECT_FALSE(p::decode(bytes));
    }
    EXPECT_THROW(p::encode(p::PropInteraction{2, 3, 3, true}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::PropRequest{2, 0, true}), std::invalid_argument);
}

TEST(Protocol, WeatherRejectsUnknownConditionsAndInvalidIntensities) {
    const p::Packet rain = p::WeatherUpdate{3, 1, {p::WeatherKind::Rain, 100}};
    auto bytes = p::encode(rain);
    EXPECT_EQ(bytes.size(), 30U);
    EXPECT_EQ(p::decode(bytes).value(), rain);
    bytes.back() = 101;
    EXPECT_FALSE(p::decode(bytes));
    bytes.back() = 1;
    bytes[bytes.size() - 2] = 255;
    EXPECT_FALSE(p::decode(bytes));
}

TEST(Protocol, WorldClockHandlesRolloverAndRequiresClockSync) {
    const p::WorldClock clock{9, 1, 1000, p::day_ms - 60, 60};
    EXPECT_EQ(p::world_millis_at(clock, 0), p::day_ms - 60);
    EXPECT_EQ(p::world_millis_at(clock, 2000), 0U);
    EXPECT_EQ(p::world_millis_at(clock, 86400003000ULL), 60U);
    const auto bytes = p::encode(clock);
    EXPECT_EQ(bytes.size(), 41U);
    EXPECT_EQ(p::decode(bytes).value(), p::Packet{clock});
    const auto missing = p::observation_capabilities | p::world_clock_capability;
    EXPECT_THROW(p::encode(p::ClientHello{1, "Time", missing, missing}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::WorldClock{1, 1, 1, p::day_ms, 1}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::WorldClock{1, 1, 1, 0, 61}), std::invalid_argument);
}

TEST(Protocol, EnvironmentChecksRevisionAndPhysicalBounds) {
    const p::Packet state = p::EnvironmentUpdate{9, 1, {50000, 10000, 359}};
    EXPECT_TRUE(p::reliable(p::type(state)));
    const auto bytes = p::encode(state);
    EXPECT_EQ(bytes.size(), 34U);
    EXPECT_EQ(p::decode(bytes).value(), state);
    EXPECT_THROW(p::encode(p::EnvironmentUpdate{9, 0, {}}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::EnvironmentUpdate{9, 1, {50001, 0, 0}}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::EnvironmentUpdate{9, 1, {1000, 1, 360}}), std::invalid_argument);
}

TEST(Protocol, ActorActionsHaveSeparateReliableRequestsAndAuthoritativeEvents) {
    const p::Packet request = p::ActionRequest{1, p::ActionKind::Nod};
    const p::Packet action = p::ActorAction{2, 7, 55, p::ActionKind::Clap};
    EXPECT_EQ(p::encode(request).size(), 21U);
    EXPECT_EQ(p::encode(action).size(), 37U);
    for (const auto &value : {request, action}) {
        EXPECT_TRUE(p::reliable(p::type(value)));
        auto bytes = p::encode(value);
        EXPECT_EQ(p::decode(bytes).value(), value);
        bytes.back() = 0;
        EXPECT_FALSE(p::decode(bytes));
    }
    EXPECT_THROW(p::encode(p::ActorAction{2, 0, 55, p::ActionKind::Wave}), std::invalid_argument);
    EXPECT_THROW(p::encode(p::ActorAction{2, 7, 0, p::ActionKind::Wave}), std::invalid_argument);
}

TEST(Protocol, EquipmentRequiresNegotiationAndRejectsUnknownBits) {
    p::WorldDelta delta{1, 3, 2, {{1, vimp::MotionPoint{}, vimp::EntityKind::Player}}};
    delta.changes.front().status.equipment = vimp::Equipment::BackpackAndRadio;
    auto bytes = p::encode(delta);
    EXPECT_FALSE(p::decode(bytes));
    EXPECT_EQ(p::decode(bytes, false, p::equipment_capability).value(), p::Packet{delta});
    bytes.back() = 4;
    EXPECT_FALSE(p::decode(bytes, false, p::equipment_capability));
}

TEST(Protocol, HealthFieldsRejectInvalidValuesAndMissingCapabilities) {
    using enum vimp::EntityKind;
    p::WorldFragment fragment{1, 2, 1, 0, {{{1, 0, 0, 0}, Player}}, p::health_field};
    fragment.entities.front().status.health = 17;
    auto bytes = p::encode(fragment);
    EXPECT_FALSE(p::decode(bytes, false, p::animation_capability));
    EXPECT_EQ(p::decode(bytes, false, p::health_capability).value(), p::Packet{fragment});
    bytes.back() = 101;
    EXPECT_FALSE(p::decode(bytes, false, p::health_capability));
    fragment.entities.front().kind = Vehicle;
    EXPECT_THROW(p::encode(fragment), std::invalid_argument);
    p::WorldDelta delta{1, 3, 2, {{1, vimp::MotionPoint{}, Player}}};
    delta.changes.front().status.health = 0;
    bytes = p::encode(delta);
    EXPECT_FALSE(p::decode(bytes));
    EXPECT_EQ(p::decode(bytes, false, p::health_capability).value(), p::Packet{delta});
}

TEST(Protocol, AnimationRequiresValidClipPhaseAndNegotiation) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    using enum vimp::Clip;
    constexpr auto cap = p::animation_capability;
    p::WorldFragment fragment{1, 2, 1, 0, {{{1, 0, 0, 0}, Player, Idle, {Wave, 101}}}, p::animation_field};
    auto bytes = p::encode(fragment);
    EXPECT_FALSE(p::decode(bytes));
    EXPECT_EQ(p::decode(bytes, false, cap).value(), p::Packet{fragment});
    bytes[bytes.size() - 2] = 0;
    EXPECT_FALSE(p::decode(bytes, false, cap));
    bytes[bytes.size() - 2] = 255;
    EXPECT_FALSE(p::decode(bytes, false, cap));
    fragment.fields = 0;
    EXPECT_THROW(p::encode(fragment), std::invalid_argument);
    fragment.fields = p::animation_field;
    fragment.entities.front().kind = Object;
    EXPECT_THROW(p::encode(fragment), std::invalid_argument);
    const p::WorldDelta delta{1, 3, 2, {{1, vimp::MotionPoint{}, Player, Idle, {Nod, 255}}}};
    bytes = p::encode(delta);
    EXPECT_FALSE(p::decode(bytes));
    EXPECT_EQ(p::decode(bytes, false, cap).value(), p::Packet{delta});
    bytes.back() = 0;
    bytes[bytes.size() - 2] = 0;
    EXPECT_FALSE(p::decode(bytes, false, cap));
}

TEST(Protocol, ActiveObjectsRequireNegotiationWhileIdleObjectsKeepTheirOriginalTag) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    p::WorldFragment fragment{7, 3, 1, 0, {{{1, 0, 0, 0}, Object, Idle}}};
    const auto original = p::encode(fragment);
    EXPECT_EQ(original.back(), 1);
    EXPECT_TRUE(p::decode(original));
    fragment.entities.front().state = Active;
    const auto active = p::encode(fragment);
    EXPECT_EQ(active.back(), 0x91);
    EXPECT_FALSE(p::decode(active));
    EXPECT_EQ(p::decode(active, false, p::object_state_capability).value(), p::Packet{fragment});
}

TEST(Protocol, NpcStateRequiresItsOwnCapabilityAndValidActivity) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    constexpr auto npc = p::base_capabilities | p::npc_state_capability;
    EXPECT_THROW(p::encode(p::ClientHello{1, "Npc", npc, npc}), std::invalid_argument);
    const p::WorldFragment fragment{4, 2, 1, 0, {{{1, 0, 0, 0}, Npc, Working}}};
    auto bytes = p::encode(fragment);
    EXPECT_EQ(bytes.back(), 0x25);
    EXPECT_FALSE(p::decode(bytes, false, p::pedestrian_state_capability));
    EXPECT_EQ(p::decode(bytes, false, npc).value(), p::Packet{fragment});
    bytes.back() = 0x15;
    EXPECT_FALSE(p::decode(bytes, false, p::entity_capabilities));
    const p::WorldDelta delta{4, 3, 2, {{1, vimp::MotionPoint{}, Npc, Talking}}};
    bytes = p::encode(delta);
    EXPECT_FALSE(p::decode(bytes, false, p::pedestrian_state_capability));
    EXPECT_EQ(p::decode(bytes, false, npc).value(), p::Packet{delta});
}

TEST(Protocol, NegotiatesPedestrianStateForFragmentsAndDeltas) {
    using enum vimp::EntityKind;
    using enum vimp::EntityState;
    constexpr auto cap = p::pedestrian_state_capability;
    EXPECT_THROW(p::encode(p::ClientHello{1, "Walk", cap, cap}), std::invalid_argument);
    const p::WorldFragment fragment{4, 2, 1, 0, {{{1, 0, 0, 0}, Pedestrian, Walking}}};
    auto bytes = p::encode(fragment);
    EXPECT_EQ(bytes.back(), 0x14);
    EXPECT_FALSE(p::decode(bytes));
    ASSERT_EQ(p::decode(bytes, false, cap).value(), p::Packet{fragment});
    for (const auto invalid : {0x13, 0x24, 0xff}) {
        bytes.back() = static_cast<std::uint8_t>(invalid);
        EXPECT_FALSE(p::decode(bytes, false, cap));
    }
    p::PreparedWorldFragment prepared(fragment);
    const auto compressed = prepared.for_session(4, true);
    ASSERT_LT(compressed.size(), bytes.size());
    EXPECT_FALSE(p::decode(compressed, true));
    EXPECT_EQ(p::decode(compressed, true, cap).value(), p::Packet{fragment});
    p::WorldDelta delta{4, 3, 2, {{1, vimp::MotionPoint{}, Pedestrian, Walking}}};
    bytes = p::encode(delta);
    EXPECT_FALSE(p::decode(bytes));
    EXPECT_EQ(p::decode(bytes, false, cap).value(), p::Packet{delta});
    delta.changes.front().position.reset();
    EXPECT_THROW(p::encode(delta), std::invalid_argument);
}

TEST(Protocol, RejectsInvalidCompressedWorldRunsAndPacketTypes) {
    const p::WorldFragment fragment{4, 2, 1, 0, {{{1, 0, 0, 0}, vimp::EntityKind::Object}}};
    auto bytes = p::encode(fragment);
    bytes.resize(p::header_size + 8);
    bytes[7] = 1;
    bytes[11] = 10;
    bytes.insert(bytes.end(), {0xff, 0xff});
    EXPECT_FALSE(p::decode(bytes, true));
    bytes.back() = 10;
    bytes[bytes.size() - 2] = 1;
    EXPECT_FALSE(p::decode(bytes, true));
    auto ping = p::encode(p::Ping{1, 2});
    ping[7] = 1;
    EXPECT_FALSE(p::decode(ping, true));
}

TEST(Protocol, VehicleSeatingUsesTheExistingVersionAndRequiresMovementAndSnapshots) {
    EXPECT_EQ(p::version, 2);
    EXPECT_EQ(p::world_capabilities, 0x01bfU);
    EXPECT_EQ(static_cast<std::uint8_t>(p::Type::ResourceEvent), 13);
    EXPECT_EQ(p::vehicle_seating_capability, 1U << 10);
    EXPECT_NE(p::supported_capabilities & p::vehicle_seating_capability, 0U);

    const auto capabilities = p::base_capabilities | p::position_snapshot_capability |
                              p::player_movement_capability | p::vehicle_seating_capability;
    const p::Packet hello = p::ClientHello{1, "Seat", capabilities, capabilities};
    const p::Packet welcome = p::ServerWelcome{1, 2, 1000, 10000, capabilities};
    EXPECT_EQ(p::decode(p::encode(hello)), hello);
    EXPECT_EQ(p::decode(p::encode(welcome)), welcome);
    for (const auto dependency : {p::position_snapshot_capability, p::player_movement_capability}) {
        const auto incomplete = capabilities & ~dependency;
        EXPECT_THROW(p::encode(p::ClientHello{1, "Seat", incomplete, incomplete}),
                     std::invalid_argument);
        EXPECT_THROW(p::encode(p::ServerWelcome{1, 2, 1000, 10000, incomplete}),
                     std::invalid_argument);
    }
}

TEST(Protocol, VehicleMessagesUseReliableFixedNetworkLayouts) {
    const p::VehicleAction action{0x0102030405060708ULL, 0x1112131415161718ULL,
                                  p::VehicleActionKind::EnterPassenger, 0x2122232425262728ULL};
    const p::VehicleActionResult result{1, 2, p::VehicleActionStatus::Occupied, 3, 4, 5, 3,
                                       {-1, 0x01020304, 42}};
    const std::vector<std::uint8_t> actionBytes{
        0x56, 0x49, 0x4d, 0x50, 0, 2, 14, 0, 0, 0, 0, 25,
        1, 2, 3, 4, 5, 6, 7, 8,
        0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18,
        2,
        0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28};
    const std::vector<std::uint8_t> resultBytes{
        0x56, 0x49, 0x4d, 0x50, 0, 2, 15, 0, 0, 0, 0, 54,
        0, 0, 0, 0, 0, 0, 0, 1,
        0, 0, 0, 0, 0, 0, 0, 2,
        5,
        0, 0, 0, 0, 0, 0, 0, 3,
        0, 0, 0, 0, 0, 0, 0, 4,
        0, 0, 0, 0, 0, 0, 0, 5,
        3,
        255, 255, 255, 255, 1, 2, 3, 4, 0, 0, 0, 42};
    EXPECT_TRUE(p::reliable(p::Type::VehicleAction));
    EXPECT_TRUE(p::reliable(p::Type::VehicleActionResult));
    EXPECT_EQ(p::encode(action), actionBytes);
    EXPECT_EQ(p::encode(result), resultBytes);
    EXPECT_EQ(p::decode(actionBytes), p::Packet{action});
    EXPECT_EQ(p::decode(resultBytes), p::Packet{result});

    for (auto bytes : {actionBytes, resultBytes}) {
        bytes.pop_back();
        --bytes[p::header_size - 1];
        EXPECT_FALSE(p::decode(bytes));
        bytes.insert(bytes.end(), {0, 0});
        bytes[p::header_size - 1] += 2;
        EXPECT_FALSE(p::decode(bytes));
    }
}

TEST(Protocol, VehicleActionsValidateIdentifiersKindsAndTargets) {
    using Kind = p::VehicleActionKind;
    const p::VehicleAction valid[]{
        {1, 2, Kind::EnterDriver, 0},
        {1, 2, Kind::EnterPassenger, 0},
        {1, 2, Kind::EnterDriver, 3},
        {1, 2, Kind::Exit, 0},
    };
    for (const auto &action : valid)
        EXPECT_EQ(p::decode(p::encode(action)), p::Packet{action});

    const p::VehicleAction invalid[]{
        {0, 2, Kind::EnterDriver, 0},
        {1, 0, Kind::EnterDriver, 0},
        {1, 2, static_cast<Kind>(0), 0},
        {1, 2, static_cast<Kind>(4), 0},
        {1, 2, Kind::Exit, 3},
    };
    for (const auto &action : invalid)
        EXPECT_THROW(p::encode(action), std::invalid_argument);
}

TEST(Protocol, VehicleResultsValidateTheCurrentRoleForSuccessAndDenial) {
    using Status = p::VehicleActionStatus;
    const p::VehicleActionResult valid[]{
        {1, 2, Status::Applied, 0, 3, 0, p::no_vehicle_seat, {}},
        {1, 2, Status::AlreadySeated, 4, 3, 3, p::driver_seat, {}},
        {1, 2, Status::NotSeated, 4, 3, 0, p::no_vehicle_seat, {}},
        {1, 2, Status::Unavailable, 4, 3, 0, p::no_vehicle_seat, {}},
        {1, 2, Status::TooFar, 4, 3, 0, p::no_vehicle_seat, {}},
        {1, 2, Status::Occupied, 4, 3, 5, 1, {-p::max_position_mm, p::max_position_mm, 0}},
    };
    for (const auto &result : valid)
        EXPECT_EQ(p::decode(p::encode(result)), p::Packet{result});

    const p::VehicleActionResult invalid[]{
        {0, 2, Status::Applied, 0, 3, 0, p::no_vehicle_seat, {}},
        {1, 0, Status::Applied, 0, 3, 0, p::no_vehicle_seat, {}},
        {1, 2, static_cast<Status>(6), 0, 3, 0, p::no_vehicle_seat, {}},
        {1, 2, Status::Applied, 0, 0, 0, p::no_vehicle_seat, {}},
        {1, 2, Status::Applied, 0, 3, 0, p::driver_seat, {}},
        {1, 2, Status::Applied, 0, 3, 0, 1, {}},
        {1, 2, Status::Applied, 0, 3, 4, p::no_vehicle_seat, {}},
        {1, 2, Status::Applied, 0, 3, 4, p::driver_seat, {}},
        {1, 2, Status::Applied, 0, 3, 3, 1, {}},
        {1, 2, Status::Applied, 0, 3, 4, p::max_passenger_seats + 1, {}},
        {1, 2, Status::Applied, 0, 3, 0, p::no_vehicle_seat, {p::max_position_mm + 1, 0, 0}},
    };
    for (const auto &result : invalid)
        EXPECT_THROW(p::encode(result), std::invalid_argument);
}
// ROCLIC
