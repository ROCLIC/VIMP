// ROCLIC
#pragma once
#include "adapters/interface/game_adapter.hpp"
#include "engine/core/player_roster.hpp"
#include "engine/core/resource_settings.hpp"
#include "engine/core/resource_files.hpp"
#include "engine/core/resource_storage.hpp"
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

struct lua_State;
struct lua_Debug;

namespace vimp {
inline constexpr std::size_t max_script_bytes = 64 * 1024;

struct ScriptPermissions {
    bool world = true;
    bool storage = true;
    bool network = true;
    bool files = true;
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
class ScriptRuntime {
  public:
    using LineProbe = std::function<void(lua_State *, lua_Debug *)>;
    void set_line_probe(LineProbe probe) { probe_ = std::move(probe); }
    using LogSink = std::function<void(std::string_view)>;
    using EventSink = std::function<bool(ScriptEventKind, std::string_view, std::string_view,
                                         std::optional<ResourceSetting>)>;
    using RequestSink = std::function<bool(ScriptEventKind, std::string_view, std::string_view,
                                         std::optional<ResourceSetting>, std::uint64_t)>;
    using NetworkSink = std::function<bool(std::uint64_t, std::string_view, ResourceSetting)>;
    using StorageSink = std::function<std::optional<std::uint64_t>(
        StorageOperation, std::string_view, std::optional<ResourceSetting>)>;
    explicit ScriptRuntime(IGameAdapter &world, LogSink log = {}, EventSink send = {});
    explicit ScriptRuntime(IGameAdapter *world, LogSink log = {}, EventSink send = {},
                           NetworkSink sendNetwork = {}, StorageSink storage = {},
                           RequestSink requests = {});
    ~ScriptRuntime();
    ScriptRuntime(const ScriptRuntime &) = delete;
    ScriptRuntime &operator=(const ScriptRuntime &) = delete;
    void start(std::string_view source, ResourceSettings settings = {},
               std::string_view sharedSource = {}, ResourceFiles assets = {},
               ScriptPermissions permissions = {}, std::string uiOwner = {},
               ResourceBudget budget = {});
    void tick(double elapsedSeconds, PlayerRoster roster = {});
    bool enqueue_event(ScriptEvent event);
    void discard_sender(std::string_view name);
    UiReply ui_request(std::string_view topic, const ResourceSetting &value);
    void begin_event_batch();
    void stop() noexcept;
    bool active() const noexcept;
    ScriptHeapUsage heap_usage() const noexcept;

  private:
    struct Context;
    IGameAdapter *world_;
    LineProbe probe_;
    LogSink log_;
    RequestSink send_;
    NetworkSink sendNetwork_;
    StorageSink storage_;
    std::unique_ptr<Context> context_;
    std::size_t stoppedPeakBytes_ = 0;
};

void validate_script_source(std::string_view source, std::string_view label);
std::string read_script_source(const std::filesystem::path &path);
} // namespace vimp
// ROCLIC
