// ROCLIC
#pragma once
#include "engine/resources/resource_manager.hpp"
#include <array>
#include <iostream>
#include <nlohmann/json.hpp>

namespace vimp::sdk {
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

// ROCLIC
inline int nui_host(const std::filesystem::path &folder) {
    const auto path = std::filesystem::canonical(folder);
    const auto owner = path.filename().string();
    const std::vector<std::string> selected{owner};
    read_resource_interface(folder);
    ResourceManager client(nullptr);
    client.start(path.parent_path(), selected);
    std::cout << nlohmann::json{{"ready", owner}}.dump() << std::endl;
    std::uint64_t sequence = 1;
    std::array<char, 2049> line{};
    while (std::cin.getline(line.data(), line.size())) {
        try {
            const auto length = static_cast<std::size_t>(std::cin.gcount()) - 1;
            const auto reply = ui_exchange(client, owner, {line.data(), length}, sequence);
            std::cout << reply.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace) << std::endl;
        } catch (const std::exception &) {
            std::cout << R"({"error":"invalid_message"})" << std::endl;
        }
    }
    return 0;
}
} // namespace vimp::sdk
// ROCLIC
