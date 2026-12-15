// ROCLIC
#include "server/vehicle_position_store.hpp"
#include "server/world_checkpoint.hpp"
#include "adapters/mock/mock_game_adapter.hpp"
#include "adapters/mock/mock_scenario.hpp"
#include <chrono>
#include <filesystem>
#include <gtest/gtest.h>
#include <memory>
#include <optional>
#include <sqlite3.h>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {
using namespace std::chrono_literals;
using vimp::Position;
using vimp::VehiclePositionStore;
using Connection = std::unique_ptr<sqlite3, decltype(&sqlite3_close)>;
using Statement = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

Connection open_database(const std::filesystem::path &path) {
    const auto utf8 = path.u8string();
    sqlite3 *raw = nullptr;
    const int result = sqlite3_open(reinterpret_cast<const char *>(utf8.c_str()), &raw);
    Connection db(raw, sqlite3_close);
    if (result != SQLITE_OK)
        throw std::runtime_error(sqlite3_errstr(result));
    return db;
}

void execute(sqlite3 *db, const char *sql) {
    if (sqlite3_exec(db, sql, nullptr, nullptr, nullptr) != SQLITE_OK)
        throw std::runtime_error(sqlite3_errmsg(db));
}

int read_integer(sqlite3 *db, const char *sql) {
    sqlite3_stmt *raw = nullptr;
    const int result = sqlite3_prepare_v2(db, sql, -1, &raw, nullptr);
    const Statement statement(raw, sqlite3_finalize);
    if (result != SQLITE_OK || sqlite3_step(statement.get()) != SQLITE_ROW)
        throw std::runtime_error(sqlite3_errmsg(db));
    return sqlite3_column_int(statement.get(), 0);
}

class VehiclePositionStoreTest : public ::testing::Test {
  protected:
    void SetUp() override {
        const auto sequence = std::chrono::steady_clock::now().time_since_epoch().count();
        root_ = std::filesystem::temp_directory_path() /
                ("vimp-vehicle-store-" + std::to_string(sequence));
        ownsRoot_ = std::filesystem::create_directory(root_);
        ASSERT_TRUE(ownsRoot_);
        path = root_ / "positions.sqlite";
    }

    void TearDown() override {
        if (!ownsRoot_)
            return;
        std::error_code error;
        for (const auto name : {"positions.sqlite", "positions.sqlite-journal",
                                "positions.sqlite-wal", "positions.sqlite-shm"})
            std::filesystem::remove(root_ / name, error);
        std::filesystem::remove(root_, error);
    }

    std::filesystem::path path;

  private:
    bool ownsRoot_ = false;
    std::filesystem::path root_;
};

// ROCLIC
TEST_F(VehiclePositionStoreTest, RestoresAllFleetFieldsAndRejectsInvalidReplacement) {
    const Position point{1, 2, 3};
    vimp::VehicleState expected{35999, 100, 20, 750, false, 45123, 48, 1, 2, 3, 4, 5, 0xabc123, 3};
    {
        VehiclePositionStore store(path, 2);
        store.submit({{}, point}, {{}, expected});
        auto bad = expected;
        bad.fuelMl = 60001;
        EXPECT_THROW(store.submit({point, {}}, {{}, bad}), std::invalid_argument);
        store.finish();
    }
    {
        VehiclePositionStore store(path, 2);
        EXPECT_EQ(store.initial_positions()[1], point);
        EXPECT_EQ(store.initial_states()[0], vimp::VehicleState{});
        EXPECT_EQ(store.initial_states()[1], expected);
        expected.openDoors = 8;
        store.submit({{}, point}, {{}, expected});
        store.finish();
    }
    VehiclePositionStore restored(path, 2);
    EXPECT_EQ(restored.initial_states()[1], expected);
}

TEST_F(VehiclePositionStoreTest, UpgradesPositionOnlyDatabaseWithoutChangingCoordinates) {
    const Position point{17, -2, 9};
    {
        VehiclePositionStore store(path, 1);
        store.submit({point});
        store.finish();
    }
    // Reconstruct the previous schema in this disposable test database.
    execute(open_database(path).get(), "DROP TABLE vehicle_state; PRAGMA user_version=1");
    VehiclePositionStore upgraded(path, 1);
    EXPECT_EQ(upgraded.initial_positions()[0], point);
    EXPECT_EQ(upgraded.initial_states()[0], vimp::VehicleState{});
    EXPECT_EQ(read_integer(open_database(path).get(), "PRAGMA user_version"), 2);
}

TEST_F(VehiclePositionStoreTest, RejectsCorruptFleetFieldsEvenOutsideActiveSlots) {
    {
        VehiclePositionStore store(path, 2);
        store.submit({{}, {}}, {{}, {}});
        store.finish();
    }
    auto db = open_database(path);
    execute(db.get(), "UPDATE vehicle_state SET damage=256 WHERE slot=2");
    EXPECT_THROW(VehiclePositionStore(path, 1), std::runtime_error);
    EXPECT_EQ(read_integer(db.get(), "SELECT damage FROM vehicle_state WHERE slot=2"), 256);
    execute(db.get(), "UPDATE vehicle_state SET damage=0,fuel=0,running=1 WHERE slot=2");
    EXPECT_THROW(VehiclePositionStore(path, 2), std::runtime_error);
    execute(db.get(), "UPDATE vehicle_state SET running=0 WHERE slot=2");
    VehiclePositionStore valid(path, 2);
    EXPECT_FALSE(valid.initial_states()[1].engineOn);
    EXPECT_EQ(valid.initial_states()[1].fuelMl, 0U);
}

