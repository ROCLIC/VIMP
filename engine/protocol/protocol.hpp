#pragma once
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <variant>
#include <vector>

namespace vimp::protocol {
inline constexpr std::uint16_t version = 2;
inline constexpr std::uint32_t heartbeat_capability = 1U << 0;
inline constexpr std::uint32_t graceful_disconnect_capability = 1U << 1;
inline constexpr std::uint32_t supported_capabilities =
    heartbeat_capability | graceful_disconnect_capability;
inline constexpr std::size_t header_size = 12;
inline constexpr std::size_t max_packet_size = 256;
enum class Type : std::uint8_t {
    ClientHello = 1,
    ServerWelcome,
    ClientDisconnect,
    Ping,
    Pong,
    Error
};
enum class ErrorCode : std::uint16_t {
    InvalidPacket = 1,
    UnexpectedMessage,
    ServerFull,
    HandshakeTimeout,
    Timeout,
    RateLimit,
    ServerShutdown,
    InternalError,
    UnsupportedCapabilities
};
struct ClientHello {
    std::uint64_t nonce;
    std::string name;
    std::uint32_t requestedCapabilities = supported_capabilities;
    std::uint32_t requiredCapabilities = supported_capabilities;
    bool operator==(const ClientHello &) const = default;
};
struct ServerWelcome {
    std::uint64_t session;
    std::uint64_t nonce;
    std::uint32_t heartbeatMs;
    std::uint32_t timeoutMs;
    std::uint32_t capabilities = supported_capabilities;
    bool operator==(const ServerWelcome &) const = default;
};
struct ClientDisconnect {
    std::uint64_t session;
    std::uint16_t reason = 0;
    bool operator==(const ClientDisconnect &) const = default;
};
struct Ping {
    std::uint64_t session;
    std::uint64_t sequence;
    bool operator==(const Ping &) const = default;
};
struct Pong {
    std::uint64_t session;
    std::uint64_t sequence;
    bool operator==(const Pong &) const = default;
};
struct Error {
    ErrorCode code;
    std::string message;
    bool operator==(const Error &) const = default;
};
using Packet = std::variant<ClientHello, ServerWelcome, ClientDisconnect, Ping, Pong, Error>;
Type type(const Packet &packet);
bool reliable(Type type);
std::vector<std::uint8_t> encode(const Packet &packet);
std::expected<Packet, std::string> decode(std::span<const std::uint8_t> bytes);
} // namespace vimp::protocol
