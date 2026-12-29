// ROCLIC
#include "engine/resources/resource_database.hpp"
#include "engine/resources/storage_codec.hpp"
#include <array>
#include <algorithm>
#include <cstdlib>
#include <atomic>
#include "engine/resources/sqlite_schema.hpp"
#include <chrono>
#include <filesystem>
#include <functional>
#include <future>
#include <gtest/gtest.h>
#include <iostream>
#include <limits>
#include <random>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {
using namespace std::chrono_literals;
using vimp::ResourceDatabase;
using vimp::ResourceSetting;
using vimp::StorageOperation;
using vimp::StorageResult;

class ResourceDatabaseTest : public ::testing::Test {
  protected:
    void SetUp() override {
        const auto sequence = std::chrono::steady_clock::now().time_since_epoch().count();
        root_ = std::filesystem::temp_directory_path() /
                ("vimp-resource-storage-" + std::to_string(sequence));
        ownsRoot_ = std::filesystem::create_directory(root_);
        ASSERT_TRUE(ownsRoot_);
        path = root_ / "resources.sqlite";
    }

    void TearDown() override {
        if (!ownsRoot_)
            return;
        std::error_code error;
        for (const auto name : {"resources.sqlite", "resources.sqlite-journal", "resources.sqlite-wal",
                                "resources.sqlite-shm"})
            std::filesystem::remove(root_ / name, error);
        std::filesystem::remove(root_, error);
    }

    bool until(const std::function<bool()> &predicate) {
        const auto deadline = std::chrono::steady_clock::now() + 3s;
        do {
            if (predicate())
                return true;
            std::this_thread::sleep_for(2ms);
        } while (std::chrono::steady_clock::now() < deadline);
        return false;
    }

    void check_contract(const vimp::StorageFactory &factory) {
        using Op = StorageOperation;
        using Value = std::optional<ResourceSetting>;
        auto db = std::make_unique<ResourceDatabase>(factory);
        vimp::ResourceStorage *store = db.get();
        const auto check = [&](const char *resource, Op op, const std::string &key, Value input,
                               const char *status, Value expected = {}) {
            const auto id = store->submit(42, resource, op, key, input);
            ASSERT_TRUE(id);
            bool received = false;
            ASSERT_TRUE(until([&] {
                store->deliver([&](const StorageResult &result) {
                    EXPECT_FALSE(received);
                    EXPECT_EQ(result.generation, 42u);
                    EXPECT_EQ(result.resource, resource);
                    EXPECT_EQ(result.id, *id);
                    EXPECT_EQ(result.status, status);
                    if (result.status == "quota") {
                        EXPECT_EQ(result.fault, vimp::StorageFault::Quota);
                    }
                    EXPECT_EQ(result.value, expected);
                    received = true;
                    return true;
                });
                return received;
            }));
        };
        EXPECT_FALSE(store->submit(42, "../bad", Op::Get, "key", {}));
        EXPECT_FALSE(store->submit(42, "one", Op::Put, "key", {}));
        EXPECT_FALSE(store->submit(42, "one", Op::Put, "key", std::string(129, 'x')));
        EXPECT_FALSE(store->submit(42, "one", Op::Put, "key", std::numeric_limits<double>::infinity()));
        EXPECT_FALSE(store->submit(42, "one", static_cast<Op>(99), "key", {}));
        check("one", Op::Get, "key", {}, "missing");
        for (const ResourceSetting &value : std::vector<ResourceSetting>{
                 false, true, 0.0, -4.125, std::string{}, std::string{"a\0'b", 4}, std::string(128, 'x')}) {
            check("one", Op::Put, "key", value, "stored");
            check("one", Op::Get, "key", {}, "ok", value);
            check("two", Op::Get, "key", {}, "missing");
        }
        for (int n = 1; n < 128; ++n)
            check("one", Op::Put, "k" + std::to_string(n), true, "stored");
        check("one", Op::Put, "overflow", false, "quota");
        check("one", Op::Put, "key", 3.25, "stored");
        check("two", Op::Put, "key", false, "stored");
        db.reset();
        db = std::make_unique<ResourceDatabase>(factory);
        store = db.get();
        check("one", Op::Get, "key", {}, "ok", 3.25);
        check("one", Op::Erase, "key", {}, "removed");
        check("one", Op::Erase, "key", {}, "missing");
        check("two", Op::Get, "key", {}, "ok", false);
        const auto batch = [&](std::initializer_list<vimp::StorageChange> changes, const char *status) {
            const auto id = db->submit_transaction(43, "one", changes);
            ASSERT_TRUE(id);
            bool done = false;
            ASSERT_TRUE(until([&] {
                db->deliver([&](const StorageResult &result) {
                    EXPECT_EQ(result.id, *id);
                    EXPECT_EQ(result.resource, "one");
                    EXPECT_EQ(result.generation, 43u);
                    EXPECT_EQ(result.status, status);
                    done = true;
                    return true;
                });
                return done;
            }));
        };
        EXPECT_FALSE(db->submit_transaction(43, "one", {}));
        EXPECT_FALSE(db->submit_transaction(43, "one", std::vector<vimp::StorageChange>(33)));
        batch({{"k1", 75.0}, {"k2", 25.0}}, "committed");
        batch({{"k1", 0.0}, {"not-there", {}}}, "missing");
        check("one", Op::Get, "k1", {}, "ok", 75.0);
        batch({{"k2", 0.0}, {"extra", 9.0}, {"another", true}}, "quota");
        check("one", Op::Get, "k2", {}, "ok", 25.0);
        check("one", Op::Get, "extra", {}, "missing");
        using Guard = vimp::StorageCondition;
        batch({{"k1", 70.0, Guard{75.0}}, {"k2", 30.0, Guard{24.0}}}, "conflict");
        check("one", Op::Get, "k1", {}, "ok", 75.0);
        batch({{"k1", 70.0, Guard{75.0}}, {"k2", 30.0, Guard{25.0}},
               {"extra", {}, Guard{{}, true}}}, "committed");
        batch({{"k1", 70.0, Guard{75.0}}, {"k2", 30.0, Guard{25.0}}}, "conflict");
        batch({{"k1", 0.0, Guard{70.0}}, {"k2", {}, Guard{{}, true}}}, "conflict");
        check("one", Op::Get, "k1", {}, "ok", 70.0);
        check("one", Op::Get, "k2", {}, "ok", 30.0);
        check("one", Op::Put, "overflow", false, "stored");
        db.reset();
        auto adapter = factory();
        std::size_t prepared = 0;
        for (const ResourceSetting &value : std::vector<ResourceSetting>{
                 3.5, std::string{"x'\0y", 4}, true, std::string{}, false}) {
            StorageResult write{1, 1, "two", "error", {}};
            adapter->execute(Op::Put, "key", value, write);
            ASSERT_EQ(write.status, "stored");
            StorageResult read{2, 1, "two", "error", {}};
            adapter->execute(Op::Get, "key", {}, read);
            ASSERT_EQ(read.status, "ok");
            EXPECT_EQ(read.value, value);
            StorageResult missing{3, 1, "two", "error", {}};
            adapter->execute(Op::Get, "missing", {}, missing);
            ASSERT_EQ(missing.status, "missing");
            EXPECT_FALSE(missing.value);
            if (!prepared)
                prepared = adapter->prepared_count();
            EXPECT_GE(prepared, 2u);
            EXPECT_EQ(adapter->prepared_count(), prepared);
        }
    }

