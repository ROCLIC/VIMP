// ROCLIC
#include "engine/resources/resource_database.hpp"
#include "engine/resources/sqlite_schema.hpp"
#include "engine/core/resource_event.hpp"
#include <limits>
#include <memory>
#include <vector>
#include <stdexcept>
#include <sqlite3.h>

namespace vimp {
namespace {
constexpr unsigned max_pending_per_resource = 8;
constexpr std::size_t max_resources_with_pending = 8;
constexpr int sqlite_timeout_ms = 50;
using Connection = std::unique_ptr<sqlite3, decltype(&sqlite3_close)>;
using Statement = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

Connection open_database(const std::u8string &path) {
    sqlite3 *raw = nullptr;
    const auto result = sqlite3_open_v2(reinterpret_cast<const char *>(path.c_str()), &raw,
                                        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE |
                                            SQLITE_OPEN_NOMUTEX | SQLITE_OPEN_EXRESCODE,
                                        nullptr);
    Connection db(raw, sqlite3_close);
    if (result != SQLITE_OK || sqlite3_busy_timeout(db.get(), sqlite_timeout_ms) != SQLITE_OK)
        db.reset();
    else if (!storage::ensure_schema(db.get())) {
        const auto code = sqlite3_errcode(db.get()) & 255;
        if (code == SQLITE_BUSY || code == SQLITE_LOCKED || code == SQLITE_IOERR)
            db.reset();
        else
            throw StorageSchemaError();
    }
    return db;
}

bool bind_text(sqlite3_stmt *statement, int position, const std::string &value) {
    return sqlite3_bind_text(statement, position, value.data(), static_cast<int>(value.size()),
                             SQLITE_TRANSIENT) == SQLITE_OK;
}

bool bind_value(sqlite3_stmt *statement, const ResourceSetting &value) {
    if (const auto *flag = std::get_if<bool>(&value))
        return sqlite3_bind_int(statement, 3, *flag ? 1 : 0) == SQLITE_OK;
    if (const auto *number = std::get_if<double>(&value))
        return sqlite3_bind_double(statement, 3, *number) == SQLITE_OK;
    const auto &text = std::get<std::string>(value);
    return sqlite3_bind_blob(statement, 3, text.data(), static_cast<int>(text.size()),
                             SQLITE_TRANSIENT) == SQLITE_OK;
}

std::optional<ResourceSetting> read_value(sqlite3_stmt *statement) {
    switch (sqlite3_column_type(statement, 0)) {
    case SQLITE_INTEGER: {
        const auto flag = sqlite3_column_int64(statement, 0);
        if (flag == 0 || flag == 1)
            return flag == 1;
        break;
    }
    case SQLITE_FLOAT: {
        const auto number = sqlite3_column_double(statement, 0);
        if (std::isfinite(number))
            return number;
        break;
    }
    case SQLITE_BLOB: {
        const auto size = static_cast<std::size_t>(sqlite3_column_bytes(statement, 0));
        if (size == 0)
            return std::string{};
        if (size <= max_resource_event_text_bytes) {
            const auto *data = static_cast<const char *>(sqlite3_column_blob(statement, 0));
            if (data)
                return std::string(data, size);
        }
        break;
    }
    default:
        break;
    }
    return std::nullopt;
}

void execute_sqlite(sqlite3 *db, std::map<StorageOperation, Statement> &cache,
                    StorageOperation operation, const std::string &key,
             const std::optional<ResourceSetting> &value, StorageResult &result) {
    if (!db) {
        result.fault = StorageFault::Unavailable;
        return;
    }
    const char *sql = nullptr;
    switch (operation) {
    case StorageOperation::Get:
        sql = "SELECT value FROM resource_values WHERE resource=?1 AND key=?2";
        break;
    case StorageOperation::Put:
        sql = "INSERT INTO resource_values(resource,key,value) "
              "SELECT ?1,?2,?3 WHERE EXISTS(SELECT 1 FROM resource_values WHERE resource=?1 AND "
              "key=?2)"
              " OR (SELECT count(*) FROM resource_values WHERE resource=?1)<128 "
              "ON CONFLICT(resource,key) DO UPDATE SET value=excluded.value";
        break;
    case StorageOperation::Erase:
        sql = "DELETE FROM resource_values WHERE resource=?1 AND key=?2";
        break;
    }
    auto entry = cache.find(operation);
    if (entry == cache.end()) {
        sqlite3_stmt *raw = nullptr;
        const auto prepared = sqlite3_prepare_v3(db, sql, -1, SQLITE_PREPARE_PERSISTENT, &raw, nullptr);
        Statement compiled(raw, sqlite3_finalize);
        if (prepared != SQLITE_OK)
            return;
        entry = cache.emplace(operation, std::move(compiled)).first;
    }
    const auto &statement = entry->second;
    struct Reset {
        sqlite3_stmt *stmt;
        ~Reset() {
            sqlite3_reset(stmt);
            sqlite3_clear_bindings(stmt);
        }
    } reset{statement.get()};
    if (!bind_text(statement.get(), 1, result.resource) ||
        !bind_text(statement.get(), 2, key) ||
        (operation == StorageOperation::Put && !bind_value(statement.get(), *value)))
        return;
    const auto step = sqlite3_step(statement.get());
    if (operation == StorageOperation::Get) {
        if (step == SQLITE_DONE) {
            result.status = "missing";
        } else if (step == SQLITE_ROW) {
            result.value = read_value(statement.get());
            if (result.value)
                result.status = "ok";
            else
                result.fault = StorageFault::InvalidData;
        }
    } else if (step == SQLITE_DONE) {
        const auto changed = sqlite3_changes(db);
        if (operation == StorageOperation::Put)
            result.status = changed ? "stored" : "quota";
        else
            result.status = changed ? "removed" : "missing";
    }
}
struct ConnectionPool {
    StorageFactory open;
    unsigned capacity;
    unsigned active = 0;
    std::mutex mutex;
    std::vector<std::unique_ptr<StorageAdapter>> idle;

