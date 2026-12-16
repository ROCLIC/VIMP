// ROCLIC
#pragma once
#include <array>
#include <charconv>
#include <stdexcept>
#include <string_view>

namespace vimp {
struct ResourceVersion {
    std::array<unsigned, 3> components{};

    static ResourceVersion parse(std::string_view value) {
        ResourceVersion result;
        for (std::size_t i = 0; i < 3; ++i) {
            const auto end = value.find('.');
            const auto part = value.substr(0, end);
            if (part.empty() || part.size() > 6 || (part.size() > 1 && part.front() == '0') ||
                (end == value.npos) != (i == 2))
                throw std::invalid_argument("Expected numeric resource version major.minor.patch");
            const auto last = part.data() + part.size();
            const auto [ptr, ec] = std::from_chars(part.data(), last, result.components[i]);
            if (ec != std::errc{} || ptr != last)
                throw std::invalid_argument("Invalid resource version component");
            if (i != 2)
                value.remove_prefix(end + 1);
        }
        return result;
    }

    // ROCLIC
    bool satisfies(std::string_view requirement) const {
        const bool compatible = requirement.starts_with('^');
        const bool minimum = requirement.starts_with(">=");
        if (compatible || minimum)
            requirement.remove_prefix(compatible ? 1 : 2);
        const auto requested = parse(requirement).components;
        if (minimum)
            return components >= requested;
        if (!compatible || components == requested)
            return components == requested;
        if (components < requested || components[0] != requested[0])
            return false;
        if (requested[0])
            return true;
        return requested[1] != 0 && components[1] == requested[1];
    }
};
} // namespace vimp
// ROCLIC
