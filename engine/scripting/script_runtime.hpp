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

// ROCLIC
class ScriptRuntime {
  public:
    using LogSink = std::function<void(std::string_view)>;
    explicit ScriptRuntime(IGameAdapter &world, LogSink log = {});
    ~ScriptRuntime();
    ScriptRuntime(const ScriptRuntime &) = delete;
    ScriptRuntime &operator=(const ScriptRuntime &) = delete;
    void start(std::string_view source, ResourceSettings settings = {});
    void tick(double elapsedSeconds, PlayerRoster roster = {});
    void stop() noexcept;
    bool active() const noexcept;

  private:
    struct Context;
    IGameAdapter &world_;
    LogSink log_;
    std::unique_ptr<Context> context_;
};

std::string read_script_source(const std::filesystem::path &path);
} // namespace vimp
// ROCLIC