    void check_idle_disconnect(vimp::StorageFactory factory) {
        std::atomic<unsigned> opens{0};
        ResourceDatabase database([&] {
            ++opens;
            return factory();
        });
        using Op = StorageOperation;
        const auto initial = database.submit(50, "two", Op::Put, "key", false);
        ASSERT_TRUE(initial);
        std::vector<StorageResult> results;
        const auto collect = [&](std::size_t count) {
            return until([&] {
                database.deliver([&](const auto &row) {
                    results.push_back(row);
                    return true;
                });
                return results.size() == count;
            });
        };
        ASSERT_TRUE(collect(1));
        ASSERT_EQ(results[0].status, "stored");
        // The disposable server closes idle sessions after one second.
        std::this_thread::sleep_for(2200ms);
        const auto interrupted = database.submit(51, "two", Op::Put, "key", true);
        const auto read = database.submit(52, "two", Op::Get, "key", {});
        ASSERT_TRUE(interrupted && read);
        ASSERT_TRUE(collect(3));
        EXPECT_EQ(results[1].id, *interrupted);
        EXPECT_EQ(results[1].status, "error");
        EXPECT_EQ(results[2].id, *read);
        EXPECT_EQ(results[2].generation, 52u);
        EXPECT_EQ(results[2].status, "ok");
        EXPECT_EQ(results[2].value, ResourceSetting{false});
        EXPECT_EQ(opens.load(), 2u);
    }

    std::filesystem::path path;

  private:
    std::filesystem::path root_;
    bool ownsRoot_{};
};

// ROCLIC
TEST(StorageCodec, GeneratedValuesCoverLengthAndTypeClasses) {
    using namespace vimp::storage;
    std::mt19937 generator(18027);
    std::array<bool, 130> seen{};
    for (std::size_t length = 0; length < seen.size(); ++length) {
        std::string sample(length, ' ');
        for (auto &byte : sample)
            byte = static_cast<char>(generator() & 255u);
        if (length <= vimp::max_resource_event_text_bytes) {
            EXPECT_EQ(unpack(pack(sample)), ResourceSetting{sample});
        } else {
            EXPECT_THROW(pack(sample), std::invalid_argument);
        }
        seen[length] = true;
        const auto number = static_cast<double>(generator()) / 16.0;
        EXPECT_EQ(unpack(pack(number)), ResourceSetting{number});
        EXPECT_EQ(unpack(pack(-number)), ResourceSetting{-number});
        const auto flag = (generator() % 2) == 1;
        EXPECT_EQ(unpack(pack(flag)), ResourceSetting{flag});
    }
    EXPECT_EQ(std::count(seen.begin(), seen.end(), true), 130);
}

