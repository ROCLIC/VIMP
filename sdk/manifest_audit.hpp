// ROCLIC
#pragma once

#include <filesystem>
#include <iosfwd>

namespace vimp::sdk {
// ROCLIC
int audit_manifest(const std::filesystem::path &manifest, std::ostream &report);
int migrate_manifest(const std::filesystem::path &manifest, const std::filesystem::path &destination,
                     std::ostream &report);
} // namespace vimp::sdk
// ROCLIC
