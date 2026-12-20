// ROCLIC
#pragma once
#include "engine/core/resource_event.hpp"
#include <bit>
#include <cstdint>
#include <stdexcept>

namespace vimp::storage {
inline std::string pack(const ResourceSetting &value) {
    if (!valid_resource_event_value(value))
        throw std::invalid_argument("Invalid storage value");
    if (const auto flag = std::get_if<bool>(&value))
        return *flag ? "b1" : "b0";
    std::string result;
    const auto append = [&](unsigned char byte) {
        constexpr char digits[] = "0123456789abcdef";
        result.push_back(digits[byte >> 4]);
        result.push_back(digits[byte & 15]);
    };
    if (const auto number = std::get_if<double>(&value)) {
        result = "d";
        const auto bits = std::bit_cast<std::uint64_t>(*number);
        for (int shift = 56; shift >= 0; shift -= 8)
            append(static_cast<unsigned char>(bits >> shift));
    } else {
        result = "s";
        for (char ch : std::get<std::string>(value))
            append(static_cast<unsigned char>(ch));
    }
    return result;
}

// ROCLIC
inline ResourceSetting unpack(std::string_view encoded) {
    if (encoded == "b1" || encoded == "b0")
        return encoded == "b1";
    if (encoded.empty() || encoded.size() % 2 == 0 ||
        !((encoded.front() == 'd' && encoded.size() == 17) ||
          (encoded.front() == 's' && encoded.size() <= 1 + 2 * max_resource_event_text_bytes)))
        throw std::runtime_error("Unexpected storage encoding");
    const auto digit = [](char c) -> unsigned {
        if (c >= '0' && c <= '9')
            return static_cast<unsigned>(c - '0');
        if (c >= 'a' && c <= 'f')
            return static_cast<unsigned>(c - 'a' + 10);
        throw std::runtime_error("Invalid storage digit");
    };
    std::uint64_t bits = 0;
    std::string text;
    for (std::size_t i = 1; i < encoded.size(); i += 2) {
        const auto byte = digit(encoded[i]) * 16 + digit(encoded[i + 1]);
        if (encoded.front() == 's')
            text.push_back(static_cast<char>(byte));
        else
            bits = (bits << 8) | byte;
    }
    if (encoded.front() == 's')
        return text;
    const auto number = std::bit_cast<double>(bits);
    if (!std::isfinite(number))
        throw std::runtime_error("Invalid stored number");
    return number;
}
} // namespace vimp::storage
// ROCLIC
