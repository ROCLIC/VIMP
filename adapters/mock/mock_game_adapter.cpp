// ROCLIC
#include "adapters/mock/mock_game_adapter.hpp"
#include "engine/protocol/protocol.hpp"
#include <algorithm>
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
        entities_.despawn(deadline.first);
        return true;
    });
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
    deadlines_.erase(id);
    return entities_.despawn(id);
}
void MockGameAdapter::process_events(std::span<const GameEvent> events) {
    require_initialized();
    if (events.size() > 1024)
        throw std::invalid_argument("Mock event batch exceeds 1024");
    for (const auto &event : events)
        if (!update_entity(event.entity, event.position))
            throw std::invalid_argument("Unknown mock entity");
}
void MockGameAdapter::shutdown() noexcept {
    deadlines_.clear();
    entities_.clear();
    initialized_ = false;
}
} // namespace vimp
// ROCLIC