TEST_F(VehiclePositionStoreTest, PersistentSlotsRebindAfterRetirementAndRestart) {
    vimp::EntityId former{};
    const Position middle{9, 8, 7}, last{3, 2, 1};
    {
        VehiclePositionStore store(path, 3);
        vimp::MockGameAdapter world(false);
        world.initialize();
        vimp::MockScenario fleet(world, 3, store.initial_positions());
        ASSERT_FALSE(fleet.vehicle_for_slot(0));
        ASSERT_FALSE(fleet.vehicle_for_slot(4));
        former = fleet.vehicle_for_slot(3).value();
        const auto removed = fleet.vehicle_for_slot(2).value();
        ASSERT_TRUE(world.update_entity(removed, middle));
        ASSERT_TRUE(fleet.retire_vehicle(removed));
        EXPECT_FALSE(fleet.vehicle_for_slot(2));
        EXPECT_FALSE(fleet.persistent_slot(removed));
        EXPECT_FALSE(fleet.persistent_slot(0));
        EXPECT_EQ(fleet.persistent_slot(former), 3U);
        ASSERT_TRUE(world.update_entity(former, last));
        store.submit(fleet.fleet_positions());
        store.finish();
    }
    VehiclePositionStore store(path, 3);
    vimp::MockGameAdapter restarted(false);
    restarted.initialize();
    for (int i = 0; i < 5; ++i)
        ASSERT_TRUE(restarted.spawn_entity({}));
    vimp::MockScenario fleet(restarted, 3, store.initial_positions());
    EXPECT_FALSE(fleet.persistent_slot(former));
    for (std::size_t slot = 1; slot <= 3; ++slot) {
        const auto active = fleet.vehicle_for_slot(slot).value();
        EXPECT_EQ(fleet.persistent_slot(active), slot);
        EXPECT_EQ(restarted.position(active), store.initial_positions()[slot - 1]);
    }
    EXPECT_EQ(restarted.position(fleet.vehicle_for_slot(2).value()), middle);
    EXPECT_EQ(restarted.position(fleet.vehicle_for_slot(3).value()), last);
}

TEST_F(VehiclePositionStoreTest, EquipmentMigrationPreservesExistingHealth) {
    {
        auto db = open_database(path);
        execute(db.get(), "CREATE TABLE vimp_world_v1("
                          "key INTEGER PRIMARY KEY,kind INTEGER NOT NULL,state INTEGER NOT NULL,"
                          "x REAL NOT NULL,y REAL NOT NULL,z REAL NOT NULL, health INTEGER NOT NULL DEFAULT 100) STRICT");
        execute(db.get(), "INSERT INTO vimp_world_v1 VALUES(9,5,2,3,4,5,45)");
    }
    vimp::MockGameAdapter original(false);
    original.initialize();
    const auto ids = vimp::restore_checkpoint(path, original);
    EXPECT_EQ(original.entities().front().status.health, 45);
    EXPECT_EQ(original.entities().front().status.equipment, vimp::Equipment::None);
    ASSERT_TRUE(original.set_equipment(ids.at(9), vimp::Equipment::Backpack));
    vimp::save_checkpoint(path, original, ids);
    vimp::MockGameAdapter restored(false);
    restored.initialize();
    ASSERT_EQ(vimp::restore_checkpoint(path, restored).size(), 1U);
    EXPECT_EQ(restored.entities().front().status.health, 45);
    EXPECT_EQ(restored.entities().front().status.equipment, vimp::Equipment::Backpack);
    execute(open_database(path).get(), "UPDATE vimp_world_v1 SET equipment=257");
    EXPECT_THROW(vimp::restore_checkpoint(path, restored), std::runtime_error);
}

