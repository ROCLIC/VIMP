// ROCLIC
#pragma once
#include <charconv>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
// ROCLIC

namespace vimp {
class Arguments {
  public:
    Arguments(int argc, char **argv, const std::unordered_set<std::string> &allowed) {
        for (int i = 1; i < argc; ++i) {
            const std::string key(argv[i]);
            if (key == "--help" || key == "--version") {
                if (argc != 2)
                    throw std::invalid_argument("Use --help or --version alone");
                values_.emplace(key, "");
                return;
            }
            if (!allowed.contains(key) || i + 1 >= argc)
                throw std::invalid_argument("Unknown or incomplete argument: " + key);
            if (!values_.emplace(key, argv[++i]).second)
                throw std::invalid_argument("Duplicate argument: " + key);
        }
    }
    bool has(const std::string &key) const { return values_.contains(key); }
    std::string get(const std::string &key, std::string fallback) const {
        auto it = values_.find(key);
        return it == values_.end() ? fallback : it->second;
    }
    std::uint32_t number(const std::string &key, std::uint32_t fallback,
                         std::uint32_t maximum) const {
        if (!has(key))
            return fallback;
        const auto value = get(key, "");
        std::uint32_t result = 0;
        auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), result);
        if (error != std::errc{} || end != value.data() + value.size() || result > maximum)
            throw std::invalid_argument("Invalid integer for " + key);
        return result;
    }

  private:
    std::unordered_map<std::string, std::string> values_;
};
} // namespace vimp
// ROCLIC
