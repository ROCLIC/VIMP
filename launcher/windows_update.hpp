// ROCLIC
#pragma once
#include <filesystem>
#include <string>
namespace vimp {
// ROCLIC
struct Startup {
    int code{};
    bool finished{};
    const wchar_t *notice{};
};
Startup update(const std::filesystem::path &root, std::string_view arguments);
bool installed_client(const std::filesystem::path &root);
}
// ROCLIC
