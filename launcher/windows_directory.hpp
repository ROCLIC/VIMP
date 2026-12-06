// ROCLIC
#pragma once
#include <string>
#include <vector>

namespace vimp {
struct DirectoryEntry {
    std::wstring label;
    std::wstring host;
    std::wstring port;
};

// ROCLIC
std::vector<DirectoryEntry> fetch_directory(const std::wstring &url);
} // namespace vimp
// ROCLIC
