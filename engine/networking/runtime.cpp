// ROCLIC
#include "engine/networking/runtime.hpp"
#include <array>
#include <atomic>
#include <cstring>
#include <stdexcept>
// ROCLIC

namespace vimp {
namespace {
// GNS exposes a process-wide runtime. Enforce exclusive ownership, including in tests.
std::atomic_flag runtimeOwned = ATOMIC_FLAG_INIT;
} // namespace
NetworkRuntime::NetworkRuntime(std::shared_ptr<spdlog::logger> logger)
    : logger_(std::move(logger)) {
    if (!logger_)
        throw std::invalid_argument("Network runtime requires a logger");
    if (runtimeOwned.test_and_set())
        throw std::logic_error("Network runtime already exists");
    SteamDatagramErrMsg error{};
    if (!GameNetworkingSockets_Init(nullptr, error)) {
        runtimeOwned.clear();
        throw std::runtime_error(std::string("GameNetworkingSockets initialization failed: ") +
                                 error);
    }
    sockets_ = SteamNetworkingSockets();
    try {
        logger_->info("[NET] Network initialized");
    } catch (...) {
        GameNetworkingSockets_Kill();
        runtimeOwned.clear();
        throw;
    }
}
NetworkRuntime::~NetworkRuntime() {
    GameNetworkingSockets_Kill();
    runtimeOwned.clear();
}
bool NetworkRuntime::send(HSteamNetConnection connection, const protocol::Packet &packet) const {
    return queue_packet(connection, packet) == k_EResultOK;
}

HeartbeatSend NetworkRuntime::send_heartbeat(HSteamNetConnection connection,
                                             const protocol::Packet &packet) const {
    const auto result = queue_packet(connection, packet);
    if (result == k_EResultOK)
        return HeartbeatSend::Queued;
    if (result == k_EResultLimitExceeded)
        return HeartbeatSend::Deferred;
    return HeartbeatSend::Failed;
}

EResult NetworkRuntime::queue_packet(HSteamNetConnection connection, const protocol::Packet &packet) const {
    const auto bytes = protocol::encode(packet);
    const auto kind = protocol::type(packet);
    auto flags = protocol::reliable(kind) ? k_nSteamNetworkingSend_ReliableNoNagle
                                          : k_nSteamNetworkingSend_UnreliableNoNagle;
    if (kind == protocol::Type::PositionSnapshot || kind == protocol::Type::PlayerState ||
        kind == protocol::Type::WorldFragment)
        flags = k_nSteamNetworkingSend_UnreliableNoDelay;
    return sockets_->SendMessageToConnection(connection, bytes.data(),
                                             static_cast<std::uint32_t>(bytes.size()), flags,
                                             nullptr);
}
bool NetworkRuntime::send_world_fragment(HSteamNetConnection connection,
                                         protocol::PreparedWorldFragment &fragment,
                                         std::uint64_t session, bool allowCompression) const {
    return send_world(connection, fragment.for_session(session, allowCompression));
}

bool NetworkRuntime::send_world(HSteamNetConnection connection, std::span<const std::uint8_t> bytes) const {
    return send_lane(connection, bytes, 1);
}

bool NetworkRuntime::send_lane(HSteamNetConnection connection, std::span<const std::uint8_t> bytes,
                               std::uint16_t lane) const {
    if (bytes.empty() || bytes.size() > protocol::max_packet_size || lane < 1 || lane > 2)
        return false;
    auto *message = SteamNetworkingUtils()->AllocateMessage(static_cast<int>(bytes.size()));
    if (!message)
        return false;
    std::memcpy(message->m_pData, bytes.data(), bytes.size());
    message->m_conn = connection;
    message->m_nFlags = k_nSteamNetworkingSend_UnreliableNoDelay;
    message->m_idxLane = lane;
    int64 result = 0;
    // The transport owns the message after this call, including on failure.
    sockets_->SendMessages(1, &message, &result, true);
    return result > 0;
}
bool NetworkRuntime::prioritize_control(HSteamNetConnection connection) const {
    constexpr std::array priorities{0, 1, 2};
    return sockets_->ConfigureConnectionLanes(connection, static_cast<int>(priorities.size()),
                                              priorities.data(), nullptr) == k_EResultOK;
}
std::vector<SteamNetworkingConfigValue_t> NetworkRuntime::connection_options() {
    std::vector<SteamNetworkingConfigValue_t> options(7);
    options[0].SetInt32(k_ESteamNetworkingConfig_RecvMaxMessageSize,
                        static_cast<std::int32_t>(protocol::max_packet_size));
    options[1].SetInt32(k_ESteamNetworkingConfig_RecvBufferSize, 32768);
    options[2].SetInt32(k_ESteamNetworkingConfig_RecvBufferMessages, 128);
    options[3].SetInt32(k_ESteamNetworkingConfig_SendBufferSize, 32768);
    options[4].SetInt32(k_ESteamNetworkingConfig_TimeoutInitial, 5000);
    options[5].SetInt32(k_ESteamNetworkingConfig_TimeoutConnected, 10000);
    options[6].SetInt32(k_ESteamNetworkingConfig_IP_AllowWithoutAuth, 1);
    return options;
}
bool TrafficLimiter::allow(std::size_t bytes, Clock::time_point now) {
    if (now - window_ >= std::chrono::seconds(1)) {
        window_ = now;
        messages_ = 0;
        bytes_ = 0;
    }
    if (messages_ >= maxMessages_ || bytes > maxBytes_ - bytes_)
        return false;
    ++messages_;
    bytes_ += bytes;
    return true;
}
} // namespace vimp
// ROCLIC
