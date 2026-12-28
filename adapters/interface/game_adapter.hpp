// ROCLIC
#pragma once
#include "engine/entities/types.hpp"
#include <optional>
#include <span>
#include <vector>
// ROCLIC

namespace vimp {
struct GameEvent {
    EntityId entity;
    Position position;
};
class IGameAdapter {
  public:
    virtual ~IGameAdapter() = default;
    virtual void initialize() = 0;
    virtual std::vector<Entity> entities() const = 0;
    virtual std::optional<Position> position(EntityId id) const = 0;
    virtual bool update_entity(EntityId id, Position position) = 0;
    virtual std::optional<VehicleState> vehicle_state(EntityId) const { return std::nullopt; }
    virtual bool set_vehicle(EntityId, VehicleState) { return false; }
    virtual bool set_light(EntityId, unsigned, bool) { return false; }
    virtual bool drive_vehicle(EntityId id, Position position, std::uint16_t yaw) {
        // The position-only fallback cannot commit a requested rotation.
        return yaw == 0 && update_entity(id, position);
    }
    virtual std::optional<EntityId> spawn_entity(Position position,
                                                 EntityKind kind = EntityKind::Object) = 0;
    virtual bool is_temporary(EntityId) const { return false; }
    virtual bool despawn_entity(EntityId id) = 0;
    virtual void process_events(std::span<const GameEvent> events) = 0;
    virtual void shutdown() noexcept = 0;
};
class IStatefulGameAdapter : public IGameAdapter {
  public:
    virtual bool set_equipment(EntityId id, Equipment equipment) = 0;
    virtual bool set_health(EntityId id, int health) = 0;
    virtual bool set_state(EntityId id, EntityState state) = 0;
};
} // namespace vimp
// ROCLIC
