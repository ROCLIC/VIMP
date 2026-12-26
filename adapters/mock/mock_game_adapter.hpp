// ROCLIC
#pragma once
#include "adapters/interface/server_adapter.hpp"
#include "engine/entities/entity_store.hpp"
#include <chrono>
#include <map>

namespace vimp {
enum class VehicleMotion { Parked, Idling, Powered, Coasting, Disabled };

class MockGameAdapter final : public IServerAdapter {
  public:
    explicit MockGameAdapter(bool seedObject = true);
    MockGameAdapter(bool seedObject, std::size_t capacity);
    ~MockGameAdapter() override {
        if (initialized_)
            shutdown();
    }
    void initialize() override;
    bool initialized() const noexcept { return initialized_; }
    std::vector<Entity> entities() const override;
    std::optional<Position> position(EntityId id) const override;
    bool update_entity(EntityId id, Position position) override;
    void process_events(std::span<const GameEvent> events) override;
    void shutdown() noexcept override;
    std::optional<EntityId> spawn_entity(Position position,
                                         EntityKind kind = EntityKind::Object) override;
    using Clock = std::chrono::steady_clock;
    std::optional<EntityId> spawn_temporary(Position position, EntityKind kind,
                                             Clock::duration lifetime, Clock::time_point now);
    std::size_t expire(Clock::time_point now) override;
    bool is_temporary(EntityId id) const override { return deadlines_.contains(id); }
    bool attach(EntityId child, EntityId parent, Position offset) override;
    bool detach(EntityId child) override;
    bool interact_prop(EntityId actor, EntityId target, bool open) override;
    std::optional<VehicleMotion> vehicle_motion(EntityId id) const;
    bool drive_vehicle(EntityId id, Position position, std::uint16_t yaw) override;
    bool set_door(EntityId id, unsigned index, bool open);
    bool set_window(EntityId id, unsigned index, bool enabled);
    bool set_light(EntityId id, unsigned index, bool enabled) override;
    bool set_wheel_damage(EntityId id, unsigned index, bool enabled);
    bool set_component(EntityId id, unsigned index, bool enabled);
    bool customize_vehicle(EntityId id, std::uint32_t rgb, unsigned finish);
    bool collide_with_parked(EntityId moving, EntityId parked, std::chrono::milliseconds elapsed);
    bool damage_vehicle(EntityId id, int points);
    bool refuel_vehicle(EntityId id, int millilitres);
    bool set_engine(EntityId id, bool enabled);
    bool brake_vehicle(EntityId id, int decelerationCmPerSec2, std::chrono::milliseconds elapsed);
    bool accelerate_vehicle(EntityId id, int accelerationCmPerSec2, std::chrono::milliseconds elapsed);
    bool set_vehicle(EntityId id, VehicleState state) override {
        require_initialized();
        if (!entities_.set_vehicle(id, state))
            return false;
        speedRemainder_.erase(id);
        fuelDistance_.erase(id);
        return true;
    }
    std::optional<VehicleState> vehicle_state(EntityId id) const override {
        require_initialized();
        const auto entity = entities_.find(id);
        if (!entity || entity->kind != EntityKind::Vehicle)
            return std::nullopt;
        return entity->vehicle;
    }
    bool set_equipment(EntityId id, Equipment equipment) override {
        require_initialized();
        return entities_.set_equipment(id, equipment);
    }
    std::optional<int> apply_damage(EntityId id, int amount);
    bool set_health(EntityId id, int health) override {
        require_initialized();
        return entities_.set_health(id, health);
    }
    bool set_animation(EntityId id, Animation animation) {
        require_initialized();
        return entities_.set_animation(id, animation);
    }
    bool set_state(EntityId id, EntityState state) override {
        require_initialized();
        return entities_.set_state(id, state);
    }
    bool despawn_entity(EntityId id) override;
    // ROCLIC

  private:
    bool set_part(EntityId id, std::uint8_t VehicleState::*field, unsigned index, bool enabled);
    void consume_fuel(EntityId id, VehicleState &state, double metres);
    bool integrate_vehicle(EntityId id, int accelerationCmPerSec2, std::chrono::milliseconds elapsed);
    void require_initialized() const;
    bool seedObject_;
    bool initialized_ = false;
    EntityStore entities_;
    std::map<EntityId, double> speedRemainder_, fuelDistance_;
    std::map<EntityId, Clock::time_point> deadlines_;
};
} // namespace vimp
// ROCLIC
