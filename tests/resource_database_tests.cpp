// ROCLIC
#include "engine/resources/resource_database.hpp"
#include <chrono>
#include <filesystem>
#include <functional>
#include <future>
#include <gtest/gtest.h>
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

    std::filesystem::path path;

  private:
    std::filesystem::path root_;
    bool ownsRoot_{};
};

// ROCLIC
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
