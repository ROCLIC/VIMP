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

struct Version {
    std::uint16_t major = 1;
    std::uint16_t minor = 0;
};

enum class Permission { Public, World };

enum class Side { Both, Client, Server };
enum class Origin { Core, Adapter };
struct Access {
    bool world = false;
    Side side = Side::Server;
};

struct Entry {
    Id id;
    std::string name;
  private:
    Handler handler;
    friend class Registry;
  public:
    Entry(Id number, std::string key, Handler function, std::vector<Type> inputs = {},
          Type output = Type::Flag, Version revision = {}, std::string note = "initial")
        : id(number), name(std::move(key)), handler(std::move(function)),
          arguments(std::move(inputs)), result(output), version(revision), change(std::move(note)) {}
    std::vector<Type> arguments{};
    // The major version changes for incompatible signatures.
    Type result = Type::Flag;
    Version version{};
    std::string change = "initial";
    Permission permission = Permission::Public;
    Side side = Side::Both;
    Origin origin = Origin::Core;
};

// ROCLIC
struct Failure {
    Id id;
    std::string_view reason;
};
using Result = std::variant<Value, Failure>;

class DispatchError : public std::runtime_error {
  public:
    explicit DispatchError(std::string_view code) : std::runtime_error(std::string(code)), reason(code) {}
    std::string_view reason;
};

class Registry {
  public:
    void add(Entry entry) {
        if (!entry.version.major || !valid_resource_name(entry.change) ||
            entry.arguments.size() > 8 || !entry.id || !valid_resource_name(entry.name) || !entry.handler ||
            entries_.size() >= 256 || entries_.contains(entry.id) ||
            std::ranges::any_of(entries_, [&](const auto &pair) {
                return pair.second.name == entry.name;
            }))
            throw std::invalid_argument("Invalid or duplicate native");
        if (entry.origin != Origin::Core &&
            (entry.origin != Origin::Adapter || entry.permission != Permission::World ||
             entry.side != Side::Server))
            throw std::invalid_argument("Unverified native origin or adapter contract");
        type_name(entry.result);
        for (auto type : entry.arguments)
            type_name(type);
        entries_.emplace(entry.id, std::move(entry));
    }

    const auto &entries() const noexcept { return entries_; }

    Result call(Id id, Args args, Access access = {}, Version version = {}) const noexcept {
        if (!entries_.contains(id))
            return Failure{id, "unknown_native"};
        try {
            return invoke(id, args, access, version);
        } catch (const DispatchError &error) {
            return Failure{id, error.reason};
        } catch (const std::invalid_argument &) {
            return Failure{id, "invalid_arguments"};
        } catch (...) {
            return Failure{id, "dispatch_failed"};
        }
    }

    Value invoke(Id id, Args args, Access access = {}, Version version = {}) const {
        const auto &entry = entries_.at(id);
        if (version.major != entry.version.major || version.minor > entry.version.minor)
            throw DispatchError("incompatible_version");
        if ((access.side != Side::Server && access.side != Side::Client) ||
            (entry.side != Side::Both && entry.side != access.side))
            throw DispatchError("wrong_context");
        if (entry.permission != Permission::Public &&
            (entry.permission != Permission::World || !access.world || access.side != Side::Server))
            throw DispatchError("permission_denied");
        if (args.size() != entry.arguments.size())
            throw std::invalid_argument("Native argument count mismatch");
        for (std::size_t i = 0; i < args.size(); ++i)
            if (!matches(entry.arguments[i], args[i]))
                throw std::invalid_argument("Invalid native argument " + std::to_string(i + 1));
        Value result;
        try {
            result = entry.handler(args);
        } catch (...) {
            throw DispatchError("handler_failed");
        }
        if (!matches(entry.result, result))
            throw DispatchError("invalid_result");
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
    }, {Type::Number, Type::Number}, Type::Number, {1, 1}, "finite_result"});
}

inline Registry catalog(std::function<bool(double)> owned = {}) {
    Registry registry;
    register_core(registry);
    register_math(registry);
    Entry exists{3, "owned_exists", [owned = std::move(owned)](Args args) -> Value {
        if (!owned)
            throw std::runtime_error("Adapter unavailable");
        return owned(std::get<double>(args[0]));
    }, {Type::Number}};
    exists.permission = Permission::World;
    exists.side = Side::Server;
    exists.origin = Origin::Adapter;
    registry.add(std::move(exists));
    return registry;
}

} // namespace vimp::natives
// ROCLIC
