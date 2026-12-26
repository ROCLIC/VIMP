// ROCLIC
#include "adapters/mock/mock_game_adapter.hpp"
#include "engine/protocol/protocol.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace vimp {
MockGameAdapter::MockGameAdapter(bool seedObject)
    : MockGameAdapter(seedObject, protocol::max_snapshot_entities) {}

MockGameAdapter::MockGameAdapter(bool seedObject, std::size_t capacity)
    : seedObject_(seedObject), entities_(capacity) {
    if (!capacity || capacity > max_simulated_entities)
        throw std::invalid_argument("World capacity exceeds the simulation limit");
}
// ROCLIC

void MockGameAdapter::require_initialized() const {
    if (!initialized_)
        throw std::logic_error("Adapter is not initialized");
}
void MockGameAdapter::initialize() {
    if (initialized_)
        throw std::logic_error("Adapter already initialized");
    if (seedObject_ && !entities_.spawn({}))
        throw std::logic_error("Cannot spawn the initial mock entity");
    initialized_ = true;
}
std::vector<Entity> MockGameAdapter::entities() const {
    require_initialized();
    return entities_.entities();
}
std::optional<Position> MockGameAdapter::position(EntityId id) const {
    require_initialized();
    return entities_.position(id);
}
bool MockGameAdapter::update_entity(EntityId id, Position position) {
    require_initialized();
    return entities_.update(id, position);
}
std::optional<EntityId> MockGameAdapter::spawn_entity(Position position, EntityKind kind) {
    require_initialized();
    return entities_.spawn(position, kind);
}
std::optional<EntityId> MockGameAdapter::spawn_temporary(Position position, EntityKind kind,
                                                         Clock::duration lifetime, Clock::time_point now) {
    require_initialized();
    if (kind == EntityKind::Player || lifetime <= Clock::duration::zero() ||
        now > Clock::time_point::max() - lifetime)
        throw std::invalid_argument("Invalid temporary entity");
    const auto id = entities_.spawn(position, kind);
    if (!id)
        return std::nullopt;
    try {
        deadlines_.emplace(*id, now + lifetime);
    } catch (...) {
        entities_.despawn(*id);
        throw;
    }
    return id;
}

std::size_t MockGameAdapter::expire(Clock::time_point now) {
    require_initialized();
    return std::erase_if(deadlines_, [&](const auto &deadline) {
        if (now < deadline.second)
            return false;
        fuelDistance_.erase(deadline.first);
        speedRemainder_.erase(deadline.first);
        entities_.despawn(deadline.first);
        return true;
    });
}

bool MockGameAdapter::set_part(EntityId id, std::uint8_t VehicleState::*field, unsigned index, bool enabled) {
    auto state = vehicle_state(id);
    if (!state || index >= 4)
        return false;
    auto &value = (*state).*field;
    const auto mask = 1U << index;
    value = static_cast<std::uint8_t>(enabled ? value | mask : value & ~mask);
    return entities_.set_vehicle(id, *state);
}

bool MockGameAdapter::set_door(EntityId id, unsigned index, bool open) {
    return set_part(id, &VehicleState::openDoors, index, open);
}

bool MockGameAdapter::set_window(EntityId id, unsigned index, bool enabled) {
    return set_part(id, &VehicleState::openWindows, index, enabled);
}

bool MockGameAdapter::set_light(EntityId id, unsigned index, bool enabled) {
    return set_part(id, &VehicleState::lights, index, enabled);
}

bool MockGameAdapter::set_wheel_damage(EntityId id, unsigned index, bool enabled) {
    return set_part(id, &VehicleState::damagedWheels, index, enabled);
}

bool MockGameAdapter::set_component(EntityId id, unsigned index, bool enabled) {
    return set_part(id, &VehicleState::components, index, enabled);
}

bool MockGameAdapter::customize_vehicle(EntityId id, std::uint32_t rgb, unsigned finish) {
    auto state = vehicle_state(id);
    if (!state || rgb > 0xffffff || finish > 3)
        return false;
    state->paintRgb = rgb;
    state->finish = static_cast<std::uint8_t>(finish);
    return entities_.set_vehicle(id, *state);
}