    ConnectionPool(StorageFactory factory, unsigned limit)
        : open(std::move(factory)), capacity(limit) {
        if (!open || limit == 0 || limit > 32)
            throw std::invalid_argument("Expected a storage factory and 1..32 connections");
        idle.reserve(limit);
    }
};

class PooledAdapter final : public StorageAdapter {
    std::shared_ptr<ConnectionPool> pool_;

  public:
    explicit PooledAdapter(std::shared_ptr<ConnectionPool> pool) : pool_(std::move(pool)) {}
    void execute(StorageOperation op, const std::string &key,
                 const std::optional<ResourceSetting> &value, StorageResult &result) override {
        with_connection(result, [&](StorageAdapter &db) { db.execute(op, key, value, result); });
    }
    void transact(std::span<const StorageChange> changes, StorageResult &result) override {
        with_connection(result, [&](StorageAdapter &db) { db.transact(changes, result); });
    }

  private:
    template <typename Work>
    void with_connection(StorageResult &result, Work work) {
        std::unique_ptr<StorageAdapter> connection;
        {
            std::lock_guard guard(pool_->mutex);
            if (pool_->active == pool_->capacity) {
                result.status = "busy";
                return;
            }
            ++pool_->active;
            if (!pool_->idle.empty()) {
                connection = std::move(pool_->idle.back());
                pool_->idle.pop_back();
            }
        }
        try {
            if (!connection)
                connection = pool_->open();
            if (!connection)
                throw std::runtime_error("Storage connection unavailable");
            try {
                work(*connection);
            } catch (const std::exception &) {
                if (result.fault == StorageFault::None)
                    result.fault = StorageFault::Query;
                throw;
            }
        } catch (...) {
            connection.reset();
            std::lock_guard guard(pool_->mutex);
            --pool_->active;
            throw;
        }
        if (result.status == "error")
            connection.reset();
        std::lock_guard guard(pool_->mutex);
        if (connection)
            pool_->idle.push_back(std::move(connection));
        --pool_->active;
    }
};


class SqliteAdapter final : public TransactionalAdapter {
  public:
    explicit SqliteAdapter(const std::u8string &path) : database_(open_database(path)) {}
    void execute(StorageOperation operation, const std::string &key,
                 const std::optional<ResourceSetting> &value, StorageResult &result) override {
        if (!database_) {
            result.fault = StorageFault::Unavailable;
            return;
        }
        const auto identity = std::pair{result.resource, key};
        const auto stamp = operation == StorageOperation::Get && !transactionActive_ ? revision(result.resource) : 0;
        if (stamp > 0) {
            const auto found = cache_.find(identity);
            if (found != cache_.end() && found->second.revision == stamp) {
                result.status = "ok";
                result.value = found->second.value;
                ++cacheHits_;
                return;
            }
        }
        cache_.erase(identity);
        execute_sqlite(database_.get(), statements_, operation, key, value, result);
        if (result.status == "error" && result.fault == StorageFault::None) {
            switch (sqlite3_extended_errcode(database_.get()) & 255) {
            case SQLITE_LOCKED:
            case SQLITE_BUSY: result.fault = StorageFault::Busy; break;
            case SQLITE_NOTADB:
            case SQLITE_CORRUPT: result.fault = StorageFault::InvalidData; break;
            case SQLITE_IOERR:
            case SQLITE_FULL:
            case SQLITE_READONLY: result.fault = StorageFault::Io; break;
            default: result.fault = StorageFault::Query; break;
            }
        }
        preparedCount_ = statements_.size() + (revisionQuery_ ? 1u : 0u);
        if (stamp > 0 && result.status == "ok" && result.value) {
            if (cache_.size() == 128)
                cache_.erase(cache_.begin());
            cache_.emplace(identity, CachedValue{stamp, *result.value});
        }
    }