TEST(StorageCodec, RejectsMalformedValuesAndPreservesTypes) {
    using namespace vimp::storage;
    for (auto bad : {"", "b2", "s0", "szz", "d7ff0000000000000", "d7ff8000000000000", "t00"})
        EXPECT_THROW(unpack(bad), std::runtime_error);
    EXPECT_THROW(unpack("s" + std::string(258, '0')), std::runtime_error);
    for (const ResourceSetting &value : std::vector<ResourceSetting>{
             false, true, 0.0, -3.14159, std::string(128, static_cast<char>(255)), std::string{}})
        EXPECT_EQ(unpack(pack(value)), value);
}

void check_concurrent_transfer(const vimp::StorageFactory &factory);

#ifdef VIMP_POSTGRES
TEST_F(ResourceDatabaseTest, PostgreSQLStorageContract) {
    const char *test = std::getenv("VIMP_DISPOSABLE_DATABASE");
    if (!test || std::string_view(test) != "postgresql")
        GTEST_SKIP() << "Requires a new, empty PostgreSQL test database";
    check_contract(vimp::postgres_storage());
    check_concurrent_transfer(vimp::postgres_storage());
    if (std::getenv("VIMP_TEST_IDLE_CLOSE"))
        check_idle_disconnect(vimp::postgres_storage());
}
#endif

#ifdef VIMP_MYSQL
TEST_F(ResourceDatabaseTest, MysqlStorageContract) {
    const char *test = std::getenv("VIMP_DISPOSABLE_DATABASE");
    if (!test || std::string_view(test) != "mysql")
        GTEST_SKIP() << "Requires a new, empty MySQL test database";
    check_contract(vimp::mysql_storage());
    check_concurrent_transfer(vimp::mysql_storage());
    if (std::getenv("VIMP_TEST_IDLE_CLOSE"))
        check_idle_disconnect(vimp::mysql_storage());
}
TEST_F(ResourceDatabaseTest, MariaDBStorageContract) {
    const char *test = std::getenv("VIMP_DISPOSABLE_DATABASE");
    if (!test || std::string_view(test) != "mariadb")
        GTEST_SKIP() << "Requires a new, empty MariaDB test database";
    check_contract(vimp::mariadb_storage());
    check_concurrent_transfer(vimp::mariadb_storage());
    if (std::getenv("VIMP_TEST_IDLE_CLOSE"))
        check_idle_disconnect(vimp::mariadb_storage());
}
#endif

TEST_F(ResourceDatabaseTest, SqliteStorageContract) {
    check_contract(vimp::sqlite_storage(path));
    if (const auto *fixture = std::getenv("VIMP_TEST_SQLITE_EXPORT")) {
        auto adapter = vimp::sqlite_storage(path)();
        for (const auto *name : {"empty", "binary"}) {
            StorageResult value{1, 1, "portable", "error", {}};
            const auto payload = std::string_view(name) == "empty" ? std::string{} : std::string{"a\0'b", 4};
            adapter->execute(StorageOperation::Put, name, ResourceSetting{payload}, value);
            ASSERT_EQ(value.status, "stored");
        }
        adapter.reset();
        ASSERT_TRUE(std::filesystem::copy_file(path, fixture));
    }
}

TEST_F(ResourceDatabaseTest, CanSubmitWhileAConsumerIsRunning) {
    ResourceDatabase database(path);
    const ResourceSetting expected = std::string{"dock open"};
    const auto put = database.submit(1, "harbor", StorageOperation::Put, "dock-state", expected);
    ASSERT_TRUE(put);

    std::future<std::optional<std::uint64_t>> followUp;
    bool submittedBeforeConsumerReturned = false;
    ASSERT_TRUE(until([&] {
        database.deliver([&](const StorageResult &result) {
            EXPECT_EQ(result.id, *put);
            EXPECT_EQ(result.status, "stored");
            followUp = std::async(std::launch::async, [&database] {
                return database.submit(2, "harbor", StorageOperation::Get, "dock-state", {});
            });
            submittedBeforeConsumerReturned = followUp.wait_for(2s) == std::future_status::ready;
            return true;
        });
        return followUp.valid();
    }));

    EXPECT_TRUE(submittedBeforeConsumerReturned);
    const auto get = followUp.get();
    ASSERT_TRUE(get);
    bool read = false;
    ASSERT_TRUE(until([&] {
        database.deliver([&](const StorageResult &result) {
            EXPECT_EQ(result.id, *get);
            EXPECT_EQ(result.generation, 2U);
            EXPECT_EQ(result.status, "ok");
            EXPECT_EQ(result.value, expected);
            read = true;
            return true;
        });
        return read;
    }));
}

