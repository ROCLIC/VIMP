#include "adapters/mock/mock_game_adapter.hpp"
#include <cmath>
#include <stdexcept>

namespace vimp {
void MockGameAdapter::require_initialized() const {
    if (!initialized_)
        throw std::logic_error("Adapter is not initialized");
}
void MockGameAdapter::initialize() {
    if (initialized_)
        throw std::logic_error("Adapter already initialized");
    entities_.emplace(1, Position{});
    initialized_ = true;
}
std::vector<Entity> MockGameAdapter::entities() const {
    require_initialized();
    std::vector<Entity> result;
    result.reserve(entities_.size());
    for (const auto &[id, position] : entities_)
        result.push_back({id, position});
    return result;
}
std::optional<Position> MockGameAdapter::position(EntityId id) const {
    require_initialized();
    const auto it = entities_.find(id);
    if (it == entities_.end())
        return std::nullopt;
    return it->second;
}
bool MockGameAdapter::update_entity(EntityId id, Position position) {
    require_initialized();
    for (double value : {position.x, position.y, position.z})
        if (!std::isfinite(value) || std::abs(value) > 1000000)
            throw std::invalid_argument("Invalid mock position");
    const auto it = entities_.find(id);
    if (it == entities_.end())
        return false;
    it->second = position;
    return true;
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
