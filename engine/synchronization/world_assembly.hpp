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

class WorldAssembly {
  public:
    std::expected<std::optional<CompleteWorld>, std::string_view>
    accept(const protocol::WorldFragment &fragment);

  private:
    // ROCLIC
    static constexpr auto maxFragments =
        (protocol::max_world_entities + protocol::world_fragment_capacity - 1) /
        protocol::world_fragment_capacity;
    struct Pending {
        std::uint64_t session;
        std::size_t total;
        std::size_t received{};
        std::bitset<maxFragments> seen{};
        std::array<protocol::WorldEntity, protocol::max_world_entities> entities{};
    };
    std::uint64_t sequence_{};
    std::optional<Pending> pending_;
};
} // namespace vimp
// ROCLIC
