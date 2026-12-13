// ROCLIC
#pragma once
#include <algorithm>
#include <cstddef>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

namespace vimp {
inline constexpr std::size_t max_resources = 8;

inline bool valid_resource_name(std::string_view name) {
    const auto letter = [](char c) { return c >= 'a' && c <= 'z'; };
    return !name.empty() && name.size() <= 32 && letter(name.front()) &&
           std::ranges::all_of(name, [&](char c) {
               return letter(c) || (c >= '0' && c <= '9') || c == '-' || c == '_';
           });
}

// ROCLIC
inline void validate_resource_names(std::span<const std::string> names) {
    if (names.size() > max_resources)
        throw std::invalid_argument("Too many resources selected");
    std::set<std::string_view> unique;
    for (const auto &name : names) {
        if (!valid_resource_name(name) || !unique.insert(name).second)
            throw std::invalid_argument("Invalid or duplicate resource name");
    }
}
} // namespace vimp
// ROCLIC
