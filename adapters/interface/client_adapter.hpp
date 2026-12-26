// ROCLIC
#pragma once
#include "engine/entities/types.hpp"
#include "engine/protocol/protocol.hpp"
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
