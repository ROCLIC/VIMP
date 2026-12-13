// ROCLIC
#pragma once
#include <functional>
#include <map>
#include <string>
#include <variant>

namespace vimp {
using ResourceSetting = std::variant<bool, double, std::string>;
using ResourceSettings = std::map<std::string, ResourceSetting, std::less<>>;

// ROCLIC
using ResourceProfiles = std::map<std::string, ResourceSettings, std::less<>>;
} // namespace vimp
// ROCLIC
