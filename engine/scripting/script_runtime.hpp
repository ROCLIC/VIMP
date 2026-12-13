// ROCLIC
#pragma once
#include "adapters/interface/game_adapter.hpp"
#include "engine/core/player_roster.hpp"
#include "engine/core/resource_settings.hpp"
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <string_view>

namespace vimp {
inline constexpr std::size_t max_script_bytes = 64 * 1024;

struct ScriptEvent {
    std::string sender;
    std::string name;
    ResourceSetting value;
};

// ROCLIC
class ScriptRuntime {
  public:
    using LogSink = std::function<void(std::string_view)>;
    using EventSink = std::function<bool(std::string_view, std::string_view, ResourceSetting)>;
    explicit ScriptRuntime(IGameAdapter &world, LogSink log = {}, EventSink send = {});
    ~ScriptRuntime();
    ScriptRuntime(const ScriptRuntime &) = delete;
    ScriptRuntime &operator=(const ScriptRuntime &) = delete;
    void start(std::string_view source, ResourceSettings settings = {});
    void tick(double elapsedSeconds, PlayerRoster roster = {});
    bool enqueue_event(ScriptEvent event);
    void begin_event_batch();
    void stop() noexcept;
    bool active() const noexcept;

  private:
    struct Context;
    IGameAdapter &world_;
    LogSink log_;
    EventSink send_;
    std::unique_ptr<Context> context_;
};

std::string read_script_source(const std::filesystem::path &path);
} // namespace vimp
// ROCLIC
