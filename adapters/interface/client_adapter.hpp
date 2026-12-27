// ROCLIC
#pragma once
#include "engine/entities/types.hpp"
#include "engine/protocol/protocol.hpp"
#include <cmath>
#include <optional>
#include <span>

namespace vimp {
// Borrowed for the duration of present(). No connection handles or session credentials.
struct ClientFrame {
    std::uint64_t sequence;
    std::span<const Entity> entities;
    std::optional<EntityId> player;
    std::optional<EntityId> vehicle;
    std::uint8_t seat;
    std::optional<std::uint32_t> dayMs;
    std::optional<protocol::Weather> weather;
    std::optional<protocol::Environment> environment;

    // Value snapshot for a local camera or audio listener. Never follow a
    // different entity when the controlled subject is absent from this view.
    [[nodiscard]] std::optional<Entity> local_target() const {
        const auto target = vehicle ? vehicle : player;
        if (!sequence || !target || !*target || entities.size() > protocol::max_world_entities ||
            (vehicle ? seat > protocol::max_passenger_seats : seat != protocol::no_vehicle_seat))
            return {};
        const auto kind = vehicle ? EntityKind::Vehicle : EntityKind::Player;
        std::optional<Entity> result;
        for (const auto &entity : entities) {
            if (entity.id != *target)
                continue;
            const auto pos = entity.position;
            if (result || entity.kind != kind || !std::isfinite(pos.x) ||
                !std::isfinite(pos.y) || !std::isfinite(pos.z) ||
                !valid_vehicle(kind, entity.vehicle) || !valid_animation(kind, entity.animation) ||
                !valid_state(kind, entity.state) || !valid_status(kind, entity.status))
                return {};
            result = entity;
        }
        return result;
    }
};

// ROCLIC
class IClientAdapter {
  public:
    virtual ~IClientAdapter() = default;
    virtual void present(const ClientFrame &frame) = 0;
    virtual std::optional<MoveDirection> movement() = 0;
};
} // namespace vimp
// ROCLIC