TEST_F(ResourceDatabaseTest, PreservesUnacknowledgedResultsWhenAConsumerThrows) {
    ResourceDatabase database(path);
    const auto first = database.submit(1, "harbor", StorageOperation::Get, "first", {});
    const auto second = database.submit(1, "harbor", StorageOperation::Get, "second", {});
    const auto third = database.submit(1, "harbor", StorageOperation::Get, "third", {});
    const auto fourth = database.submit(1, "harbor", StorageOperation::Get, "fourth", {});
    ASSERT_TRUE(first && second && third && fourth);
    bool allCompleted = false;
    ASSERT_TRUE(until([&] {
        database.deliver([&](const StorageResult &result) {
            allCompleted |= result.id == *fourth;
            return false;
        });
        return allCompleted;
    }));

    EXPECT_THROW(database.deliver([&](const StorageResult &result) {
        if (result.id == *third)
            throw std::runtime_error("Interrupted storage consumer");
        return result.id == *first;
    }), std::runtime_error);

    std::vector<std::uint64_t> ids;
    database.deliver([&](const StorageResult &result) {
        ids.push_back(result.id);
        return true;
    });
    EXPECT_EQ(ids, (std::vector<std::uint64_t>{*second, *third, *fourth}));
}

TEST_F(ResourceDatabaseTest, KeepsUndeliveredResultsChargedToTheirResource) {
    ResourceDatabase database(path);
    constexpr unsigned perResourceLimit = 8;
    for (unsigned index = 0; index < perResourceLimit; ++index)
        ASSERT_TRUE(database.submit(1, "harbor", StorageOperation::Get, "dock-state", {}));

    ASSERT_TRUE(until([&] {
        unsigned completed = 0;
        database.deliver([&](const StorageResult &) {
            ++completed;
            return false;
        });
        return completed == perResourceLimit;
    }));
    EXPECT_FALSE(database.submit(1, "harbor", StorageOperation::Get, "dock-state", {}));

    bool released = false;
    database.deliver([&](const StorageResult &) {
        if (released)
            return false;
        released = true;
        return true;
    });
    EXPECT_TRUE(released);
    EXPECT_TRUE(database.submit(1, "harbor", StorageOperation::Get, "dock-state", {}));
}

TEST_F(ResourceDatabaseTest, FinishesAcceptedWritesWhenAnExceptionLeavesTheScope) {
    for (std::uint64_t generation = 1; generation <= 3; ++generation) {
        const ResourceSetting expected = "dock state " + std::to_string(generation);
        const auto writeThenThrow = [&] {
            ResourceDatabase database(path);
            EXPECT_TRUE(database.submit(generation, "harbor", StorageOperation::Put,
                                        "dock-state", expected));
            throw std::runtime_error("Leave storage scope");
        };
        EXPECT_THROW(writeThenThrow(), std::runtime_error);

        ResourceDatabase reopened(path);
        const auto get = reopened.submit(generation, "harbor", StorageOperation::Get, "dock-state", {});
        ASSERT_TRUE(get);
        bool read = false;
        ASSERT_TRUE(until([&] {
            reopened.deliver([&](const StorageResult &result) {
                EXPECT_EQ(result.id, *get);
                EXPECT_EQ(result.generation, generation);
                EXPECT_EQ(result.status, "ok");
                EXPECT_EQ(result.value, expected);
                read = true;
                return true;
            });
            return read;
        }));
    }
}
TEST_F(ResourceDatabaseTest, AsyncRoutingPreservesIdentityAcrossOpenFailure) {
    std::promise<std::thread::id> owner;
    auto opened = owner.get_future();
    const auto caller = std::this_thread::get_id();
    ResourceDatabase db([open = vimp::sqlite_storage(path), &owner, first = true]() mutable {
        if (first) {
            first = false;
            owner.set_value(std::this_thread::get_id());
            throw std::runtime_error("Connection unavailable");
        }
        return open();
    });
    const auto failed = db.submit(11, "shop", StorageOperation::Put, "total", 10.0);
    const auto stored = db.submit(12, "bank", StorageOperation::Put, "total", 20.0);
    const auto absent = db.submit(13, "shop", StorageOperation::Get, "total", {});
    const auto found = db.submit(12, "bank", StorageOperation::Get, "total", {});
    ASSERT_TRUE(failed && stored && absent && found);
    ASSERT_EQ(opened.wait_for(2s), std::future_status::ready);
    EXPECT_NE(opened.get(), caller);
    std::vector<StorageResult> results;
    ASSERT_TRUE(until([&] {
        db.deliver([&](const StorageResult &result) {
            EXPECT_EQ(std::this_thread::get_id(), caller);
            results.push_back(result);
            return true;
        });
        return results.size() == 4;
    }));
    const auto verify = [&](unsigned index, std::uint64_t id, std::uint64_t generation,
                            const char *resource, const char *status) {
        const auto &result = results[index];
        EXPECT_EQ(result.id, id);
        EXPECT_EQ(result.generation, generation);
        EXPECT_EQ(result.resource, resource);
        EXPECT_EQ(result.status, status);
    };
    verify(0, *failed, 11, "shop", "error");
    EXPECT_EQ(results[0].fault, vimp::StorageFault::Unavailable);
    verify(1, *stored, 12, "bank", "stored");
    verify(2, *absent, 13, "shop", "missing");
    verify(3, *found, 12, "bank", "ok");
    EXPECT_FALSE(results[0].value);
    EXPECT_EQ(results[3].value, ResourceSetting{20.0});
    db.deliver([](const auto &) { ADD_FAILURE() << "Duplicate delivery"; return true; });
}

