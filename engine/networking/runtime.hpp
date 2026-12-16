// ROCLIC
#pragma once
#include "engine/core/core.hpp"
#include "engine/protocol/protocol.hpp"
#include <memory>
#include <steam/isteamnetworkingutils.h>
#include <steam/steamnetworkingsockets.h>
#include <vector>

namespace vimp {
enum class HeartbeatSend { Queued, Deferred, Failed };

class NetworkRuntime {
  public:
    explicit NetworkRuntime(std::shared_ptr<spdlog::logger> logger);
    ~NetworkRuntime();
    NetworkRuntime(const NetworkRuntime &) = delete;
    NetworkRuntime &operator=(const NetworkRuntime &) = delete;
    ISteamNetworkingSockets &sockets() const { return *sockets_; }
    void pump() const { sockets_->RunCallbacks(); }
    bool send(HSteamNetConnection connection, const protocol::Packet &packet) const;
    HeartbeatSend send_heartbeat(HSteamNetConnection connection, const protocol::Packet &packet) const;
    bool send_lane(HSteamNetConnection connection, std::span<const std::uint8_t> bytes,
                   std::uint16_t lane) const;
    bool prioritize_control(HSteamNetConnection connection) const;
    bool send_world_fragment(HSteamNetConnection connection,
                             protocol::PreparedWorldFragment &fragment,
                             std::uint64_t session, bool allowCompression) const;
    bool send_world(HSteamNetConnection connection, std::span<const std::uint8_t> bytes) const;
    static std::vector<SteamNetworkingConfigValue_t> connection_options();
    // ROCLIC

  private:
    EResult queue_packet(HSteamNetConnection connection, const protocol::Packet &packet) const;
    ISteamNetworkingSockets *sockets_ = nullptr;
    std::shared_ptr<spdlog::logger> logger_;
};
struct MessageDeleter {
    void operator()(SteamNetworkingMessage_t *message) const { message->Release(); }
};
using MessagePtr = std::unique_ptr<SteamNetworkingMessage_t, MessageDeleter>;
class TrafficLimiter {
  public:
    TrafficLimiter(std::uint32_t messages, std::uint32_t bytes, Clock::time_point now)
        : maxMessages_(messages), maxBytes_(bytes), window_(now) {}
    bool allow(std::size_t bytes, Clock::time_point now);

  private:
    std::uint32_t maxMessages_, maxBytes_, messages_ = 0;
    std::size_t bytes_ = 0;
    Clock::time_point window_;
};
} // namespace vimp
// ROCLIC
