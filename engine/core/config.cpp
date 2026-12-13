// ROCLIC
#include "engine/core/config.hpp"
#include "engine/core/resource_names.hpp"
#include <charconv>
#include <fstream>
#include <iterator>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <unordered_set>
// ROCLIC

namespace vimp {
bool is_ipv4(std::string_view host) {
    for (int part = 0; part < 4; ++part) {
        const auto dot = host.find('.');
        const auto segment = host.substr(0, dot);
        if (segment.empty() || segment.size() > 3 || (segment.size() > 1 && segment[0] == '0'))
            return false;
        unsigned value = 0;
        auto [end, error] = std::from_chars(segment.data(), segment.data() + segment.size(), value);
        if (error != std::errc{} || end != segment.data() + segment.size() || value > 255)
            return false;
        if (part == 3)
            return dot == std::string_view::npos;
        if (dot == std::string_view::npos)
            return false;
        host.remove_prefix(dot + 1);
    }
    return false;
}
void ServerConfig::validate() const {
    const auto require = [](bool ok, const char *message) {
        if (!ok)
            throw std::invalid_argument(message);
    };
    require(!serverName.empty() && serverName.size() <= 64, "serverName: expected 1..64 bytes");
    for (const char c : serverName)
        require(static_cast<unsigned char>(c) >= 32 && static_cast<unsigned char>(c) <= 126,
                "serverName: expected printable ASCII");
    require(is_ipv4(host), "host: expected a canonical IPv4 address");
    require(port > 0, "port: expected 1..65535");
    require(maxPlayers >= 1 && maxPlayers <= 1024, "maxPlayers: expected 1..1024");
    require(tickRate >= 10 && tickRate <= 240, "tickRate: expected 10..240");
    require(snapshotRateHz >= 1 && snapshotRateHz <= 20 && snapshotRateHz <= tickRate,
            "snapshotRateHz: expected 1..20 and no higher than tickRate");
    require(logLevel == "trace" || logLevel == "debug" || logLevel == "info" ||
                logLevel == "warn" || logLevel == "error" || logLevel == "critical" ||
                logLevel == "off",
            "logLevel: unsupported value");
    require(heartbeatIntervalMs >= 100 && heartbeatIntervalMs <= 10000,
            "heartbeatIntervalMs: expected 100..10000");
    require(clientTimeoutMs >= heartbeatIntervalMs * 3 && clientTimeoutMs <= 60000,
            "clientTimeoutMs: expected at least 3 heartbeats and at most 60000");
    require(handshakeTimeoutMs >= 100 && handshakeTimeoutMs <= 30000,
            "handshakeTimeoutMs: expected 100..30000");
    require(maxMessagesPerSecond >= 4 && maxMessagesPerSecond <= 1000,
            "maxMessagesPerSecond: expected 4..1000");
    require(maxBytesPerSecond >= 256 && maxBytesPerSecond <= 1048576,
            "maxBytesPerSecond: expected 256..1048576");
    if (startResources)
        validate_resource_names(*startResources);
}
ServerConfig ServerConfig::parse(std::string_view text) {
    if (text.size() > 16384)
        throw std::invalid_argument("Configuration exceeds 16 KiB");
    // The schema has no nested objects. Reject all duplicate keys while parsing.
    std::unordered_set<std::string> seen;
    const auto callback = [&seen](int, nlohmann::json::parse_event_t event, nlohmann::json &value) {
        if (event == nlohmann::json::parse_event_t::key &&
            !seen.insert(value.get<std::string>()).second)
            throw std::invalid_argument("Duplicate configuration key");
        return true;
    };
    const auto json = nlohmann::json::parse(text, callback);
    if (!json.is_object())
        throw std::invalid_argument("Configuration must be an object");
    const std::unordered_set<std::string> allowed{"serverName",
                                                  "host",
                                                  "port",
                                                  "maxPlayers",
                                                  "tickRate",
                                                  "snapshotRateHz",
                                                  "logLevel",
                                                  "heartbeatIntervalMs",
                                                  "clientTimeoutMs",
                                                  "handshakeTimeoutMs",
                                                  "maxMessagesPerSecond",
                                                  "maxBytesPerSecond",
                                                  "startResources"};
    for (auto it = json.begin(); it != json.end(); ++it)
        if (!allowed.contains(it.key()))
            throw std::invalid_argument("Unknown configuration key: " + it.key());
    ServerConfig config;
    const auto number = [&json](const char *key, std::uint32_t fallback, std::uint64_t maximum) {
        if (!json.contains(key))
            return fallback;
        const auto &value = json.at(key);
        if (!value.is_number_integer() ||
            (value.is_number_integer() && !value.is_number_unsigned() &&
             value.get<std::int64_t>() < 0))
            throw std::invalid_argument(std::string(key) + ": expected an unsigned integer");
        const auto n = value.get<std::uint64_t>();
        if (n > maximum)
            throw std::invalid_argument(std::string(key) + ": integer out of range");
        return static_cast<std::uint32_t>(n);
    };
    const auto string = [&json](const char *key, const std::string &fallback) {
        if (!json.contains(key))
            return fallback;
        if (!json.at(key).is_string())
            throw std::invalid_argument(std::string(key) + ": expected a string");
        return json.at(key).get<std::string>();
    };
    config.serverName = string("serverName", config.serverName);
    config.host = string("host", config.host);
    config.logLevel = string("logLevel", config.logLevel);
    config.port = static_cast<std::uint16_t>(number("port", config.port, 65535));
    config.maxPlayers = number("maxPlayers", config.maxPlayers, 1024);
    config.tickRate = number("tickRate", config.tickRate, 240);
    config.snapshotRateHz = number("snapshotRateHz", config.snapshotRateHz, 20);
    config.heartbeatIntervalMs = number("heartbeatIntervalMs", config.heartbeatIntervalMs, 10000);
    config.clientTimeoutMs = number("clientTimeoutMs", config.clientTimeoutMs, 60000);
    config.handshakeTimeoutMs = number("handshakeTimeoutMs", config.handshakeTimeoutMs, 30000);
    config.maxMessagesPerSecond = number("maxMessagesPerSecond", config.maxMessagesPerSecond, 1000);
    config.maxBytesPerSecond = number("maxBytesPerSecond", config.maxBytesPerSecond, 1048576);
    if (const auto selection = json.find("startResources"); selection != json.end()) {
        if (!selection->is_array() || selection->size() > max_resources)
            throw std::invalid_argument("startResources: expected an array of up to eight names");
        config.startResources.emplace();
        for (const auto &value : *selection) {
            if (!value.is_string())
                throw std::invalid_argument("startResources: expected a resource name");
            config.startResources->push_back(value.get<std::string>());
        }
    }
    config.validate();
    return config;
}
ServerConfig ServerConfig::load(const std::filesystem::path &path) {
    std::ifstream input(path, std::ios::binary);
    if (!input)
        throw std::runtime_error("Cannot open configuration: " + path.string());
    std::string text(16385, '\0');
    input.read(text.data(), static_cast<std::streamsize>(text.size()));
    text.resize(static_cast<std::size_t>(input.gcount()));
    if (input.bad())
        throw std::runtime_error("Cannot read configuration");
    return parse(text);
}
} // namespace vimp
// ROCLIC
