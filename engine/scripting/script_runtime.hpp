// ROCLIC
#pragma once
#include "adapters/interface/game_adapter.hpp"
#include "engine/scripting/runtime_contract.hpp"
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

// ROCLIC
class ScriptRuntime : public IResourceRuntime {
  public:
    using LineProbe = std::function<void(lua_State *, lua_Debug *)>;
    void set_line_probe(LineProbe probe) { probe_ = std::move(probe); }
    explicit ScriptRuntime(IGameAdapter &world, LogSink log = {}, EventSink send = {});
    explicit ScriptRuntime(IGameAdapter *world, LogSink log = {}, EventSink send = {},
                           NetworkSink sendNetwork = {}, StorageSink storage = {},
                           RequestSink requests = {}, TransactionSink transactions = {});
    ~ScriptRuntime() override;
    ScriptRuntime(const ScriptRuntime &) = delete;
    ScriptRuntime &operator=(const ScriptRuntime &) = delete;
    void start(std::string_view source, ResourceSettings settings = {},
               std::string_view sharedSource = {}, ResourceFiles assets = {},
               ScriptPermissions permissions = {}, std::string uiOwner = {},
               ResourceBudget budget = {}) override;
    void tick(double elapsedSeconds, PlayerRoster roster = {}) override;
    bool enqueue_event(ScriptEvent event) override;
    void discard_sender(std::string_view name) override;
    UiReply ui_request(std::string_view topic, const ResourceSetting &value) override;
    void begin_event_batch() override;
    void stop() noexcept override;
    bool active() const noexcept override;
    ScriptHeapUsage heap_usage() const noexcept override;

  private:
    struct Context;
    IGameAdapter *world_;
    LineProbe probe_;
    LogSink log_;
    RequestSink send_;
    NetworkSink sendNetwork_;
    StorageSink storage_;
    TransactionSink transactions_;
    std::unique_ptr<Context> context_;
    std::size_t stoppedPeakBytes_ = 0;
};

void validate_script_source(std::string_view source, std::string_view label);
std::string read_script_source(const std::filesystem::path &path);
} // namespace vimp
// ROCLIC