bool MockGameAdapter::collide_with_parked(EntityId moving, EntityId parked,
                                           std::chrono::milliseconds elapsed) {
    require_initialized();
    if (moving == parked || elapsed.count() <= 0 || elapsed.count() > 1000)
        return false;
    const auto a = entities_.find(moving), b = entities_.find(parked);
    if (!a || !b || a->kind != EntityKind::Vehicle || b->kind != EntityKind::Vehicle ||
        !a->vehicle.speedCmPerSec || b->vehicle.speedCmPerSec)
        return false;

    // Sweep two unit spheres. Only closing motion can produce a new impact.
    const double angle = a->vehicle.yaw * std::numbers::pi / 18000.0;
    const auto dx = std::sin(angle), dy = std::cos(angle);
    const auto x = b->position.x - a->position.x, y = b->position.y - a->position.y;
    const auto z = b->position.z - a->position.z;
    const auto forward = x * dx + y * dy, lateral = x * dy - y * dx;
    const auto discriminant = 4.0 - lateral * lateral - z * z;
    if (forward <= 0 || discriminant <= 0)
        return false;
    const auto contact = std::max(0.0, forward - std::sqrt(discriminant));
    const double reach = a->vehicle.speedCmPerSec * static_cast<double>(elapsed.count()) / 100000.0;
    if (contact > reach)
        return false;
    const Position stopped{a->position.x + contact * dx, a->position.y + contact * dy, a->position.z};
    if (std::abs(stopped.x) > 1'000'000 || std::abs(stopped.y) > 1'000'000)
        return false;

    const auto impact = std::clamp(static_cast<int>(std::lround(
        a->vehicle.speedCmPerSec * std::sqrt(discriminant) / 100.0)), 1, 100);
    auto struck = [impact](VehicleState state) {
        state.damage = static_cast<std::uint8_t>(std::min(100, state.damage + impact));
        if (state.damage == 100)
            state.engineOn = false;
        state.speedCmPerSec = 0;
        return state;
    };
    auto state = struck(a->vehicle);
    consume_fuel(moving, state, contact);
    speedRemainder_.erase(moving);
    speedRemainder_.erase(parked);
    return entities_.set_vehicle(moving, state) && entities_.set_vehicle(parked, struck(b->vehicle)) &&
           entities_.update(moving, stopped);
}

bool MockGameAdapter::damage_vehicle(EntityId id, int points) {
    auto state = vehicle_state(id);
    if (!state || points <= 0 || points > 100 || state->damage == 100)
        return false;
    state->damage = static_cast<std::uint8_t>(std::min(100, state->damage + points));
    if (state->damage == 100)
        state->engineOn = false;
    return entities_.set_vehicle(id, *state);
}

bool MockGameAdapter::refuel_vehicle(EntityId id, int millilitres) {
    auto state = vehicle_state(id);
    if (!state || state->engineOn || vehicle_motion(id) == VehicleMotion::Coasting || millilitres <= 0 ||
        millilitres > VehicleState::tankMl - state->fuelMl)
        return false;
    state->fuelMl = static_cast<std::uint16_t>(state->fuelMl + millilitres);
    return entities_.set_vehicle(id, *state);
}

void MockGameAdapter::consume_fuel(EntityId id, VehicleState &state, double metres) {
    if (!state.engineOn || metres <= 0)
        return;
    // Simulated consumption of 1 ml per 10 m, including fractional steps.
    auto &distance = fuelDistance_[id];
    distance += metres;
    const auto used = static_cast<unsigned>(distance / 10.0);
    if (used >= state.fuelMl) {
        state.engineOn = false;
        state.fuelMl = 0;
        distance = 0;
    } else {
        state.fuelMl = static_cast<std::uint16_t>(state.fuelMl - used);
        distance -= used * 10.0;
    }
}

bool MockGameAdapter::set_engine(EntityId id, bool enabled) {
    auto state = vehicle_state(id);
    if (!state)
        return false;
    state->engineOn = enabled;
    return entities_.set_vehicle(id, *state);
}

std::optional<VehicleMotion> MockGameAdapter::vehicle_motion(EntityId id) const {
    const auto state = vehicle_state(id);
    if (!state)
        return std::nullopt;
    const auto remainder = speedRemainder_.find(id);
    const auto speed = state->speedCmPerSec +
                       (remainder == speedRemainder_.end() ? 0.0 : remainder->second);
    if (speed > 0)
        return state->engineOn ? VehicleMotion::Powered : VehicleMotion::Coasting;
    if (state->damage == 100)
        return VehicleMotion::Disabled;
    return state->engineOn ? VehicleMotion::Idling : VehicleMotion::Parked;
}

bool MockGameAdapter::drive_vehicle(EntityId id, Position position, std::uint16_t yaw) {
    auto state = vehicle_state(id);
    if (!state || !state->engineOn || yaw >= 36000)
        return false;
    EntityStore::validate_position(position);
    const auto before = entities_.position(id).value();
    consume_fuel(id, *state, std::hypot(position.x - before.x, position.y - before.y));
    state->yaw = yaw;
    return entities_.set_vehicle(id, *state) && entities_.update(id, position);
}

bool MockGameAdapter::accelerate_vehicle(EntityId id, int accelerationCmPerSec2,
                                         std::chrono::milliseconds elapsed) {
    return accelerationCmPerSec2 >= 0 && accelerationCmPerSec2 <= 2000 &&
           integrate_vehicle(id, accelerationCmPerSec2, elapsed);
}

