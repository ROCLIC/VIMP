// ROCLIC
#include "adapters/mock/mock_game_adapter.hpp"
#include "adapters/mock/mock_scenario.hpp"

namespace vimp {
std::unique_ptr<IServerAdapter> make_server_adapter(std::size_t capacity) {
    return std::make_unique<MockGameAdapter>(false, capacity);
}

// ROCLIC
std::unique_ptr<IServerScenario> make_demo_scenario(
    IServerAdapter &world, std::size_t vehicles, std::span<const std::optional<Position>> restored) {
    return std::make_unique<MockScenario>(world, vehicles, restored);
}
} // namespace vimp
// ROCLIC
