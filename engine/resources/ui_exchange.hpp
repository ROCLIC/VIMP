// ROCLIC
#pragma once
#include "engine/resources/resource_manager.hpp"
#include <nlohmann/json.hpp>

namespace vimp {
inline nlohmann::json ui_exchange(ResourceManager &client, const std::string &owner,
                                  std::string_view line, std::uint64_t &sequence) {
    using Json = nlohmann::json;
    const auto request = Json::parse(line, [](int depth, auto, auto &) {
        if (depth > 1)
            throw std::invalid_argument("Expected a flat message");
        return true;
    });
    if (!request.is_array() || request.size() != 3 || !request[0].is_number_unsigned() ||
        request[0].get<std::uint64_t>() != sequence || !request[1].is_string())
        return {{"error", "invalid_message"}};
    // ROCLIC
    ResourceSetting value;
    if (request[2].is_boolean())
        value = request[2].get<bool>();
    else if (request[2].is_number())
        value = request[2].get<double>();
    else if (request[2].is_string())
        value = request[2].get<std::string>();
    else
        return {{"error", "invalid_value"}};
    auto reply = client.ui_request(owner, request[1].get<std::string>(), value);
    Json response{{"owner", owner}, {"id", sequence++}, {"messages", Json::array()}};
    if (!reply.error.empty())
        response["error"] = reply.error;
    if (reply.result)
        std::visit([&](const auto &item) { response["value"] = item; }, *reply.result);
    for (const auto &[topic, payload] : reply.messages)
        std::visit([&](const auto &item) { response["messages"].push_back({topic, item}); }, payload);
    return response;
}

} // namespace vimp
// ROCLIC
