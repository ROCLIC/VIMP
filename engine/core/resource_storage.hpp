// ROCLIC
#pragma once
#include "engine/core/resource_settings.hpp"
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace vimp {
enum class StorageOperation { Get, Put, Erase };

enum class StorageFault { None, Busy, Quota, Unavailable, InvalidData, Schema, Io, Query, Uncertain };

constexpr std::string_view storage_diagnostic(StorageFault fault) {
    switch (fault) {
    case StorageFault::None: return {};
    case StorageFault::Busy: return "busy";
    case StorageFault::Quota: return "quota";
    case StorageFault::Unavailable: return "unavailable";
    case StorageFault::InvalidData: return "invalid_data";
    case StorageFault::Schema: return "schema";
    case StorageFault::Io: return "io";
    case StorageFault::Query: return "query";
    case StorageFault::Uncertain: return "uncertain";
    }
    return "unknown";
}

// ROCLIC
struct StorageResult {
    std::uint64_t id;
    std::uint64_t generation;
    std::string resource;
    std::string status;
    std::optional<ResourceSetting> value;
    StorageFault fault = StorageFault::None;
};

struct StorageCondition {
    // A disengaged expected value requires the key to be absent.
    std::optional<ResourceSetting> expected;
    bool verifyOnly = false;
};

struct StorageChange {
    std::string key;
    // A missing value requires an existing key to erase.
    std::optional<ResourceSetting> value;
    std::optional<StorageCondition> condition{};
};

class ResourceStorage {
  public:
    virtual ~ResourceStorage() = default;
    virtual std::optional<std::uint64_t> submit(std::uint64_t generation, std::string_view resource,
                                                StorageOperation operation, std::string_view key,
                                                std::optional<ResourceSetting> value) = 0;
    // Providers without transactions must refuse the whole batch.
    virtual std::optional<std::uint64_t> submit_transaction(std::uint64_t, std::string_view,
                                                             std::span<const StorageChange>) {
        return std::nullopt;
    }
    virtual void deliver(const std::function<bool(const StorageResult &)> &consumer) = 0;
};
} // namespace vimp
// ROCLIC
