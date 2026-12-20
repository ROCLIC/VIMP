// ROCLIC
#include "engine/resources/resource_database.hpp"
#include "engine/resources/storage_codec.hpp"
#include <cstdlib>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <functional>
#include <future>
#include <gtest/gtest.h>
#include <limits>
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

    std::filesystem::path path;

  private:
    std::filesystem::path root_;
    bool ownsRoot_{};
};

// ROCLIC
TEST(StorageCodec, RejectsMalformedValuesAndPreservesTypes) {
    using namespace vimp::storage;
    for (auto bad : {"", "b2", "s0", "szz", "d7ff0000000000000", "d7ff8000000000000", "t00"})
        EXPECT_THROW(unpack(bad), std::runtime_error);
    EXPECT_THROW(unpack("s" + std::string(258, '0')), std::runtime_error);
    for (const ResourceSetting &value : std::vector<ResourceSetting>{
             false, true, 0.0, -3.14159, std::string(128, static_cast<char>(255)), std::string{}})
        EXPECT_EQ(unpack(pack(value)), value);
}

#ifdef VIMP_POSTGRES
TEST_F(ResourceDatabaseTest, PostgreSQLStorageContract) {
    const char *test = std::getenv("VIMP_DISPOSABLE_DATABASE");
    if (!test || std::string_view(test) != "postgresql")
        GTEST_SKIP() << "Requires a new, empty PostgreSQL test database";
    check_contract(vimp::postgres_storage());
}
#endif

#ifdef VIMP_MYSQL
TEST_F(ResourceDatabaseTest, MysqlStorageContract) {
    const char *test = std::getenv("VIMP_DISPOSABLE_DATABASE");
    if (!test || std::string_view(test) != "mysql")
        GTEST_SKIP() << "Requires a new, empty MySQL test database";
    check_contract(vimp::mysql_storage());
}
TEST_F(ResourceDatabaseTest, MariaDBStorageContract) {
    const char *test = std::getenv("VIMP_DISPOSABLE_DATABASE");
    if (!test || std::string_view(test) != "mariadb")
        GTEST_SKIP() << "Requires a new, empty MariaDB test database";
    check_contract(vimp::mariadb_storage());
}
#endif

TEST_F(ResourceDatabaseTest, SqliteStorageContract) {
    check_contract(vimp::sqlite_storage(path));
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

} // namespace
// ROCLIC
