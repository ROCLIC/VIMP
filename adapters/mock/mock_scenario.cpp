// ROCLIC
#include "adapters/mock/mock_scenario.hpp"
#include "adapters/mock/mock_game_adapter.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace vimp {
MockTraffic::~MockTraffic() {
    if (world_.initialized()) {
        for (const auto &trip : trips_)
            world_.despawn_entity(trip.id);
    }
}

std::optional<EntityId> MockTraffic::spawn(Position start, Position end,
                                           std::chrono::milliseconds duration) {
    if (duration.count() <= 0 || start == end)
        throw std::invalid_argument("Invalid traffic route");
    EntityStore::validate_position(start);
    EntityStore::validate_position(end);
    if (trips_.size() >= max_demo_vehicles)
        return std::nullopt;
    trips_.reserve(max_demo_vehicles);
    const auto id = world_.spawn_entity(start, EntityKind::Traffic);
    if (!id)
        return std::nullopt;
    if (!world_.set_state(*id, EntityState::Driving)) {
        world_.despawn_entity(*id);
        return std::nullopt;
    }
    trips_.push_back({*id, start, end, duration, {}});
    return id;
}

void MockTraffic::advance(std::chrono::milliseconds elapsed) {
    if (elapsed.count() < 0)
        throw std::invalid_argument("Negative traffic step");
    for (auto &trip : trips_) {
        if (elapsed >= trip.duration - trip.age) {
            world_.despawn_entity(trip.id);
            trip.id = 0;
            continue;
        }
        trip.age += elapsed;
        const auto t = static_cast<double>(trip.age.count()) / static_cast<double>(trip.duration.count());
        const auto &a = trip.start;
        const auto &b = trip.end;
        const Position next{std::lerp(a.x, b.x, t), std::lerp(a.y, b.y, t), std::lerp(a.z, b.z, t)};
        if (!world_.update_entity(trip.id, next))
            trip.id = 0;
    }
    std::erase_if(trips_, [](const Trip &trip) { return trip.id == 0; });
}

MockScenario::MockScenario(IGameAdapter &world, std::size_t vehicleCount,
                           std::span<const std::optional<Position>> restored)
    : world_(world) {
    if (vehicleCount == 0 || vehicleCount > max_demo_vehicles ||
        (!restored.empty() && restored.size() != vehicleCount))
        throw std::invalid_argument("Invalid demo vehicle configuration");
    vehicles_.reserve(vehicleCount);
    slots_.reserve(vehicleCount);
    const auto origin = world_.spawn_entity({});
    if (!origin)
        throw std::runtime_error("Cannot create the demo object");
    origin_ = *origin;
    try {
        for (std::size_t index = 0; index < vehicleCount; ++index) {
            const Position grid{-4.0 + 6.0 * static_cast<double>(index % 8),
                                -4.0 + 6.0 * static_cast<double>(index / 8), 0};
            const auto position = restored.empty() ? grid : restored[index].value_or(grid);
            slots_.push_back({0, position});
            if (!ensure_vehicle(index + 1))
                throw std::runtime_error("Cannot create the demo vehicle fleet");
        }
    } catch (...) {
        for (const auto vehicle : vehicles_)
            world_.despawn_entity(vehicle);
        world_.despawn_entity(origin_);
        throw;
    }
}

// ROCLIC
std::optional<EntityId> MockScenario::ensure_vehicle(std::size_t slot) {
    if (!slot || slot > slots_.size())
        return std::nullopt;
    auto &record = slots_[slot - 1];
    if (record.entity) {
        if (world_.position(record.entity))
            return record.entity;
        std::erase(vehicles_, record.entity);
        record.entity = 0;
    }
    const auto created = world_.spawn_entity(record.last, EntityKind::Vehicle);
    if (!created)
        return std::nullopt;
    try {
        if (record.state != VehicleState{} && !world_.set_vehicle(*created, record.state)) {
            world_.despawn_entity(*created);
            return std::nullopt;
        }
        const auto prior = std::count_if(slots_.begin(), slots_.begin() + static_cast<std::ptrdiff_t>(slot - 1),
                                         [](const Slot &item) { return item.entity != 0; });
        vehicles_.insert(vehicles_.begin() + prior, *created);
    } catch (...) {
        world_.despawn_entity(*created);
        throw;
    }
    record.entity = *created;
    return created;
}

std::optional<EntityId> MockScenario::vehicle_for_slot(std::size_t slot) const {
    if (!slot || slot > slots_.size() || !slots_[slot - 1].entity)
        return std::nullopt;
    return slots_[slot - 1].entity;
}

std::optional<std::size_t> MockScenario::persistent_slot(EntityId entity) const {
    const auto found = std::ranges::find(slots_, entity, &Slot::entity);
    if (!entity || found == slots_.end())
        return std::nullopt;
    return static_cast<std::size_t>(found - slots_.begin()) + 1;
}

std::vector<Position> MockScenario::fleet_positions() const {
    std::vector<Position> positions;
    positions.reserve(slots_.size());
    for (const auto &slot : slots_)
        positions.push_back(slot.entity ? world_.position(slot.entity).value_or(slot.last) : slot.last);
    return positions;
}

std::vector<VehicleState> MockScenario::fleet_states() const {
    std::vector<VehicleState> states;
    states.reserve(slots_.size());
    for (const auto &slot : slots_)
        states.push_back(slot.entity ? world_.vehicle_state(slot.entity).value_or(slot.state) : slot.state);
    return states;
}

bool MockScenario::retire_vehicle(EntityId id) {
    const auto found = std::ranges::find(vehicles_, id);
    if (found == vehicles_.end())
        return false;
    auto &slot = slots_[*persistent_slot(id) - 1];
    if (const auto position = world_.position(id)) {
        slot.state = world_.vehicle_state(id).value_or(slot.state);
        if (!world_.despawn_entity(id))
            return false;
        slot.last = *position;
    }
    slot.entity = 0;
    vehicles_.erase(found);
    return true;
}

void MockScenario::tick(std::chrono::duration<double> elapsed) {
    for (auto &slot : slots_) {
        if (!slot.entity)
            continue;
        if (const auto position = world_.position(slot.entity)) {
            slot.last = *position;
            slot.state = world_.vehicle_state(slot.entity).value_or(slot.state);
        } else {
            std::erase(vehicles_, slot.entity);
            slot.entity = 0;
        }
    }
    const auto angle = elapsed.count();
    world_.update_entity(origin_, {10.0 * std::cos(angle), 10.0 * std::sin(angle), 0});
    if (elapsed < nextMarkerChange_)
        return;
    if (marker_) {
        world_.despawn_entity(*marker_);
        marker_.reset();
    } else {
        marker_ = world_.spawn_entity({0, 0, 2});
    }
    nextMarkerChange_ = elapsed + std::chrono::seconds(2);
}
} // namespace vimp
// ROCLIC
