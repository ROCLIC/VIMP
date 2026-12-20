// ROCLIC
#include "engine/resources/resource_database.hpp"
#include "engine/resources/storage_codec.hpp"
#include <cstdlib>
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
        check("one", Op::Put, "overflow", false, "stored");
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
} // namespace
// ROCLIC
