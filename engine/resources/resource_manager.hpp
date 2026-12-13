// ROCLIC
#pragma once
#include "engine/core/resource_names.hpp"
#include "engine/scripting/script_runtime.hpp"
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace vimp {
struct ResourceFailure {
    std::string name;
    std::string reason;
};

// ROCLIC
class ResourceManager {
  public:
    explicit ResourceManager(IGameAdapter &world) : world_(world) {}
    ~ResourceManager() { stop(); }
    ResourceManager(const ResourceManager &) = delete;
    ResourceManager &operator=(const ResourceManager &) = delete;
    void start(const std::filesystem::path &root);
    void start(const std::filesystem::path &root, std::span<const std::string> selected);
    std::vector<ResourceFailure> tick(double elapsedSeconds);
    void stop() noexcept;
    std::vector<std::string> active_resources() const;

  private:
    struct Resource {
        std::string name;
        std::vector<std::size_t> dependencies;
        std::unique_ptr<ScriptRuntime> runtime;
        double pendingTime = 0.0;
    };
    IGameAdapter &world_;
    std::vector<Resource> resources_;
    std::size_t nextResource_ = 0;
};
} // namespace vimp
// ROCLIC
