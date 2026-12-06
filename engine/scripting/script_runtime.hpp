// ROCLIC
#pragma once
#include "adapters/interface/game_adapter.hpp"
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>

namespace vimp {
inline constexpr std::size_t max_script_bytes = 64 * 1024;

// ROCLIC
class ScriptRuntime {
  public:
    explicit ScriptRuntime(IGameAdapter &world);
    ~ScriptRuntime();
    ScriptRuntime(const ScriptRuntime &) = delete;
    ScriptRuntime &operator=(const ScriptRuntime &) = delete;
    void start(std::string_view source);
    void tick(double elapsedSeconds);
    void stop() noexcept;
    bool active() const noexcept;

  private:
    struct Context;
    IGameAdapter &world_;
    std::unique_ptr<Context> context_;
};

std::string read_script_source(const std::filesystem::path &path);
} // namespace vimp
// ROCLIC