TEST_F(ResourceDatabaseTest, PoolBoundsConcurrentOpensAndReturnsConnections) {
    EXPECT_THROW(vimp::pooled_storage(vimp::sqlite_storage(path), 0), std::invalid_argument);
    EXPECT_THROW(vimp::pooled_storage(vimp::sqlite_storage(path), 33), std::invalid_argument);
    std::atomic<unsigned> opens{0};
    std::promise<void> opening;
    auto reserved = opening.get_future();
    std::promise<void> proceed;
    auto signal = proceed.get_future().share();
    const auto pool = vimp::pooled_storage([&, open = vimp::sqlite_storage(path)] {
        if (++opens == 1) {
            opening.set_value();
            if (signal.wait_for(3s) != std::future_status::ready)
                throw std::runtime_error("Test synchronization expired");
        }
        return open();
    }, 1);
    auto writer = std::async(std::launch::async, [&] {
        auto session = pool();
        StorageResult result{1, 1, "garage", "error", {}};
        session->execute(StorageOperation::Put, "car", 52.0, result);
        return result.status;
    });
    ASSERT_EQ(reserved.wait_for(2s), std::future_status::ready);
    auto reader = pool();
    StorageResult busy{2, 1, "garage", "error", {}};
    reader->execute(StorageOperation::Get, "car", {}, busy);
    proceed.set_value();
    EXPECT_EQ(busy.status, "busy");
    ASSERT_EQ(writer.get(), "stored");
    StorageResult read{3, 1, "garage", "error", {}};
    reader->execute(StorageOperation::Get, "car", {}, read);
    EXPECT_EQ(read.status, "ok");
    EXPECT_EQ(read.value, ResourceSetting{52.0});
    EXPECT_EQ(opens.load(), 1u);
}

TEST_F(ResourceDatabaseTest, MigratesLegacyValuesAtomicallyAndRetriesAfterFailure) {
    sqlite3 *raw = nullptr;
    ASSERT_EQ(sqlite3_open(path.string().c_str(), &raw), SQLITE_OK);
    std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db(raw, sqlite3_close);
    const auto run = [&](const char *sql) {
        return sqlite3_exec(raw, sql, nullptr, nullptr, nullptr);
    };
    const auto count = [&](const char *sql) {
        sqlite3_stmt *statement = nullptr;
        if (sqlite3_prepare_v2(raw, sql, -1, &statement, nullptr) != SQLITE_OK)
            return -1;
        std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> query(statement, sqlite3_finalize);
        return sqlite3_step(statement) == SQLITE_ROW ? sqlite3_column_int(statement, 0) : -1;
    };
    ASSERT_EQ(run("CREATE TABLE resource_values(resource TEXT NOT NULL,key TEXT NOT NULL,"
                  "value BLOB NOT NULL,PRIMARY KEY(resource,key)) WITHOUT ROWID;"
                  "INSERT INTO resource_values VALUES ('port','balance',42.5),('port','label',X'780079');"),
              SQLITE_OK);
    ASSERT_EQ(sqlite3_set_authorizer(raw, [](void *, int operation, const char *, const char *,
                                              const char *, const char *) {
        return operation == SQLITE_CREATE_TRIGGER ? SQLITE_DENY : SQLITE_OK;
    }, nullptr), SQLITE_OK);
    EXPECT_FALSE(vimp::storage::ensure_schema(raw));
    EXPECT_TRUE(sqlite3_get_autocommit(raw));
    EXPECT_EQ(count("SELECT count(*) FROM sqlite_master WHERE name LIKE 'vimp_%'"), 0);
    EXPECT_EQ(count("SELECT count(*) FROM resource_values"), 2);
    ASSERT_EQ(sqlite3_set_authorizer(raw, nullptr, nullptr), SQLITE_OK);
    ASSERT_TRUE(vimp::storage::ensure_schema(raw));
    EXPECT_EQ(count("SELECT revision FROM vimp_resource_revisions WHERE resource='port'"), 2);
    ASSERT_EQ(run("UPDATE resource_values SET value=45.0 WHERE key='balance'"), SQLITE_OK);
    ASSERT_TRUE(vimp::storage::ensure_schema(raw));
    EXPECT_EQ(count("SELECT revision FROM vimp_resource_revisions WHERE resource='port'"), 3);
    db.reset();
    auto adapter = vimp::sqlite_storage(path)();
    StorageResult label{1, 1, "port", "error", {}};
    adapter->execute(StorageOperation::Get, "label", {}, label);
    EXPECT_EQ(label.value, ResourceSetting(std::string("x\0y", 3)));
    StorageResult balance{2, 1, "port", "error", {}};
    adapter->execute(StorageOperation::Get, "balance", {}, balance);
    EXPECT_EQ(balance.value, ResourceSetting(45.0));
}

