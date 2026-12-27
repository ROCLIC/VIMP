// ROCLIC
#pragma once
#include "engine/core/resource_names.hpp"
#include "engine/scripting/script_runtime.hpp"
#include <filesystem>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace vimp {
// Inspect the selected graph without starting a VM or running resource code.
std::vector<std::string> resource_load_order(const std::filesystem::path &root,
                                             std::span<const std::string> selected,
                                             bool serverSide);

struct ResourcePackage {
    std::string version;
    ResourceFiles contents;
};
void validate_protected_resource(const std::filesystem::path &directory, bool serverSide);
ResourcePackage read_resource_package(const std::filesystem::path &directory);

struct ResourceInterface {
    std::string page;
    ResourceFiles files;
};
ResourceInterface read_resource_interface(const std::filesystem::path &directory);

struct ResourceManifest;

struct ResourceFailure {
    std::string name;
    std::string reason;
};

struct ResourceTickMetrics {
    std::uint64_t count = 0;
    std::uint64_t wallNanoseconds = 0;
    std::uint64_t threadCost = 0;
    std::uint64_t threadSamples = 0;
    std::uint64_t maxWallNanoseconds = 0;
};

struct ResourceMetrics {
    std::string name;
    bool active;
    ResourceTickMetrics ticks;
    ScriptHeapUsage heap;
    std::string version{};
    std::string failure{};
    std::vector<std::string> dependencies{};
};

// ROCLIC
class ResourceManager {
  public:
    using LogSink = std::function<void(std::string_view, std::string_view)>;
    using NetworkSender =
        std::function<bool(std::uint64_t, std::string_view, std::string_view, ResourceSetting)>;
    explicit ResourceManager(IGameAdapter &world, LogSink log = {}, ResourceProfiles profiles = {});
    explicit ResourceManager(IGameAdapter *world, LogSink log = {}, ResourceProfiles profiles = {});
    ~ResourceManager() { stop(); }
    ResourceManager(const ResourceManager &) = delete;
    ResourceManager &operator=(const ResourceManager &) = delete;
    void start(const std::filesystem::path &root);
    void start(const std::filesystem::path &root, std::span<const std::string> selected);
    void reload(const std::filesystem::path &root, std::span<const std::string> selected);
    std::vector<ResourceFailure> tick(double elapsedSeconds, PlayerRoster roster = {});
    void reload_resource(std::string_view name);
    void restart_resource(std::string_view name);
    bool stop_resource(std::string_view name);
    void stop() noexcept;
    std::vector<std::string> active_resources() const;
    void enable_tick_profiling() { profileTicks_ = true; }
    std::vector<ResourceMetrics> resource_metrics() const;
    void set_line_probe(std::string name, ScriptRuntime::LineProbe probe) {
        probeName_ = std::move(name);
        probe_ = std::move(probe);
    }
    void set_budget(std::string name, ResourceBudget budget);
    void set_permissions(std::string name, ScriptPermissions limit);
    void set_network_sender(NetworkSender sender) { networkSender_ = std::move(sender); }
    void set_storage(ResourceStorage &storage) { storage_ = &storage; }
    bool receive_network_event(std::uint64_t sender, std::string_view resource,
                               std::string_view topic, const ResourceSetting &value);
    bool suspend_interface(std::string_view owner, bool suspended);
    UiReply ui_request(std::string_view owner, std::string_view topic, const ResourceSetting &value);
    bool queue_command(std::string_view qualifiedName, std::string_view argument);

  private:
    struct Resource {
        std::string name;
        std::vector<std::size_t> dependencies;
        std::unique_ptr<IResourceRuntime> runtime;
        std::shared_ptr<const ResourceManifest> manifest{};
        std::uint64_t generation = 0;
        ScriptPermissions permissions{};
        std::string failure{};
        bool uiSuspended = false;
        double pendingTime = 0.0;
        ResourceTickMetrics ticks{};
        ScriptHeapUsage stoppedHeap{};
        ResourceBudget budget{};
        void stop() noexcept {
            runtime->stop();
            stoppedHeap = runtime->heap_usage();
            runtime.reset();
            pendingTime = 0.0;
        }
    };
    void activate(std::size_t index);
    std::uint64_t stageFirstGeneration_ = 0;
    IGameAdapter *world_;
    std::string probeName_;
    ScriptRuntime::LineProbe probe_;
    LogSink log_;
    std::map<std::string, ScriptPermissions, std::less<>> limits_;
    ResourceProfiles profiles_;
    ResourceBudgets budgets_;
    NetworkSender networkSender_;
    ResourceStorage *storage_ = nullptr;
    std::uint64_t generation_ = 0;
    std::vector<Resource> resources_;
    std::size_t nextResource_ = 0;
    bool stagingReload_ = false;
    bool profileTicks_ = false;
};
} // namespace vimp
// ROCLIC
