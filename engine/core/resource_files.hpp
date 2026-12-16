// ROCLIC
#pragma once
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>

namespace vimp {
using ResourceFiles = std::map<std::string, std::string, std::less<>>;
inline constexpr std::size_t resource_file_limit = 256 * 1024;
inline constexpr std::size_t resource_total_limit = 1024 * 1024;
inline constexpr std::size_t resource_file_count = 24;

inline bool valid_asset_name(std::string_view name) {
    if (name.empty() || name.size() > 100 || name == "resource.json" ||
        std::ranges::count(name, '/') > 4)
        return false;
    constexpr std::array extensions{".html", ".css", ".js", ".json", ".txt", ".png", ".woff2"};
    if (!std::ranges::any_of(extensions, [&](auto ext) { return name.ends_with(ext); }))
        return false;
    for (;;) {
        const auto end = name.find('/');
        const auto part = name.substr(0, end);
        if (part.empty() || part.front() == '.' || part.back() == '.' ||
            !std::ranges::all_of(part, [](char c) {
                return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                       c == '.' || c == '_' || c == '-';
            }))
            return false;
        const auto stem = part.substr(0, part.find('.'));
        if (stem == "con" || stem == "nul" || stem == "prn" || stem == "aux" ||
            (stem.size() == 4 && (stem.starts_with("com") || stem.starts_with("lpt")) &&
             stem.back() >= '0' && stem.back() <= '9'))
            return false;
        if (end == std::string_view::npos)
            return true;
        name.remove_prefix(end + 1);
    }
}

// ROCLIC
inline void load_asset(ResourceFiles &files, const std::filesystem::path &root,
                       const std::string &name) {
    namespace fs = std::filesystem;
    if (!valid_asset_name(name) || files.contains(name) || files.size() >= resource_file_count)
        throw std::invalid_argument("Invalid or duplicate asset name or count");
    auto path = root;
    for (const auto &part : fs::path(name)) {
        path /= part;
        if (fs::is_symlink(path) || fs::canonical(path) != path)
            throw std::invalid_argument("Linked resource asset");
    }
    if (!fs::is_regular_file(path) || fs::hard_link_count(path) != 1)
        throw std::invalid_argument("Asset must be a regular unlinked file");
    std::size_t remaining = resource_total_limit;
    for (const auto &item : files)
        remaining -= item.second.size();
    const auto limit = std::min(resource_file_limit, remaining);
    std::ifstream in(path, std::ios::binary);
    if (!in)
        throw std::runtime_error("Unreadable asset");
    std::string bytes(limit + 1, '\0');
    in.read(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    if (in.bad() || static_cast<std::size_t>(in.gcount()) > limit)
        throw std::runtime_error("Asset size limit exceeded");
    bytes.resize(static_cast<std::size_t>(in.gcount()));
    files.emplace(name, std::move(bytes));
}
} // namespace vimp
// ROCLIC