TEST(StorageIndex, CompositeKeyAvoidsScansForResourceLookups) {
    sqlite3 *raw = nullptr;
    ASSERT_EQ(sqlite3_open(":memory:", &raw), SQLITE_OK);
    std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db(raw, sqlite3_close);
    ASSERT_TRUE(vimp::storage::ensure_schema(raw));
    ASSERT_EQ(sqlite3_exec(raw,
        "WITH RECURSIVE nums(i) AS (VALUES(0) UNION ALL SELECT i+1 FROM nums WHERE i<1023)"
        " INSERT INTO resource_values SELECT 'r'||(i/128),'k'||(i%128),i*1.0 FROM nums;"
        "CREATE TABLE baseline AS SELECT * FROM resource_values; PRAGMA automatic_index=OFF;",
        nullptr, nullptr, nullptr), SQLITE_OK);
    const auto measure = [&](const char *sql) {
        sqlite3_stmt *stmt = nullptr;
        if (sqlite3_prepare_v2(raw, sql, -1, &stmt, nullptr) != SQLITE_OK)
            throw std::runtime_error("Cannot prepare index benchmark");
        std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> owner(stmt, sqlite3_finalize);
        for (int i = 0; i < 1024; ++i) {
            const auto resource = "r" + std::to_string(i / 128);
            const auto key = "k" + std::to_string(i % 128);
            EXPECT_EQ(sqlite3_bind_text(stmt, 1, resource.c_str(), -1, SQLITE_TRANSIENT), SQLITE_OK);
            EXPECT_EQ(sqlite3_bind_text(stmt, 2, key.c_str(), -1, SQLITE_TRANSIENT), SQLITE_OK);
            EXPECT_EQ(sqlite3_step(stmt), SQLITE_ROW);
            EXPECT_EQ(sqlite3_column_double(stmt, 0), static_cast<double>(i));
            EXPECT_EQ(sqlite3_step(stmt), SQLITE_DONE);
            EXPECT_EQ(sqlite3_reset(stmt), SQLITE_OK);
        }
        return std::pair{sqlite3_stmt_status(stmt, SQLITE_STMTSTATUS_FULLSCAN_STEP, 0),
                         sqlite3_stmt_status(stmt, SQLITE_STMTSTATUS_VM_STEP, 0)};
    };
    const auto indexed = measure("SELECT value FROM resource_values WHERE resource=? AND key=?");
    const auto reference = measure("SELECT value FROM baseline WHERE resource=? AND key=?");
    EXPECT_EQ(indexed.first, 0);
    EXPECT_GE(reference.first, 1023 * 1024);
    EXPECT_LT(indexed.second, reference.second);
    std::cout << "VIMP index scan=" << reference.first << "->" << indexed.first
              << " VM=" << reference.second << "->" << indexed.second << '\n';
    sqlite3_stmt *plan = nullptr;
    ASSERT_EQ(sqlite3_prepare_v2(raw,
        "EXPLAIN QUERY PLAN SELECT value FROM resource_values WHERE resource=? AND key=?",
        -1, &plan, nullptr), SQLITE_OK);
    std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> owner(plan, sqlite3_finalize);
    ASSERT_EQ(sqlite3_step(plan), SQLITE_ROW);
    const auto *detail = sqlite3_column_text(plan, 3);
    ASSERT_NE(detail, nullptr);
    const std::string_view description(reinterpret_cast<const char *>(detail));
    EXPECT_NE(description.find("SEARCH"), std::string_view::npos);
    EXPECT_NE(description.find("PRIMARY KEY"), std::string_view::npos);
}

TEST_F(ResourceDatabaseTest, ConcurrentCheckedTransfersSpendOneBalanceOnce) {
    check_concurrent_transfer(vimp::sqlite_storage(path));
}

