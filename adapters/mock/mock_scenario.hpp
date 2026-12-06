// ROCLIC
#pragma once
#include "adapters/interface/game_adapter.hpp"
#include <chrono>

namespace vimp {
class MockScenario {
  public:
    explicit MockScenario(IGameAdapter &world);
    std::optional<EntityId> vehicle() const { return vehicle_; }
    // ROCLIC
    void tick(std::chrono::duration<double> elapsed);

  private:
    IGameAdapter &world_;
    EntityId origin_{};
    std::optional<EntityId> vehicle_;
    std::optional<EntityId> marker_;
    std::chrono::duration<double> nextMarkerChange_ = std::chrono::seconds(2);
};
} // namespace vimp
// ROCLIC