TEST_F(VehiclePositionStoreTest, WorldCheckpointAddsHealthOnlyWhenSavingAndRejectsInvalidRows) {
    {
        auto db = open_database(path);
        execute(db.get(), "CREATE TABLE vimp_world_v1("
                          "key INTEGER PRIMARY KEY,kind INTEGER NOT NULL,state INTEGER NOT NULL,"
                          "x REAL NOT NULL,y REAL NOT NULL,z REAL NOT NULL) STRICT");
        execute(db.get(), "INSERT INTO vimp_world_v1 VALUES(9,5,2,3,4,5)");
    }
    vimp::MockGameAdapter original(false);
    original.initialize();
    const auto ids = vimp::restore_checkpoint(path, original);
    ASSERT_EQ(ids.size(), 1U);
    EXPECT_EQ(original.entities().front().status.health, 100);
    EXPECT_EQ(read_integer(open_database(path).get(),
                           "SELECT count(*) FROM pragma_table_info('vimp_world_v1')"), 6);
    ASSERT_TRUE(original.set_health(ids.at(9), 77));
    ASSERT_TRUE(original.set_equipment(ids.at(9), vimp::Equipment::Radio));
    vimp::save_checkpoint(path, original, ids);
    vimp::MockGameAdapter restored(false);
    restored.initialize();
    const auto next = vimp::restore_checkpoint(path, restored);
    EXPECT_EQ(restored.position(next.at(9)), (vimp::Position{3, 4, 5}));
    EXPECT_EQ(restored.entities().front().status.health, 77);
    EXPECT_EQ(restored.entities().front().status.equipment, vimp::Equipment::Radio);
    EXPECT_EQ(restored.entities().front().state, vimp::EntityState::Working);
    execute(open_database(path).get(), "UPDATE vimp_world_v1 SET health=256");
    EXPECT_THROW(vimp::restore_checkpoint(path, restored), std::runtime_error);
    EXPECT_EQ(restored.entities().size(), 1U);
}

TEST_F(VehiclePositionStoreTest, PreservesInactiveSlotsWhenSavingASmallerFleet) {
    const Position first{1.25, 6, 9};
    const Position middle{-12, 0, 1'000'000};
    const Position last{91, -1'000'000, 2};
    const Position moved{100, 200, 300};
    {
        VehiclePositionStore store(path, VehiclePositionStore::max_slots);
        ASSERT_EQ(store.initial_positions().size(), VehiclePositionStore::max_slots);
        EXPECT_EQ(store.initial_positions().front(), std::nullopt);
        EXPECT_EQ(store.initial_positions().back(), std::nullopt);
        std::vector<Position> fleet(VehiclePositionStore::max_slots, middle);
        fleet.front() = first;
        fleet.back() = last;
        store.submit(std::move(fleet));
        store.finish();
    }
    {
        VehiclePositionStore store(path, 1);
        ASSERT_EQ(store.initial_positions().size(), 1U);
        EXPECT_EQ(store.initial_positions().front(), first);
        store.submit({moved});
    }
    VehiclePositionStore restored(path, VehiclePositionStore::max_slots);
    ASSERT_EQ(restored.initial_positions().size(), VehiclePositionStore::max_slots);
    EXPECT_EQ(restored.initial_positions().front(), moved);
    EXPECT_EQ(restored.initial_positions()[1], middle);
    EXPECT_EQ(restored.initial_positions().back(), last);
}

TEST_F(VehiclePositionStoreTest, RejectsAnUnrelatedDatabaseWithoutClaimingIt) {
    const auto db = open_database(path);
    execute(db.get(), "CREATE TABLE unrelated(id INTEGER); INSERT INTO unrelated VALUES(42)");

    EXPECT_THROW(VehiclePositionStore(path, 1), std::runtime_error);

    EXPECT_EQ(read_integer(db.get(), "PRAGMA application_id"), 0);
    EXPECT_EQ(read_integer(db.get(), "PRAGMA user_version"), 0);
    EXPECT_EQ(read_integer(db.get(), "SELECT count(*) FROM sqlite_schema"), 1);
    EXPECT_EQ(read_integer(db.get(), "SELECT id FROM unrelated"), 42);
}

TEST_F(VehiclePositionStoreTest, RollsBackABlockedCommitAndPersistsTheRetriedSnapshot) {
    {
        VehiclePositionStore store(path, 2);
        store.submit({{10, 0, 0}, {20, 0, 0}});
        store.finish();
    }
    VehiclePositionStore store(path, 2);
    const auto reader = open_database(path);
    execute(reader.get(), "PRAGMA journal_mode=DELETE; BEGIN");
    ASSERT_EQ(read_integer(reader.get(), "SELECT x FROM vehicle_positions WHERE slot=1"), 10);

    const Position first{100, 0, 0};
    const Position second{200, 0, 0};
    store.submit({first, second});
    const auto deadline = std::chrono::steady_clock::now() + 5s;
    auto error = store.take_error();
    while (!error && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(5ms);
        error = store.take_error();
    }
    ASSERT_TRUE(error.has_value());
    EXPECT_NE(error->find("commit"), std::string::npos);
    EXPECT_EQ(store.take_error(), std::nullopt);

    execute(reader.get(), "ROLLBACK");
    EXPECT_EQ(read_integer(reader.get(), "SELECT x FROM vehicle_positions WHERE slot=1"), 10);
    EXPECT_EQ(read_integer(reader.get(), "SELECT x FROM vehicle_positions WHERE slot=2"), 20);

    store.submit({first, second});
    ASSERT_NO_THROW(store.finish());
    VehiclePositionStore restored(path, 2);
    ASSERT_EQ(restored.initial_positions().size(), 2U);
    EXPECT_EQ(restored.initial_positions()[0], first);
    EXPECT_EQ(restored.initial_positions()[1], second);
}
} // namespace
// ROCLIC
