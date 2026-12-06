#pragma once
#include "adapters/interface/game_adapter.hpp"
#include <unordered_map>

namespace vimp {
class MockGameAdapter final : public IGameAdapter {
  public:
    ~MockGameAdapter() override { shutdown(); }
    void initialize() override;
    std::vector<Entity> entities() const override;
    std::optional<Position> position(EntityId id) const override;
    bool update_entity(EntityId id, Position position) override;
    void process_events(std::span<const GameEvent> events) override;
    void shutdown() noexcept override;

  private:
    void require_initialized() const;
    bool initialized_ = false;
    std::unordered_map<EntityId, Position> entities_;
};
} // namespace vimp
