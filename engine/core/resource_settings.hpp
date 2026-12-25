// ROCLIC
#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <variant>

namespace vimp {
using ResourceSetting = std::variant<bool, double, std::string>;
using ResourceSettings = std::map<std::string, ResourceSetting, std::less<>>;

// ROCLIC
struct ResourceBudget {
    std::uint32_t heapKiB = 2048;
    std::uint32_t instructionBlocks = 25;
    std::uint64_t cpuUnitsPerTick = 0;
    bool valid() const {
        return heapKiB >= 512 && heapKiB <= 2048 && instructionBlocks >= 1 &&
               instructionBlocks <= 25 && cpuUnitsPerTick <= 1000000000;
    }
};
using ResourceBudgets = std::map<std::string, ResourceBudget, std::less<>>;
using ResourceProfiles = std::map<std::string, ResourceSettings, std::less<>>;
} // namespace vimp
// ROCLIC
