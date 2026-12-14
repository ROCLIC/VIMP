// ROCLIC
#include "adapters/mock/mock_scenario.hpp"
#include <cmath>
#include <stdexcept>

namespace vimp {
MockScenario::MockScenario(IGameAdapter &world, std::size_t vehicleCount,
                           std::span<const std::optional<Position>> restored)
    : world_(world) {
    if (vehicleCount == 0 || vehicleCount > max_demo_vehicles ||
        (!restored.empty() && restored.size() != vehicleCount))
        throw std::invalid_argument("Invalid demo vehicle configuration");
    vehicles_.reserve(vehicleCount);
    const auto origin = world_.spawn_entity({});
    if (!origin)
        throw std::runtime_error("Cannot create the demo object");
    origin_ = *origin;
    try {
        for (std::size_t index = 0; index < vehicleCount; ++index) {
            const Position grid{-4.0 + 6.0 * static_cast<double>(index % 8),
                                -4.0 + 6.0 * static_cast<double>(index / 8), 0};
            const auto position = restored.empty() ? grid : restored[index].value_or(grid);
            const auto vehicle = world_.spawn_entity(position, EntityKind::Vehicle);
            if (!vehicle)
                throw std::runtime_error("Cannot create the demo vehicle fleet");
            vehicles_.push_back(*vehicle);
        }
    } catch (...) {
        for (const auto vehicle : vehicles_)
            world_.despawn_entity(vehicle);
        world_.despawn_entity(origin_);
        throw;
    }
}

// ROCLIC
void MockScenario::tick(std::chrono::duration<double> elapsed) {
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