bool MockGameAdapter::brake_vehicle(EntityId id, int decelerationCmPerSec2,
                                    std::chrono::milliseconds elapsed) {
    return decelerationCmPerSec2 > 0 && decelerationCmPerSec2 <= 2000 &&
           integrate_vehicle(id, -decelerationCmPerSec2, elapsed);
}

bool MockGameAdapter::integrate_vehicle(EntityId id, int accelerationCmPerSec2,
                                        std::chrono::milliseconds elapsed) {
    require_initialized();
    const auto car = entities_.find(id);
    if (!car || car->kind != EntityKind::Vehicle || elapsed.count() <= 0 || elapsed.count() > 1000)
        return false;
    auto state = car->vehicle;
    if (!state.engineOn && accelerationCmPerSec2 > 0)
        return false;
    const double seconds = static_cast<double>(elapsed.count()) / 1000.0;
    const auto remainder = speedRemainder_.find(id);
    const double initial = state.speedCmPerSec +
                           (remainder == speedRemainder_.end() ? 0.0 : remainder->second);
    const double limit = accelerationCmPerSec2 < 0 ? 0.0 : 15000.0;
    const double active = accelerationCmPerSec2
                              ? std::min(seconds, (limit - initial) / accelerationCmPerSec2)
                              : seconds;
    const double finalSpeed = active < seconds ? limit :
                              std::clamp(initial + accelerationCmPerSec2 * active, 0.0, 15000.0);
    const double metres = ((initial + finalSpeed) * 0.5 * active +
                           finalSpeed * (seconds - active)) / 100.0;
    const auto heading = state.yaw * std::numbers::pi / 18000.0;
    auto next = car->position;
    next.x += std::sin(heading) * metres;
    next.y += std::cos(heading) * metres;
    if (std::abs(next.x) > 1'000'000 || std::abs(next.y) > 1'000'000)
        return false;
    state.speedCmPerSec = static_cast<std::uint16_t>(std::lround(finalSpeed));
    consume_fuel(id, state, metres);
    auto &fraction = speedRemainder_[id];
    if (!entities_.set_vehicle(id, state))
        return false;
    fraction = finalSpeed - state.speedCmPerSec;
    return entities_.update(id, next);
}

std::optional<int> MockGameAdapter::apply_damage(EntityId id, int amount) {
    require_initialized();
    if (amount <= 0 || amount > 100)
        return std::nullopt;
    const auto actor = entities_.find(id);
    if (!actor || !living(actor->kind) || !actor->status.health)
        return std::nullopt;
    const int remaining = std::max(0, actor->status.health - amount);
    if (!entities_.set_health(id, remaining))
        return std::nullopt;
    return remaining;
}

bool MockGameAdapter::attach(EntityId child, EntityId parent, Position offset) {
    require_initialized();
    return entities_.attach(child, parent, offset);
}
bool MockGameAdapter::detach(EntityId child) {
    require_initialized();
    return entities_.detach(child);
}
bool MockGameAdapter::interact_prop(EntityId actor, EntityId target, bool open) {
    require_initialized();
    const auto player = entities_.find(actor);
    const auto prop = entities_.find(target);
    if (!player || player->kind != EntityKind::Player || !prop || prop->kind != EntityKind::Prop)
        return false;
    const double x = player->position.x - prop->position.x;
    const double y = player->position.y - prop->position.y;
    const double z = player->position.z - prop->position.z;
    constexpr double reach = 2.0;
    if (x * x + y * y + z * z > reach * reach)
        return false;
    const auto desired = open ? EntityState::Open : EntityState::Idle;
    return prop->state == desired || entities_.set_state(target, desired);
}

bool MockGameAdapter::despawn_entity(EntityId id) {
    require_initialized();
    fuelDistance_.erase(id);
    speedRemainder_.erase(id);
    deadlines_.erase(id);
    return entities_.despawn(id);
}
void MockGameAdapter::process_events(std::span<const GameEvent> events) {
    require_initialized();
    if (events.size() > max_simulated_entities)
        throw std::invalid_argument("Mock event batch exceeds 1024");
    for (const auto &event : events) {
        EntityStore::validate_position(event.position);
        if (!entities_.position(event.entity) || entities_.parent(event.entity))
            throw std::invalid_argument("Unknown or attached mock entity");
    }
    for (const auto &event : events)
        update_entity(event.entity, event.position);
}
void MockGameAdapter::shutdown() noexcept {
    fuelDistance_.clear();
    speedRemainder_.clear();
    deadlines_.clear();
    entities_.clear();
    initialized_ = false;
}
} // namespace vimp
// ROCLIC
