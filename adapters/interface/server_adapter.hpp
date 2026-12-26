// ROCLIC
#pragma once
#include "adapters/interface/game_adapter.hpp"
#include <chrono>
#include <concepts>
#include <memory>
#include <stdexcept>
#include <utility>

namespace vimp {
inline constexpr std::size_t max_demo_vehicles = 32;

class IServerAdapter : public IStatefulGameAdapter {
  public:
    virtual std::size_t expire(std::chrono::steady_clock::time_point now) = 0;
    virtual bool attach(EntityId child, EntityId parent, Position offset) = 0;
    virtual bool detach(EntityId child) = 0;
    virtual bool interact_prop(EntityId actor, EntityId target, bool open) = 0;
    bool drive_vehicle(EntityId id, Position position, std::uint16_t yaw) override = 0;
    std::optional<VehicleState> vehicle_state(EntityId id) const override = 0;
    bool set_vehicle(EntityId id, VehicleState state) override = 0;
    bool set_light(EntityId id, unsigned index, bool enabled) override = 0;
};

class IServerScenario {
  public:
    virtual ~IServerScenario() = default;
    virtual void tick(std::chrono::duration<double> elapsed) = 0;
    virtual std::span<const EntityId> vehicles() const = 0;
    virtual std::optional<EntityId> vehicle_for_slot(std::size_t slot) const = 0;
    virtual std::vector<Position> fleet_positions() const = 0;
    virtual std::vector<VehicleState> fleet_states() const = 0;
};

// ROCLIC
// The provider supplies a fresh adapter. Shutdown must tolerate partial initialization.
template <std::derived_from<IGameAdapter> T> class AdapterSession {
  public:
    explicit AdapterSession(std::unique_ptr<T> adapter) : adapter_(std::move(adapter)) {
        if (!adapter_)
            throw std::invalid_argument("Missing world adapter");
        try {
            adapter_->initialize();
        } catch (...) {
            adapter_->shutdown();
            throw;
        }
    }
    ~AdapterSession() { adapter_->shutdown(); }
    AdapterSession(const AdapterSession &) = delete;
    AdapterSession &operator=(const AdapterSession &) = delete;
    T &get() & noexcept { return *adapter_; }

  private:
    std::unique_ptr<T> adapter_;
};

// Exactly one provider is linked into the dedicated executable.
std::unique_ptr<IServerAdapter> make_server_adapter(std::size_t capacity);
std::unique_ptr<IServerScenario> make_demo_scenario(
    IServerAdapter &world, std::size_t vehicles, std::span<const std::optional<Position>> restored);
} // namespace vimp
// ROCLIC
