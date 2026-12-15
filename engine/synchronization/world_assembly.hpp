// ROCLIC
#pragma once
#include "engine/protocol/protocol.hpp"
#include <array>
#include <bitset>
#include <optional>

namespace vimp {
struct CompleteWorld {
    protocol::PositionSnapshot positions;
    std::vector<protocol::CatalogEntity> catalog;
};

struct WorldBaseline {
    std::uint64_t sequence;
    std::vector<protocol::WorldEntity> entities;
};

std::optional<protocol::WorldDelta> make_world_delta(
    std::uint64_t session, std::uint64_t sequence, const WorldBaseline &baseline,
    std::span<const protocol::WorldEntity> entities);

class WorldAssembly {
  public:
    std::expected<std::optional<CompleteWorld>, std::string_view>
    accept(const protocol::WorldFragment &fragment, bool retainBaseline = false);
    std::expected<std::optional<CompleteWorld>, std::string_view>
    accept_delta(const protocol::WorldDelta &delta);
    std::uint64_t missing_baselines() const { return missingBaselines_; }

  private:
    // ROCLIC
    static constexpr auto maxFragments =
        (protocol::max_world_entities + protocol::fragment_capacity(protocol::known_fields) - 1) /
        protocol::fragment_capacity(protocol::known_fields);
    struct Pending {
        std::uint64_t session;
        std::size_t total;
        std::uint8_t fields{};
        std::size_t received{};
        std::bitset<maxFragments> seen{};
        std::array<protocol::WorldEntity, protocol::max_world_entities> entities{};
    };
    std::uint64_t sequence_{};
    std::optional<Pending> pending_;
    std::optional<WorldBaseline> baseline_;
    std::uint64_t baselineSession_{};
    std::uint64_t missingBaselines_{};
};
} // namespace vimp
// ROCLIC
