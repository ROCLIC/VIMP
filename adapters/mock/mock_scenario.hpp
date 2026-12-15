// ROCLIC
#pragma once
#include "adapters/interface/game_adapter.hpp"
#include <chrono>

namespace vimp {
inline constexpr std::size_t max_demo_vehicles = 32;

class MockGameAdapter;

class MockTraffic {
  public:
    explicit MockTraffic(MockGameAdapter &world) : world_(world) {}
    ~MockTraffic();
    MockTraffic(const MockTraffic &) = delete;
    MockTraffic &operator=(const MockTraffic &) = delete;
    std::optional<EntityId> spawn(Position start, Position end, std::chrono::milliseconds duration);
    void advance(std::chrono::milliseconds elapsed);

  private:
    struct Trip {
        EntityId id;
        Position start, end;
        std::chrono::milliseconds duration, age;
    };
    MockGameAdapter &world_;
    std::vector<Trip> trips_;
};

class MockScenario {
  public:
    explicit MockScenario(IGameAdapter &world, std::size_t vehicleCount = 1,
                          std::span<const std::optional<Position>> restored = {});
    std::optional<EntityId> vehicle() const {
        return vehicles_.empty() ? std::nullopt : std::optional(vehicles_.front());
    }
    std::optional<EntityId> vehicle_for_slot(std::size_t slot) const;
    std::optional<std::size_t> persistent_slot(EntityId entity) const;
    std::vector<Position> fleet_positions() const;
    std::vector<VehicleState> fleet_states() const;
    MockScenario(const MockScenario &) = delete;
    MockScenario &operator=(const MockScenario &) = delete;
    std::optional<EntityId> ensure_vehicle(std::size_t slot);
    bool retire_vehicle(EntityId id);
    std::span<const EntityId> vehicles() const { return vehicles_; }
    // ROCLIC
    void tick(std::chrono::duration<double> elapsed);

  private:
    IGameAdapter &world_;
    EntityId origin_{};
    struct Slot {
        EntityId entity;
        Position last;
        VehicleState state{};
    };
    std::vector<Slot> slots_;
    std::vector<EntityId> vehicles_;
    std::optional<EntityId> marker_;
    std::chrono::duration<double> nextMarkerChange_ = std::chrono::seconds(2);
};
} // namespace vimp
// ROCLIC
