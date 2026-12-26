// ROCLIC
#include "engine/entities/entity_store.hpp"
#include <cmath>
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace vimp {
namespace {
constexpr double worldLimit = 1'000'000.0;
bool within_bounds(Position p, double limit) {
    return std::abs(p.x) <= limit && std::abs(p.y) <= limit && std::abs(p.z) <= limit;
}
} // namespace

void EntityStore::validate_position(Position position) {
    if (!within_bounds(position, worldLimit))
        throw std::invalid_argument("Invalid entity position");
}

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
    if (kind < EntityKind::Object || kind > last_entity_kind)
        throw std::invalid_argument("Invalid entity kind");
    if (size_ >= capacity_)
        return std::nullopt;
    const auto handle = registry_.create();
    try {
        registry_.emplace<Position>(handle, position);
        registry_.emplace<EntityKind>(handle, kind);
        // Idle is implicit until an entity receives a non-default activity.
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
        registry_.remove<VehicleState>(handle);
        registry_.remove<Animation>(handle);
        registry_.remove<EntityState>(handle);
        registry_.remove<ActorStatus>(handle);
    } else {
        registry_.destroy(handle);
    }
}

bool EntityStore::despawn(EntityId id) {
    const auto handle = handle_from_id(id);
    if (!registry_.valid(handle) || !registry_.all_of<Position>(handle))
        return false;
    std::erase_if(attachments_, [id](const auto &link) {
        return link.first == id || link.second.parent == id;
    });
    recycle(handle);
    --size_;
    return true;
}

EntityId EntityStore::parent(EntityId child) const {
    const auto link = attachments_.find(child);
    return link == attachments_.end() ? 0 : link->second.parent;
}

bool EntityStore::attach(EntityId child, EntityId owner, Position offset) {
    const auto item = find(child);
    const auto origin = position(owner);
    if (!item || !origin || child == owner || parent(child) || parent(owner) ||
        (item->kind != EntityKind::Object && item->kind != EntityKind::Prop) ||
        !within_bounds(offset, 32.0) ||
        std::ranges::any_of(attachments_, [child](const auto &link) { return link.second.parent == child; }))
        return false;
    const Position next{origin->x + offset.x, origin->y + offset.y, origin->z + offset.z};
    if (!within_bounds(next, worldLimit))
        return false;
    attachments_.emplace(child, Attachment{owner, offset});
    registry_.get<Position>(handle_from_id(child)) = next;
    return true;
}

bool EntityStore::detach(EntityId child) {
    return attachments_.erase(child) != 0;
}

bool EntityStore::set_vehicle(EntityId id, VehicleState state) {
    const auto handle = handle_from_id(id);
    if (!registry_.valid(handle) || !registry_.all_of<EntityKind>(handle) ||
        registry_.get<EntityKind>(handle) != EntityKind::Vehicle || !valid_vehicle(EntityKind::Vehicle, state))
        return false;
    if (state == VehicleState{})
        registry_.remove<VehicleState>(handle);
    else
        registry_.emplace_or_replace<VehicleState>(handle, state);
    return true;
}

bool EntityStore::set_equipment(EntityId id, Equipment equipment) {
    const auto handle = handle_from_id(id);
    if (!registry_.valid(handle) || !registry_.all_of<EntityKind>(handle))
        return false;
    const auto kind = registry_.get<EntityKind>(handle);
    if (!living(kind) || kind == EntityKind::Animal || equipment > Equipment::BackpackAndRadio)
        return false;
    auto &status = registry_.get_or_emplace<ActorStatus>(handle);
    status.equipment = equipment;
    if (status == ActorStatus{})
        registry_.remove<ActorStatus>(handle);
    return true;
}

bool EntityStore::set_health(EntityId id, int health) {
    const auto handle = handle_from_id(id);
    if (health < 0 || health > 100 || !registry_.valid(handle) ||
        !registry_.all_of<EntityKind>(handle) || !living(registry_.get<EntityKind>(handle)))
        return false;
    auto &status = registry_.get_or_emplace<ActorStatus>(handle);
    status.health = static_cast<std::uint8_t>(health);
    if (status == ActorStatus{})
        registry_.remove<ActorStatus>(handle);
    return true;
}

bool EntityStore::set_animation(EntityId id, Animation animation) {
    const auto handle = handle_from_id(id);
    if (!registry_.valid(handle) || !registry_.all_of<EntityKind>(handle) ||
        !valid_animation(registry_.get<EntityKind>(handle), animation))
        return false;
    if (animation.clip == Clip::None)
        registry_.remove<Animation>(handle);
    else
        registry_.emplace_or_replace<Animation>(handle, animation);
    return true;
}

bool EntityStore::set_state(EntityId id, EntityState state) {
    const auto handle = handle_from_id(id);
    if (!registry_.valid(handle) || !registry_.all_of<EntityKind>(handle))
        return false;
    const auto kind = registry_.get<EntityKind>(handle);
    if ((kind != EntityKind::Object && kind < EntityKind::Pedestrian) || !valid_state(kind, state))
        return false;
    if (state == EntityState::Idle)
        registry_.remove<EntityState>(handle);
    else
        registry_.emplace_or_replace<EntityState>(handle, state);
    return true;
}

bool EntityStore::update(EntityId id, Position position) {
    validate_position(position);
    const auto handle = handle_from_id(id);
    if (!registry_.valid(handle))
        return false;
    auto *current = registry_.try_get<Position>(handle);
    if (!current || parent(id))
        return false;
    *current = position;
    for (auto it = attachments_.begin(); it != attachments_.end();) {
        const auto &[owner, offset] = it->second;
        if (owner == id) {
            const Position next{position.x + offset.x, position.y + offset.y, position.z + offset.z};
            if (!within_bounds(next, worldLimit)) {
                it = attachments_.erase(it);
                continue;
            }
            registry_.get<Position>(handle_from_id(it->first)) = next;
        }
        ++it;
    }
    return true;
}

std::optional<Entity> EntityStore::find(EntityId id) const {
    const auto handle = handle_from_id(id);
    if (!registry_.valid(handle) || !registry_.all_of<Position, EntityKind>(handle))
        return std::nullopt;
    const auto *state = registry_.try_get<EntityState>(handle);
    const auto *animation = registry_.try_get<Animation>(handle);
    const auto *status = registry_.try_get<ActorStatus>(handle);
    const auto *vehicle = registry_.try_get<VehicleState>(handle);
    return Entity{id, registry_.get<Position>(handle), registry_.get<EntityKind>(handle),
                  state ? *state : EntityState::Idle, animation ? *animation : Animation{},
                  status ? *status : ActorStatus{}, vehicle ? *vehicle : VehicleState{}, parent(id)};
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
        const auto *activity = registry_.try_get<EntityState>(handle);
        const auto state = activity ? *activity : EntityState::Idle;
        const auto *animation = registry_.try_get<Animation>(handle);
        const auto *status = registry_.try_get<ActorStatus>(handle);
        const auto *vehicle = registry_.try_get<VehicleState>(handle);
        result.push_back({external_id(handle), view.get<const Position>(handle), kind, state,
                          animation ? *animation : Animation{}, status ? *status : ActorStatus{}, vehicle ? *vehicle : VehicleState{},
                          parent(external_id(handle))});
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