void check_concurrent_transfer(const vimp::StorageFactory &factory) {
    auto first = factory();
    auto second = factory();
    StorageResult seed{1, 1, "trade", "error", {}};
    first->execute(StorageOperation::Put, "cash", 100.0, seed);
    ASSERT_EQ(seed.status, "stored");
    std::promise<void> gate;
    const auto start = gate.get_future().share();
    const auto transfer = [start](vimp::StorageAdapter &db, const char *target) {
        const vimp::StorageChange batch[] = {
            {"cash", 0.0, vimp::StorageCondition{100.0}},
            {target, 100.0, vimp::StorageCondition{{}}}};
        StorageResult result{2, 1, "trade", "error", {}};
        start.wait();
        db.transact(batch, result);
        return result.status;
    };
    auto a = std::async(std::launch::async, transfer, std::ref(*first), "alice");
    auto b = std::async(std::launch::async, transfer, std::ref(*second), "bob");
    gate.set_value();
    const auto left = a.get(), right = b.get();
    EXPECT_TRUE((left == "committed" && right == "conflict") ||
                (left == "conflict" && right == "committed"));
    // Check the durable outcome without either writer's connection or cache.
    first.reset();
    second.reset();
    auto reader = factory();
    for (const auto *key : {"cash", "alice", "bob"}) {
        StorageResult value{3, 1, "trade", "error", {}};
        reader->execute(StorageOperation::Get, key, {}, value);
        if (std::string_view(key) == "cash")
            EXPECT_EQ(value.value, ResourceSetting{0.0});
        else if ((std::string_view(key) == "alice" ? left : right) == "committed")
            EXPECT_EQ(value.value, ResourceSetting{100.0});
        else
            EXPECT_EQ(value.status, "missing");
    }
}

TEST_F(ResourceDatabaseTest, CacheTracksCommittedRevisionsAcrossConnections) {
    const auto factory = vimp::sqlite_storage(path);
    auto first = factory();
    auto second = factory();
    const auto check = [](vimp::StorageAdapter &db, StorageOperation op,
                          std::optional<ResourceSetting> value, const char *status) {
        StorageResult result{1, 1, "harbor", "error", {}};
        db.execute(op, "amount", op == StorageOperation::Put ? value : std::nullopt, result);
        EXPECT_EQ(result.status, status);
        if (op == StorageOperation::Get) {
            EXPECT_EQ(result.value, value);
        }
    };
    using Op = StorageOperation;
    check(*first, Op::Put, 25.0, "stored");
    check(*first, Op::Get, 25.0, "ok");
    EXPECT_EQ(first->cache_hits(), 0u);
    check(*first, Op::Get, 25.0, "ok");
    EXPECT_EQ(first->cache_hits(), 1u);
    check(*second, Op::Put, 13.0, "stored");
    check(*first, Op::Get, 13.0, "ok");
    EXPECT_EQ(first->cache_hits(), 1u);
    StorageResult rollback{2, 1, "harbor", "error", {}};
    const std::vector<vimp::StorageChange> changes{{"amount", 0.0}, {"absent", {}}};
    second->transact(changes, rollback);
    EXPECT_EQ(rollback.status, "missing");
    check(*first, Op::Get, 13.0, "ok");
    EXPECT_EQ(first->cache_hits(), 2u);
    check(*first, Op::Put, false, "stored");
    check(*first, Op::Get, false, "ok");
    check(*second, Op::Erase, {}, "removed");
    check(*first, Op::Get, {}, "missing");
    check(*second, Op::Put, true, "stored");
    check(*first, Op::Get, true, "ok");
    EXPECT_EQ(first->cache_hits(), 2u);
}

TEST_F(ResourceDatabaseTest, ReopensAfterLockedWriteWithoutReplayingIt) {
    std::atomic<unsigned> opens{0};
    ResourceDatabase db([&, open = vimp::sqlite_storage(path)] {
        ++opens;
        return open();
    });
    std::vector<StorageResult> replies;
    const auto wait_for = [&](std::size_t size) {
        return until([&] {
            db.deliver([&](const StorageResult &row) {
                replies.push_back(row);
                return true;
            });
            return replies.size() == size;
        });
    };
    using Op = StorageOperation;
    ASSERT_TRUE(db.submit(1, "one", Op::Put, "price", 23.0));
    ASSERT_TRUE(wait_for(1));
    ASSERT_EQ(replies[0].status, "stored");
    sqlite3 *raw = nullptr;
    ASSERT_EQ(sqlite3_open(path.string().c_str(), &raw), SQLITE_OK);
    std::unique_ptr<sqlite3, decltype(&sqlite3_close)> lock(raw, sqlite3_close);
    ASSERT_EQ(sqlite3_exec(raw, "BEGIN IMMEDIATE", nullptr, nullptr, nullptr), SQLITE_OK);
    const auto failed = db.submit(1, "one", Op::Put, "price", 0.0);
    const auto next = db.submit(2, "one", Op::Get, "price", {});
    ASSERT_TRUE(failed && next);
    ASSERT_TRUE(wait_for(3));
    EXPECT_EQ(replies[1].status, "error");
    EXPECT_EQ(replies[1].fault, vimp::StorageFault::Busy);
    EXPECT_EQ(replies[1].id, *failed);
    EXPECT_EQ(replies[2].id, *next);
    EXPECT_EQ(replies[2].value, ResourceSetting{23.0});
    ASSERT_EQ(sqlite3_exec(raw, "ROLLBACK", nullptr, nullptr, nullptr), SQLITE_OK);
    EXPECT_TRUE(db.submit(2, "one", Op::Put, "price", 42.0));
    ASSERT_TRUE(wait_for(4));
    EXPECT_EQ(replies[3].status, "stored");
    EXPECT_EQ(opens.load(), 2u);
}

