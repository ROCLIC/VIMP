// ROCLIC
#pragma once
#include "engine/core/resource_storage.hpp"
#include <condition_variable>
#include <deque>
#include <filesystem>
#include <functional>
#include <map>
#include <mutex>
#include <thread>

namespace vimp {
class ResourceDatabase final : public ResourceStorage {
  public:
    explicit ResourceDatabase(const std::filesystem::path &path);
    ~ResourceDatabase() override;
    ResourceDatabase(const ResourceDatabase &) = delete;
    ResourceDatabase &operator=(const ResourceDatabase &) = delete;
    std::optional<std::uint64_t> submit(std::uint64_t generation, std::string_view resource,
                                        StorageOperation operation, std::string_view key,
                                        std::optional<ResourceSetting> value) override;
    void deliver(const std::function<bool(const StorageResult &)> &consumer) override;

  private:
    // ROCLIC
    struct Request {
        std::uint64_t id, generation;
        std::string resource, key;
        StorageOperation operation;
        std::optional<ResourceSetting> value;
    };
    void run(std::stop_token token, std::u8string path);
    std::mutex mutex_;
    std::condition_variable ready_;
    std::deque<Request> requests_;
    std::deque<StorageResult> completed_;
    std::map<std::string, unsigned, std::less<>> pendingByResource_;
    std::uint64_t nextId_ = 1;
    std::jthread worker_;
};
} // namespace vimp
// ROCLIC
