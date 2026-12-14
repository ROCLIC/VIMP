// ROCLIC
#include "engine/entities/entity_store.hpp"
#include <cmath>
#include <limits>
#include <stdexcept>

namespace vimp {
namespace {
void validate_position(Position position) {
    constexpr double limit = 1'000'000.0;
    for (const auto value : {position.x, position.y, position.z}) {
        if (!std::isfinite(value) || std::abs(value) > limit)
            throw std::invalid_argument("Invalid entity position");
    }
}
} // namespace

EntityId EntityStore::external_id(Handle handle) {
    const auto slot = entt::to_entity(handle);
    const auto generation = static_cast<EntityId>(entt::to_version(handle));
    return (generation << 32) | (slot + 1);
}

EntityStore::Handle EntityStore::handle_from_id(EntityId id) {
    const auto slot = static_cast<std::uint32_t>(id);
    const auto generation = static_cast<std::uint32_t>(id >> 32);
    if (slot == 0 || generation == std::numeric_limits<std::uint32_t>::max())
        return entt::null;
    return entt::entt_traits<Handle>::construct(slot - 1, generation);
}

std::optional<EntityId> EntityStore::spawn(Position position, EntityKind kind) {
    validate_position(position);
    if (kind < EntityKind::Object || kind > EntityKind::Pedestrian)
        throw std::invalid_argument("Invalid entity kind");
    if (size_ >= capacity_)
        return std::nullopt;
    const auto handle = registry_.create();
    try {
        registry_.emplace<Position>(handle, position);
        registry_.emplace<EntityKind>(handle, kind);
        if (kind == EntityKind::Pedestrian)
            registry_.emplace<EntityState>(handle, EntityState::Idle);
    } catch (...) {
        recycle(handle);
        throw;
    }
    ++size_;
    return external_id(handle);
}
// ROCLIC

void EntityStore::recycle(Handle handle) {
    if (entt::to_version(handle) == std::numeric_limits<std::uint32_t>::max() - 1) {
        // Retire this slot before its generation could wrap back to the first ID.
        registry_.remove<Position>(handle);
        registry_.remove<EntityKind>(handle);
        registry_.remove<EntityState>(handle);
    } else {
        registry_.destroy(handle);
    }
}

bool EntityStore::despawn(EntityId id) {
    const auto handle = handle_from_id(id);
    if (!registry_.valid(handle) || !registry_.all_of<Position>(handle))
        return false;
    recycle(handle);
    --size_;
    return true;
}

bool EntityStore::set_state(EntityId id, EntityState state) {
    const auto handle = handle_from_id(id);
    if (!registry_.valid(handle) || !registry_.all_of<EntityState>(handle) ||
        !valid_state(registry_.get<EntityKind>(handle), state))
        return false;
    registry_.replace<EntityState>(handle, state);
    return true;
}

bool EntityStore::update(EntityId id, Position position) {
    validate_position(position);
    const auto handle = handle_from_id(id);
    if (!registry_.valid(handle))
        return false;
    auto *current = registry_.try_get<Position>(handle);
    if (!current)
        return false;
    *current = position;
    return true;
}

std::optional<Position> EntityStore::position(EntityId id) const {
    const auto handle = handle_from_id(id);
    if (!registry_.valid(handle))
        return std::nullopt;
    if (const auto *current = registry_.try_get<Position>(handle))
        return *current;
    return std::nullopt;
}

std::vector<Entity> EntityStore::entities() const {
    const auto view = registry_.view<const Position, const EntityKind>();
    std::vector<Entity> result;
    result.reserve(size_);
    for (const auto handle : view) {
        const auto kind = view.get<const EntityKind>(handle);
        const auto state = kind == EntityKind::Pedestrian ? registry_.get<EntityState>(handle)
                                                         : EntityState::Idle;
        result.push_back({external_id(handle), view.get<const Position>(handle), kind, state});
    }
    return result;
}

void EntityStore::clear() noexcept {
    const auto view = registry_.view<const Position>();
    while (!view.empty())
        despawn(external_id(*view.begin()));
}
} // namespace vimp
// ROCLIC
