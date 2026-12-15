// ROCLIC
#pragma once
#include <cstdint>
#include <string_view>

namespace vimp {
enum class EntityKind : std::uint8_t {
    Unknown = 0, Object, Player, Vehicle, Pedestrian, Npc, Traffic, Officer, Animal, Prop
};
inline constexpr auto last_entity_kind = EntityKind::Prop;
enum class EntityState : std::uint8_t {
    Idle = 0, Walking, Working, Talking, Driving, Patrolling, Assisting, Grazing, Running, Active, Open, Riding
};

enum class Equipment : std::uint8_t { None, Backpack, Radio, BackpackAndRadio };

struct VehicleState {
    // Centidegrees on each axis, wrapped into [0, 36000).
    std::uint16_t yaw = 0, pitch = 0, roll = 0;
    std::uint16_t speedCmPerSec = 0;
    bool engineOn = true;
    static constexpr std::uint16_t tankMl = 60000;
    std::uint16_t fuelMl = tankMl;
    std::uint8_t damage = 0;
    std::uint8_t openDoors = 0;
    std::uint8_t openWindows = 0;
    std::uint8_t lights = 0;
    std::uint8_t damagedWheels = 0;
    std::uint8_t components = 0;
    std::uint32_t paintRgb = 0;
    std::uint8_t finish = 0;
    bool operator==(const VehicleState &) const = default;
};

constexpr bool has_vehicle_details(const VehicleState &state) {
    return !state.engineOn || state.fuelMl != VehicleState::tankMl || state.damage || state.openDoors ||
           state.openWindows || state.lights || state.damagedWheels || state.components ||
           state.paintRgb || state.finish;
}

constexpr bool has_dynamics(const VehicleState &state) {
    return state.speedCmPerSec != 0 || has_vehicle_details(state);
}

constexpr bool valid_vehicle(EntityKind kind, const VehicleState &state) {
    return (kind == EntityKind::Vehicle || state == VehicleState{}) &&
           state.yaw < 36000 && state.pitch < 36000 && state.roll < 36000 && state.speedCmPerSec <= 15000 &&
           state.fuelMl <= VehicleState::tankMl && state.damage <= 100 && state.openDoors <= 15 &&
           state.components <= 15 && state.damagedWheels <= 15 && state.lights <= 15 &&
           state.openWindows <= 15 && state.paintRgb <= 0xffffff && state.finish <= 3 &&
           (!state.engineOn || (state.fuelMl && state.damage < 100));
}

struct ActorStatus {
    std::uint8_t health = 100;
    Equipment equipment = Equipment::None;
    bool operator==(const ActorStatus &) const = default;
};

constexpr bool living(EntityKind kind) {
    return kind == EntityKind::Player || kind == EntityKind::Pedestrian || kind == EntityKind::Npc ||
           kind == EntityKind::Officer || kind == EntityKind::Animal;
}

constexpr bool valid_status(EntityKind kind, ActorStatus status) {
    if (!living(kind))
        return status == ActorStatus{};
    return status.health <= 100 && status.equipment <= Equipment::BackpackAndRadio &&
           (kind != EntityKind::Animal || status.equipment == Equipment::None);
}

enum class Clip : std::uint8_t { None, Wave, Nod };
struct Animation {
    Clip clip = Clip::None;
    std::uint8_t phase = 0;
    bool operator==(const Animation &) const = default;
};

constexpr bool valid_animation(EntityKind kind, Animation value) {
    if (value.clip == Clip::None)
        return value.phase == 0;
    return value.clip <= Clip::Nod && (kind == EntityKind::Player || kind == EntityKind::Pedestrian ||
                                       kind == EntityKind::Npc || kind == EntityKind::Officer);
}

constexpr bool valid_state(EntityKind kind, EntityState state) {
    if (state == EntityState::Idle)
        return true;
    switch (kind) {
    case EntityKind::Player:
        return state == EntityState::Walking || state == EntityState::Driving ||
               state == EntityState::Riding;
    case EntityKind::Object:
        return state == EntityState::Active;
    case EntityKind::Pedestrian:
        return state == EntityState::Walking;
    case EntityKind::Npc:
        return state == EntityState::Working || state == EntityState::Talking;
    case EntityKind::Traffic:
        return state == EntityState::Driving;
    case EntityKind::Officer:
        return state == EntityState::Patrolling || state == EntityState::Assisting;
    case EntityKind::Animal:
        return state == EntityState::Grazing || state == EntityState::Running ||
               state == EntityState::Walking;
    case EntityKind::Prop:
        return state == EntityState::Open;
    default:
        return false;
    }
}
// ROCLIC

constexpr std::string_view entity_kind_name(EntityKind kind) {
    switch (kind) {
    case EntityKind::Object:
        return "object";
    case EntityKind::Player:
        return "player";
    case EntityKind::Vehicle:
        return "vehicle";
    case EntityKind::Pedestrian:
        return "pedestrian";
    case EntityKind::Npc:
        return "npc";
    case EntityKind::Traffic:
        return "traffic";
    case EntityKind::Officer:
        return "officer";
    case EntityKind::Animal:
        return "animal";
    case EntityKind::Prop:
        return "prop";
    default:
        return "entity";
    }
}
} // namespace vimp
// ROCLIC
