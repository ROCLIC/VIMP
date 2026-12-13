// ROCLIC
#pragma once
#include "engine/core/resource_settings.hpp"
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace vimp {
enum class StorageOperation { Get, Put, Erase };

// ROCLIC
struct StorageResult {
    std::uint64_t id;
    std::uint64_t generation;
    std::string resource;
    std::string status;
    std::optional<ResourceSetting> value;
};

class ResourceStorage {
  public:
    virtual ~ResourceStorage() = default;
    virtual std::optional<std::uint64_t> submit(std::uint64_t generation, std::string_view resource,
                                                StorageOperation operation, std::string_view key,
                                                std::optional<ResourceSetting> value) = 0;
    virtual void deliver(const std::function<bool(const StorageResult &)> &consumer) = 0;
};
} // namespace vimp
// ROCLIC
