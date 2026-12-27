// ROCLIC
#pragma once
#include "engine/core/resource_files.hpp"
#include <chrono>
#include <cstdint>
#include <optional>

namespace vimp {
struct GuardLease {
    std::filesystem::path path;
    std::string digest, identity, version, name, side, license;
    std::int64_t issued{}, until{};
    std::chrono::steady_clock::time_point nextCheck{}, deadline{};
    void check(bool force = false);
};

// ROCLIC
struct ProtectedResource {
    GuardLease lease;
    std::string manifest;
    ResourceFiles files;
};
std::optional<ProtectedResource> open_protected(const std::filesystem::path &directory,
                                                const std::string &name, bool server);
} // namespace vimp
// ROCLIC
