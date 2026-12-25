// ROCLIC
#pragma once
#include "engine/core/resource_settings.hpp"
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
// ROCLIC

namespace vimp {
inline constexpr std::uint32_t max_interest_radius = 5000;
inline constexpr std::uint32_t min_world_budget = 2048;
struct ServerConfig {
    std::string serverName = "VIMP Development Server";
    std::string host = "127.0.0.1";
    std::uint16_t port = 30120;
    std::uint32_t maxPlayers = 32;
    std::uint32_t tickRate = 30;
    std::uint32_t idleTickRate = 0;
    std::uint32_t snapshotRateHz = 10;
    std::uint32_t interestRadius = 0;
    std::string logLevel = "debug";
    std::uint32_t heartbeatIntervalMs = 1000;
    std::uint32_t clientTimeoutMs = 10000;
    std::uint32_t handshakeTimeoutMs = 5000;
    std::uint32_t maxMessagesPerSecond = 60;
    std::uint32_t maxBytesPerSecond = 16384;
    std::uint32_t worldBytesPerSecond = 0;
    std::uint32_t abandonedVehicleMs = 0;
    std::uint32_t resourceProfileIntervalMs = 0;
    std::optional<std::vector<std::string>> startResources;
    ResourceProfiles resourceSettings;
    ResourceBudgets resourceBudgets;
    void validate() const;
    static ServerConfig parse(std::string_view json);
    static ServerConfig load(const std::filesystem::path &path);
};
bool is_ipv4(std::string_view host);
} // namespace vimp
// ROCLIC
