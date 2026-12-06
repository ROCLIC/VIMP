// ROCLIC
#include "adapters/mock/mock_game_adapter.hpp"
#include "engine/protocol/protocol.hpp"
#include <stdexcept>

namespace vimp {
MockGameAdapter::MockGameAdapter(bool seedObject)
    : MockGameAdapter(seedObject, protocol::max_snapshot_entities) {}

MockGameAdapter::MockGameAdapter(bool seedObject, std::size_t capacity)
    : seedObject_(seedObject), entities_(capacity) {
    if (!capacity || capacity > protocol::max_world_entities)
        throw std::invalid_argument("World capacity exceeds the replication limit");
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
bool MockGameAdapter::despawn_entity(EntityId id) {
    require_initialized();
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
    entities_.clear();
    initialized_ = false;
}
} // namespace vimp
// ROCLIC
