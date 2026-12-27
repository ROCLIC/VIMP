// ROCLIC
#pragma once
#include "engine/core/player_roster.hpp"
#include "engine/core/resource_settings.hpp"
#include "engine/core/resource_files.hpp"
#include "engine/core/resource_storage.hpp"
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace vimp {
struct ScriptPermissions {
    bool world = true;
    bool storage = true;
    bool network = true;
    bool files = true;
    bool accounts = false;
};

struct UiReply {
    std::string error;
    std::optional<ResourceSetting> result;
    std::vector<std::pair<std::string, ResourceSetting>> messages;
};

struct ScriptHeapUsage {
    std::size_t bytes = 0;
    std::size_t peakBytes = 0;
};

enum class ScriptEventKind { Local, Network, Command, ExportCall, ExportResult, StorageResult };

struct ScriptEvent {
    std::string sender;
    std::string name;
    std::optional<ResourceSetting> value;
    ScriptEventKind kind = ScriptEventKind::Local;
    std::uint64_t peer = 0;
    std::uint64_t request = 0;
    StorageFault storageFault = StorageFault::None;
};

// ROCLIC
// One instance per active resource generation. Owned by the application thread.
class IResourceRuntime {
  public:
    virtual ~IResourceRuntime() = default;
    using LogSink = std::function<void(std::string_view)>;
    using EventSink = std::function<bool(ScriptEventKind, std::string_view, std::string_view,
                                         std::optional<ResourceSetting>)>;
    using RequestSink = std::function<bool(ScriptEventKind, std::string_view, std::string_view,
                                         std::optional<ResourceSetting>, std::uint64_t)>;
    using NetworkSink = std::function<bool(std::uint64_t, std::string_view, ResourceSetting)>;
    using TransactionSink = std::function<std::optional<std::uint64_t>(std::span<const StorageChange>)>;
    using StorageSink = std::function<std::optional<std::uint64_t>(
        StorageOperation, std::string_view, std::optional<ResourceSetting>)>;

    virtual void start(std::string_view source, ResourceSettings settings = {},
                       std::string_view sharedSource = {}, ResourceFiles assets = {},
                       ScriptPermissions permissions = {}, std::string uiOwner = {},
                       ResourceBudget budget = {}) = 0;
    virtual void tick(double elapsedSeconds, PlayerRoster roster = {}) = 0;
    virtual bool enqueue_event(ScriptEvent event) = 0;
    virtual void discard_sender(std::string_view name) = 0;
    virtual UiReply ui_request(std::string_view topic, const ResourceSetting &value) = 0;
    virtual void begin_event_batch() = 0;
    virtual void stop() noexcept = 0;
    virtual bool active() const noexcept = 0;
    virtual ScriptHeapUsage heap_usage() const noexcept = 0;
};
} // namespace vimp
// ROCLIC
