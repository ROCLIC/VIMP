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
#include <span>
#include <vector>
#include <stdexcept>
#include <thread>

namespace vimp {
class StorageSchemaError final : public std::runtime_error {
  public:
    StorageSchemaError() : std::runtime_error("Unsupported resource storage schema") {}
};

struct StorageChange {
    std::string key;
    // A missing value requires an existing key to erase.
    std::optional<ResourceSetting> value;
};

// One exclusive worker at a time. Never access adapters from Lua.
class StorageAdapter {
  public:
    std::size_t cache_hits() const noexcept { return cacheHits_; }
    std::size_t prepared_count() const noexcept { return preparedCount_; }
    virtual ~StorageAdapter() = default;
    virtual void transact(std::span<const StorageChange> changes, StorageResult &result) = 0;
    virtual void execute(StorageOperation operation, const std::string &key,
                         const std::optional<ResourceSetting> &value, StorageResult &result) = 0;

  protected:
    std::size_t cacheHits_ = 0;
    std::size_t preparedCount_ = 0;
};
class TransactionalAdapter : public StorageAdapter {
  public:
    void transact(std::span<const StorageChange> changes, StorageResult &result) final;

  protected:
    bool transactionActive_ = false;
    virtual void begin() = 0;
    virtual void finish(bool commit) = 0;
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
    std::optional<std::uint64_t> submit_transaction(std::uint64_t generation, std::string_view resource,
                                                    std::span<const StorageChange> changes);
    // Consumers may submit new work. An active delivery owns its batch until it returns.
    void deliver(const std::function<bool(const StorageResult &)> &consumer) override;

  private:
    // ROCLIC
    struct Request {
        std::uint64_t id, generation;
        std::string resource, key;
        StorageOperation operation;
        std::optional<ResourceSetting> value;
        std::vector<StorageChange> changes;
    };
    std::optional<std::uint64_t> enqueue(Request request);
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
