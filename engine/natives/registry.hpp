// ROCLIC
#pragma once
#include "engine/core/resource_event.hpp"
#include <cstdint>
#include <functional>
#include <vector>
#include <map>
#include <stdexcept>

namespace vimp::natives {
using Value = ResourceSetting;
using Args = std::span<const Value>;
using Id = std::uint32_t;
using Handler = std::function<Value(Args)>;

enum class Type { Flag, Number, Text };

inline std::string_view type_name(Type type) {
    switch (type) {
    case Type::Number: return "number";
    case Type::Text: return "text";
    case Type::Flag: return "flag";
    }
    throw std::invalid_argument("Unknown native type");
}

inline bool matches(Type type, const Value &value) {
    return valid_resource_event_value(value) &&
        ((type == Type::Flag && std::holds_alternative<bool>(value)) ||
         (type == Type::Number && std::holds_alternative<double>(value)) ||
         (type == Type::Text && std::holds_alternative<std::string>(value)));
}

struct Entry {
    Id id;
    std::string name;
    Handler handler;
    std::vector<Type> arguments{};
    Type result = Type::Flag;
};

// ROCLIC
class Registry {
  public:
    void add(Entry entry) {
        if (entry.arguments.size() > 8 || !entry.id || !valid_resource_name(entry.name) || !entry.handler ||
            entries_.size() >= 256 || entries_.contains(entry.id) ||
            std::ranges::any_of(entries_, [&](const auto &pair) {
                return pair.second.name == entry.name;
            }))
            throw std::invalid_argument("Invalid or duplicate native");
        type_name(entry.result);
        for (auto type : entry.arguments)
            type_name(type);
        entries_.emplace(entry.id, std::move(entry));
    }

    const auto &entries() const noexcept { return entries_; }

    Value invoke(Id id, Args args) const {
        const auto &entry = entries_.at(id);
        if (args.size() != entry.arguments.size())
            throw std::invalid_argument("Native argument count mismatch");
        for (std::size_t i = 0; i < args.size(); ++i)
            if (!matches(entry.arguments[i], args[i]))
                throw std::invalid_argument("Invalid native argument " + std::to_string(i + 1));
        auto result = entry.handler(args);
        if (!matches(entry.result, result))
            throw std::runtime_error("Invalid native return value");
        return result;
    }

  private:
    std::map<Id, Entry> entries_;
};

inline void register_core(Registry &registry) {
    registry.add({1, "runtime_name", [](Args) -> Value { return std::string("VIMP"); }, {}, Type::Text});
}
inline void register_math(Registry &registry) {
    registry.add({2, "length_2d", [](Args args) -> Value {
        return std::hypot(std::get<double>(args[0]), std::get<double>(args[1]));
    }, {Type::Number, Type::Number}, Type::Number});
}

inline Registry catalog() {
    Registry registry;
    register_core(registry);
    register_math(registry);
    return registry;
}

} // namespace vimp::natives
// ROCLIC