TEST_F(ResourceDatabaseTest, FutureSchemaRefusesWritesWithoutMigrating) {
    auto factory = vimp::sqlite_storage(path);
    const auto *future = std::getenv("VIMP_FUTURE_DATABASE");
    if (future) {
        const std::string_view engine(future);
        if (engine.empty())
            FAIL() << "Invalid engine";
#ifdef VIMP_POSTGRES
        else if (engine == "postgresql")
            factory = vimp::postgres_storage();
#endif
#ifdef VIMP_MYSQL
        else if (engine == "mysql")
            factory = vimp::mysql_storage();
        else if (engine == "mariadb")
            factory = vimp::mariadb_storage();
#endif
        else
            FAIL() << "Unsupported engine";
    } else {
        sqlite3 *raw = nullptr;
        ASSERT_EQ(sqlite3_open(path.string().c_str(), &raw), SQLITE_OK);
        std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db(raw, sqlite3_close);
        ASSERT_EQ(sqlite3_exec(raw,
            "CREATE TABLE vimp_storage_schema(module TEXT PRIMARY KEY,version INTEGER);"
            "INSERT INTO vimp_storage_schema VALUES('resources',2);",
            nullptr, nullptr, nullptr), SQLITE_OK);
    }
    EXPECT_THROW(factory(), vimp::StorageSchemaError);
    ResourceDatabase database(factory);
    ASSERT_TRUE(database.submit(1, "one", StorageOperation::Put, "k1", -1.0));
    bool received = false;
    ASSERT_TRUE(until([&] {
        database.deliver([&](const StorageResult &result) {
            EXPECT_EQ(result.status, "error");
            EXPECT_EQ(result.fault, vimp::StorageFault::Schema);
            EXPECT_FALSE(result.value);
            received = true;
            return true;
        });
        return received;
    }));
    if (!future) {
        sqlite3 *raw = nullptr;
        ASSERT_EQ(sqlite3_open(path.string().c_str(), &raw), SQLITE_OK);
        std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db(raw, sqlite3_close);
        sqlite3_stmt *stmt = nullptr;
        ASSERT_EQ(sqlite3_prepare_v2(raw,
            "SELECT version,(SELECT count(*) FROM sqlite_master WHERE name='resource_values') "
            "FROM vimp_storage_schema", -1, &stmt, nullptr), SQLITE_OK);
        std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> result(stmt, sqlite3_finalize);
        ASSERT_EQ(sqlite3_step(stmt), SQLITE_ROW);
        EXPECT_EQ(sqlite3_column_int(stmt, 0), 2);
        EXPECT_EQ(sqlite3_column_int(stmt, 1), 0);
    }
}

TEST_F(ResourceDatabaseTest, OrderedShutdownDrainsTransactionsBeforeReopen) {
    for (int epoch = 1; epoch <= 3; ++epoch) {
        {
            ResourceDatabase database(path);
            for (int n = 1; n <= 8; ++n) {
                const double amount = epoch * 100 + n;
                const vimp::StorageChange changes[] = {
                    {"balance", amount}, {"counterpart", -amount},
                    {"entry_" + std::to_string(n), amount}};
                ASSERT_TRUE(database.submit_transaction(1, "ledger", changes));
            }
        }
        auto reopened = vimp::sqlite_storage(path)();
        const auto check = [&](const std::string &key, double expected) {
            StorageResult result{1, 1, "ledger", "error", {}};
            reopened->execute(StorageOperation::Get, key, {}, result);
            EXPECT_EQ(result.status, "ok");
            EXPECT_EQ(result.value, ResourceSetting{expected});
        };
        check("balance", epoch * 100 + 8);
        check("counterpart", -(epoch * 100 + 8));
        for (int n = 1; n <= 8; ++n)
            check("entry_" + std::to_string(n), epoch * 100 + n);
    }
}

} // namespace
// ROCLIC
