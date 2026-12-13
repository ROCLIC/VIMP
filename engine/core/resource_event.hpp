// ROCLIC
#pragma once
#include "engine/core/resource_names.hpp"
#include "engine/core/resource_settings.hpp"
#include <cmath>

namespace vimp {
inline constexpr std::size_t max_resource_event_text_bytes = 128;

// ROCLIC
inline bool valid_resource_event_value(const ResourceSetting &value) {
    if (const auto *number = std::get_if<double>(&value))
        return std::isfinite(*number);
    if (const auto *text = std::get_if<std::string>(&value))
        return text->size() <= max_resource_event_text_bytes;
    return std::holds_alternative<bool>(value);
}
} // namespace vimp
// ROCLIC
