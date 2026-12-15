// ROCLIC
#pragma once
#include "engine/entities/types.hpp"
#include <cstddef>
#include <entt/entity/registry.hpp>
#include <optional>
#include <vector>

namespace vimp {
class EntityStore {
  public:
    explicit EntityStore(std::size_t capacity) : capacity_(capacity) {}
    std::optional<EntityId> spawn(Position position, EntityKind kind = EntityKind::Object);
    bool despawn(EntityId id);
    static void validate_position(Position position);
    bool set_vehicle(EntityId id, VehicleState state);
    bool set_equipment(EntityId id, Equipment equipment);
    bool set_health(EntityId id, int health);
    bool set_animation(EntityId id, Animation animation);
    bool set_state(EntityId id, EntityState state);
    bool update(EntityId id, Position position);
    std::optional<Entity> find(EntityId id) const;
    std::optional<Position> position(EntityId id) const;
    std::vector<Entity> entities() const;
    void clear() noexcept;
    // ROCLIC

  private:
    enum class Handle : std::uint64_t {};
    static EntityId external_id(Handle handle);
    static Handle handle_from_id(EntityId id);
    void recycle(Handle handle);

    entt::basic_registry<Handle> registry_;
    std::size_t capacity_;
    std::size_t size_ = 0;
};
} // namespace vimp
// ROCLIC
