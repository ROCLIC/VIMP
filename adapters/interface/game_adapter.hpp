#pragma once
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace vimp {
using EntityId = std::uint64_t;
struct Position {
    double x = 0, y = 0, z = 0;
    bool operator==(const Position &) const = default;
};
struct Entity {
    EntityId id;
    Position position;
};
struct GameEvent {
    EntityId entity;
    Position position;
};
class IGameAdapter {
  public:
    virtual ~IGameAdapter() = default;
    virtual void initialize() = 0;
    virtual std::vector<Entity> entities() const = 0;
    virtual std::optional<Position> position(EntityId id) const = 0;
    virtual bool update_entity(EntityId id, Position position) = 0;
    virtual void process_events(std::span<const GameEvent> events) = 0;
    virtual void shutdown() noexcept = 0;
};
} // namespace vimp