  private:
    void command(const char *sql) {
        if (!database_ || sqlite3_exec(database_.get(), sql, nullptr, nullptr, nullptr) != SQLITE_OK)
            throw std::runtime_error("SQLite transaction failed");
    }
    void begin() override { command("BEGIN IMMEDIATE"); }
    void finish(bool commit) override { command(commit ? "COMMIT" : "ROLLBACK"); }
    sqlite3_int64 revision(const std::string &resource) {
        if (!revisionQuery_) {
            sqlite3_stmt *raw = nullptr;
            if (sqlite3_prepare_v2(database_.get(),
                    "SELECT revision FROM vimp_resource_revisions WHERE resource=?1",
                    -1, &raw, nullptr) != SQLITE_OK)
                return 0;
            revisionQuery_.reset(raw);
        }
        auto *query = revisionQuery_.get();
        const auto stamp = bind_text(query, 1, resource) && sqlite3_step(query) == SQLITE_ROW
            ? sqlite3_column_int64(query, 0) : 0;
        sqlite3_reset(query);
        sqlite3_clear_bindings(query);
        return stamp;
    }
    struct CachedValue {
        sqlite3_int64 revision;
        ResourceSetting value;
    };
    std::map<std::pair<std::string, std::string>, CachedValue> cache_;
    Connection database_;
    Statement revisionQuery_{nullptr, sqlite3_finalize};
    std::map<StorageOperation, Statement> statements_;
};
} // namespace

// ROCLIC
void TransactionalAdapter::transact(std::span<const StorageChange> changes, StorageResult &result) {
    if (transactionActive_ || changes.empty() || changes.size() > 32)
        throw std::invalid_argument("Invalid transaction");
    begin();
    transactionActive_ = true;
    try {
        // Inspect the entire read set under the writer lock before any mutation.
        for (const auto &change : changes) {
            if (!change.condition)
                continue;
            StorageResult observed{result.id, result.generation, result.resource, "error", {}};
            execute(StorageOperation::Get, change.key, {}, observed);
            const bool readable = observed.status == "missing" ||
                                  (observed.status == "ok" && observed.value.has_value());
            if (!readable || observed.value != change.condition->expected) {
                transactionActive_ = false;
                finish(false);
                result.status = readable ? "conflict" : "error";
                result.fault = observed.fault;
                return;
            }
        }
        for (const auto &change : changes) {
            if (change.condition && change.condition->verifyOnly)
                continue;
            result.status = "error";
            execute(change.value ? StorageOperation::Put : StorageOperation::Erase,
                    change.key, change.value, result);
            if (result.status != (change.value ? "stored" : "removed")) {
                transactionActive_ = false;
                finish(false);
                return;
            }
        }
        transactionActive_ = false;
        finish(true);
        result.status = "committed";
    } catch (...) {
        if (transactionActive_) {
            transactionActive_ = false;
            finish(false);
        }
        throw;
    }
}

StorageFactory pooled_storage(StorageFactory factory, unsigned capacity) {
    auto pool = std::make_shared<ConnectionPool>(std::move(factory), capacity);
    return [pool] { return std::make_unique<PooledAdapter>(pool); };
}

StorageFactory sqlite_storage(const std::filesystem::path &path) {
    return [file = std::filesystem::absolute(path).u8string()] {
        return std::make_unique<SqliteAdapter>(file);
    };
}

ResourceDatabase::ResourceDatabase(const std::filesystem::path &path)
    : ResourceDatabase(sqlite_storage(path)) {}

ResourceDatabase::ResourceDatabase(StorageFactory factory)
    : worker_([this, factory = pooled_storage(std::move(factory), 1)](std::stop_token token) mutable {
          run(token, std::move(factory));
      }) {}

ResourceDatabase::~ResourceDatabase() {
    {
        std::lock_guard lock(mutex_);
        worker_.request_stop();
    }
    ready_.notify_all();
}

std::optional<std::uint64_t> ResourceDatabase::submit(std::uint64_t generation,
                                                      std::string_view resource,
                                                      StorageOperation operation,
                                                      std::string_view key,
                                                      std::optional<ResourceSetting> value) {
    if (!valid_resource_name(resource) || !valid_resource_name(key) ||
        (operation != StorageOperation::Get && operation != StorageOperation::Put &&
         operation != StorageOperation::Erase) ||
        (operation == StorageOperation::Put && (!value || !valid_resource_event_value(*value))))
        return std::nullopt;
    return enqueue({0, generation, std::string(resource), std::string(key), operation, std::move(value), {}});
}

std::optional<std::uint64_t> ResourceDatabase::submit_transaction(
    std::uint64_t generation, std::string_view resource, std::span<const StorageChange> changes) {
    if (!valid_resource_name(resource) || changes.empty() || changes.size() > 32)
        return {};
    for (const auto &change : changes)
        if (!valid_resource_name(change.key) ||
            (change.value && !valid_resource_event_value(*change.value)) ||
            (change.condition && change.condition->expected &&
             !valid_resource_event_value(*change.condition->expected)) ||
            (change.condition && change.condition->verifyOnly && change.value))
            return {};
    return enqueue({0, generation, std::string(resource), {}, StorageOperation::Put, {},
                    {changes.begin(), changes.end()}});
}

std::optional<std::uint64_t> ResourceDatabase::enqueue(Request request) {
    std::lock_guard lock(mutex_);
    const auto &resource = request.resource;
    auto existing = pendingByResource_.find(resource);
    if ((existing == pendingByResource_.end() &&
         pendingByResource_.size() >= max_resources_with_pending) ||
        (existing != pendingByResource_.end() && existing->second >= max_pending_per_resource) ||
        nextId_ == std::numeric_limits<std::uint64_t>::max())
        return std::nullopt;
    auto [entry, inserted] = pendingByResource_.try_emplace(std::string(resource), 0U);
    const auto id = nextId_;
    try {
        request.id = id;
        requests_.push_back(std::move(request));
    } catch (...) {
        if (inserted)
            pendingByResource_.erase(entry);
        throw;
    }
    ++entry->second;
    ++nextId_;
    ready_.notify_one();
    return id;
}

void ResourceDatabase::deliver(const std::function<bool(const StorageResult &)> &consumer) {
    std::list<StorageResult> batch;
    {
        std::lock_guard lock(mutex_);
        if (deliveryActive_ || completed_.empty())
            return;
        deliveryActive_ = true;
        batch.splice(batch.end(), completed_);
    }

    const auto restore = [&] {
        std::lock_guard lock(mutex_);
        // Undelivered results stay ahead of completions that arrived during the callback.
        completed_.splice(completed_.begin(), batch);
        deliveryActive_ = false;
    };
    try {
        for (auto result = batch.begin(); result != batch.end();) {
            if (!consumer(*result)) {
                ++result;
                continue;
            }
            {
                std::lock_guard lock(mutex_);
                const auto pending = pendingByResource_.find(result->resource);
                if (--pending->second == 0)
                    pendingByResource_.erase(pending);
            }
            result = batch.erase(result);
        }
    } catch (...) {
        restore();
        throw;
    }
    restore();
}

void ResourceDatabase::run(std::stop_token token, StorageFactory factory) {
    std::unique_ptr<StorageAdapter> adapter;
    while (true) {
        std::unique_lock lock(mutex_);
        ready_.wait(lock, [&] { return token.stop_requested() || !requests_.empty(); });
        if (requests_.empty())
            return;
        auto request = std::move(requests_.front());
        requests_.pop_front();
        lock.unlock();
        StorageResult result{
            request.id, request.generation, std::move(request.resource), "error", {}};
        try {
            if (!adapter)
                adapter = factory();
            if (adapter && !request.changes.empty())
                adapter->transact(request.changes, result);
            else if (adapter)
                adapter->execute(request.operation, request.key, request.value, result);
        } catch (const StorageSchemaError &) {
            adapter.reset();
            result.status = "error";
            result.fault = StorageFault::Schema;
            result.value.reset();
        } catch (const std::exception &) {
            if (result.fault == StorageFault::None)
                result.fault = StorageFault::Unavailable;
            else if (result.fault == StorageFault::Query && request.operation != StorageOperation::Get)
                result.fault = StorageFault::Uncertain;
            adapter.reset();
            result.status = "error";
            result.value.reset();
        }
        if (result.status == "busy")
            result.fault = StorageFault::Busy;
        else if (result.status == "quota")
            result.fault = StorageFault::Quota;
        else if (result.status == "error" && result.fault == StorageFault::None)
            result.fault = StorageFault::Query;
        lock.lock();
        completed_.push_back(std::move(result));
    }
}
} // namespace vimp
// ROCLIC
