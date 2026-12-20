// ROCLIC
#pragma once
#include "engine/core/resource_storage.hpp"
#include <condition_variable>
#include <deque>
#include <filesystem>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <thread>

namespace vimp {
// One exclusive worker at a time. Never access adapters from Lua.
class StorageAdapter {
  public:
    virtual ~StorageAdapter() = default;
    virtual void execute(StorageOperation operation, const std::string &key,
                         const std::optional<ResourceSetting> &value, StorageResult &result) = 0;
};
using StorageFactory = std::function<std::unique_ptr<StorageAdapter>()>;
StorageFactory sqlite_storage(const std::filesystem::path &path);
StorageFactory pooled_storage(StorageFactory factory, unsigned capacity);

#ifdef VIMP_POSTGRES
StorageFactory postgres_storage();
#endif

#ifdef VIMP_MYSQL
StorageFactory mysql_storage();
StorageFactory mariadb_storage();
#endif

class ResourceDatabase final : public ResourceStorage {
  public:
    explicit ResourceDatabase(const std::filesystem::path &path);
    explicit ResourceDatabase(StorageFactory factory);
    ~ResourceDatabase() override;
    ResourceDatabase(const ResourceDatabase &) = delete;
    ResourceDatabase &operator=(const ResourceDatabase &) = delete;
    std::optional<std::uint64_t> submit(std::uint64_t generation, std::string_view resource,
                                        StorageOperation operation, std::string_view key,
                                        std::optional<ResourceSetting> value) override;
    // Consumers may submit new work. An active delivery owns its batch until it returns.
    void deliver(const std::function<bool(const StorageResult &)> &consumer) override;

  private:
    // ROCLIC
    struct Request {
        std::uint64_t id, generation;
        std::string resource, key;
        StorageOperation operation;
        std::optional<ResourceSetting> value;
    };
    void run(std::stop_token token, StorageFactory factory);
    std::mutex mutex_;
    std::condition_variable ready_;
    std::deque<Request> requests_;
    std::list<StorageResult> completed_;
    std::map<std::string, unsigned, std::less<>> pendingByResource_;
    std::uint64_t nextId_ = 1;
    bool deliveryActive_ = false;
    std::jthread worker_;
};
} // namespace vimp
// ROCLIC
