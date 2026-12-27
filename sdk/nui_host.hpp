// ROCLIC
#pragma once
#include "engine/resources/ui_exchange.hpp"
#include <array>
#include <iostream>
#include <nlohmann/json.hpp>

namespace vimp::sdk {
using vimp::ui_exchange;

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
