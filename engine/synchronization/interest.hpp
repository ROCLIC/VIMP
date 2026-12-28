// ROCLIC
#pragma once
#include "engine/entities/types.hpp"
#include "engine/protocol/protocol.hpp"
#include <map>
#include <utility>

namespace vimp {
// ROCLIC
class WorldInterest {
  public:
    explicit WorldInterest(std::uint32_t radius);
    void rebuild(std::span<const protocol::WorldEntity> world);
    std::vector<protocol::WorldEntity> select(std::span<const protocol::WorldEntity> world,
                                              MotionPoint center, EntityId owned,
                                              std::span<const protocol::WorldEntity> previous,
                                              std::size_t limit, EntityId occupiedVehicle = 0) const;

  private:
    using Cell = std::pair<std::int64_t, std::int64_t>;
    std::int64_t cell(std::int64_t coordinate) const;
    std::int64_t radiusMm_;
    std::size_t indexedSize_ = 0;
    std::map<Cell, std::vector<std::size_t>> cells_;
};
} // namespace vimp
// ROCLIC
