// ROCLIC
#include "adapters/mock/mock_scenario.hpp"
#include <cmath>
#include <stdexcept>

namespace vimp {
MockScenario::MockScenario(IGameAdapter &world) : world_(world) {
    const auto origin = world_.spawn_entity({});
    if (!origin)
        throw std::runtime_error("Cannot create the demo object");
    origin_ = *origin;
    vehicle_ = world_.spawn_entity({-4, -4, 0}, EntityKind::Vehicle);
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
