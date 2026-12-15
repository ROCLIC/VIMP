// ROCLIC
#include "server/vehicle_position_store.hpp"
#include "engine/protocol/protocol.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <type_traits>
#include <memory>
#include <sqlite3.h>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace vimp {
namespace {
constexpr int vehicle_database_id = 0x56464C54; // VFLT
constexpr int schema_version = 2;
constexpr int database_timeout_ms = 150;
constexpr double max_coordinate = protocol::max_position_mm / 1000.0;
static_assert(max_coordinate == 1'000'000.0 && VehiclePositionStore::max_slots == 32);

constexpr char vehicle_schema[] =
    "CREATE TABLE vehicle_positions("
    "slot INTEGER PRIMARY KEY CHECK(slot BETWEEN 1 AND 32),"
    "x REAL NOT NULL CHECK(x BETWEEN -1000000.0 AND 1000000.0),"
    "y REAL NOT NULL CHECK(y BETWEEN -1000000.0 AND 1000000.0),"
    "z REAL NOT NULL CHECK(z BETWEEN -1000000.0 AND 1000000.0)) STRICT";

constexpr char state_schema[] =
    "CREATE TABLE vehicle_state(slot INTEGER PRIMARY KEY CHECK(slot BETWEEN 1 AND 32),"
    "yaw INTEGER NOT NULL,pitch INTEGER NOT NULL,roll INTEGER NOT NULL,speed INTEGER NOT NULL,"
    "running INTEGER NOT NULL,fuel INTEGER NOT NULL,damage INTEGER NOT NULL,doors INTEGER NOT NULL,"
    "windows INTEGER NOT NULL,lights INTEGER NOT NULL,wheels INTEGER NOT NULL,parts INTEGER NOT NULL,"
    "paint INTEGER NOT NULL,finish INTEGER NOT NULL) STRICT";

std::array<int, 14> state_values(const VehicleState &state) {
    return {state.yaw, state.pitch, state.roll, state.speedCmPerSec, state.engineOn, state.fuelMl,
            state.damage, state.openDoors, state.openWindows, state.lights, state.damagedWheels,
            state.components, static_cast<int>(state.paintRgb), state.finish};
}

using Connection = std::unique_ptr<sqlite3, decltype(&sqlite3_close)>;
using Statement = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

void require_sqlite(sqlite3 *db, int result, int expected, const char *operation) {
    if (result != expected) {
        const auto *detail = db ? sqlite3_errmsg(db) : sqlite3_errstr(result);
        throw std::runtime_error(std::string(operation) + ": " + detail);
    }
}

void execute(sqlite3 *db, const char *sql, const char *operation) {
    require_sqlite(db, sqlite3_exec(db, sql, nullptr, nullptr, nullptr), SQLITE_OK, operation);
}

Statement prepare(sqlite3 *db, const char *sql, const char *operation) {
    sqlite3_stmt *raw = nullptr;
    const int result = sqlite3_prepare_v2(db, sql, -1, &raw, nullptr);
    Statement statement(raw, sqlite3_finalize);
    require_sqlite(db, result, SQLITE_OK, operation);
    return statement;
}

class Transaction {
public:
    explicit Transaction(sqlite3 *db) : db_(db) {
        execute(db_, "BEGIN IMMEDIATE", "could not start vehicle database transaction");
    }

    ~Transaction() {
        if (!committed_)
            sqlite3_exec(db_, "ROLLBACK", nullptr, nullptr, nullptr);
    }

    Transaction(const Transaction &) = delete;
    Transaction &operator=(const Transaction &) = delete;

    void commit() {
        execute(db_, "COMMIT", "could not commit vehicle database transaction");
        committed_ = true;
    }

private:
    sqlite3 *db_;
    bool committed_ = false;
};

int read_metadata(sqlite3 *db, const char *sql) {
    constexpr auto operation = "could not read vehicle database metadata";
    const auto statement = prepare(db, sql, operation);
    require_sqlite(db, sqlite3_step(statement.get()), SQLITE_ROW, operation);
    const int result = sqlite3_column_int(statement.get(), 0);
    require_sqlite(db, sqlite3_step(statement.get()), SQLITE_DONE, operation);
    return result;
}

void initialize_schema(sqlite3 *db) {
    const int applicationId = read_metadata(db, "PRAGMA main.application_id");
    const int version = read_metadata(db, "PRAGMA main.user_version");
    constexpr auto operation = "could not read vehicle database schema";
    const auto statement = prepare(db, "SELECT sql FROM main.sqlite_schema ORDER BY name LIMIT 3", operation);
    const int first = sqlite3_step(statement.get());

    if (applicationId == 0 && version == 0 && first == SQLITE_DONE) {
        execute(db, vehicle_schema, "could not create vehicle database schema");
        execute(db, state_schema, operation);
        const auto applicationSql = "PRAGMA main.application_id=" + std::to_string(vehicle_database_id);
        const auto versionSql = "PRAGMA main.user_version=" + std::to_string(schema_version);
        execute(db, applicationSql.c_str(), "could not set vehicle database application ID");
        execute(db, versionSql.c_str(), "could not set vehicle database schema version");
        return;
    }

    if (first != SQLITE_DONE)
        require_sqlite(db, first, SQLITE_ROW, operation);
    if (applicationId != vehicle_database_id || (version != 1 && version != schema_version))
        throw std::runtime_error("vehicle database application ID or schema version is unsupported");
    const auto matches = [&](std::string_view expected) {
        if (sqlite3_column_type(statement.get(), 0) != SQLITE_TEXT)
            return false;
        const auto *sql = reinterpret_cast<const char *>(sqlite3_column_text(statement.get(), 0));
        const auto length = static_cast<std::size_t>(sqlite3_column_bytes(statement.get(), 0));
        return sql && std::string_view(sql, length) == expected;
    };
    if (first != SQLITE_ROW || !matches(vehicle_schema) ||
        (version == schema_version && (sqlite3_step(statement.get()) != SQLITE_ROW || !matches(state_schema))) ||
        sqlite3_step(statement.get()) != SQLITE_DONE)
        throw std::runtime_error("vehicle database schema is invalid");
    if (version == 1) {
        execute(db, state_schema, operation);
        execute(db, "PRAGMA main.user_version=2", operation);
    }
}

bool valid_position(const Position &position) {
    const auto valid = [](double value) { return std::isfinite(value) && std::abs(value) <= max_coordinate; };
    return valid(position.x) && valid(position.y) && valid(position.z);
}

double read_coordinate(sqlite3_stmt *statement, int column) {
    const int type = sqlite3_column_type(statement, column);
    if (type != SQLITE_FLOAT && type != SQLITE_INTEGER)
        throw std::runtime_error("vehicle database coordinate is invalid");
    return sqlite3_column_double(statement, column);
}

// ROCLIC
void read_positions(sqlite3 *db, std::span<std::optional<Position>> positions) {
    constexpr auto operation = "could not read vehicle positions";
    const auto statement = prepare(db, "SELECT slot,x,y,z FROM main.vehicle_positions ORDER BY slot",
                                   operation);
    sqlite3_int64 previousSlot = 0;
    int result = sqlite3_step(statement.get());
    while (result == SQLITE_ROW) {
        const auto slot = sqlite3_column_int64(statement.get(), 0);
        if (sqlite3_column_type(statement.get(), 0) != SQLITE_INTEGER || slot <= previousSlot ||
            slot > static_cast<sqlite3_int64>(VehiclePositionStore::max_slots))
            throw std::runtime_error("vehicle database slot is invalid");
        const Position position{read_coordinate(statement.get(), 1), read_coordinate(statement.get(), 2),
                                read_coordinate(statement.get(), 3)};
        if (!valid_position(position))
            throw std::runtime_error("vehicle database coordinate is out of range");
        if (slot <= static_cast<sqlite3_int64>(positions.size()))
            positions[static_cast<std::size_t>(slot - 1)] = position;
        previousSlot = slot;
        result = sqlite3_step(statement.get());
    }
    require_sqlite(db, result, SQLITE_DONE, operation);
}

void read_states(sqlite3 *db, std::span<VehicleState> states) {
    constexpr auto operation = "could not read vehicle state";
    const auto query = prepare(db, "SELECT s.*,p.slot FROM vehicle_state s "
                                   "LEFT JOIN vehicle_positions p ON p.slot=s.slot", operation);
    auto *row = query.get();
    int result;
    while ((result = sqlite3_step(row)) == SQLITE_ROW) {
        const auto slot = sqlite3_column_int64(row, 0);
        if (slot < 1 || slot > 32 || sqlite3_column_type(row, 15) != SQLITE_INTEGER)
            throw std::runtime_error("vehicle state has no valid slot");
        VehicleState state;
        int index = 1;
        const auto load = [&](auto &field) {
            const auto value = sqlite3_column_int64(row, index);
            using T = std::remove_reference_t<decltype(field)>;
            if (sqlite3_column_type(row, index++) != SQLITE_INTEGER || value < 0 ||
                value > static_cast<sqlite3_int64>(std::numeric_limits<T>::max()))
                throw std::runtime_error("vehicle state field out of range");
            field = static_cast<T>(value);
        };
        load(state.yaw);
        load(state.pitch);
        load(state.roll);
        load(state.speedCmPerSec);
        load(state.engineOn);
        load(state.fuelMl);
        load(state.damage);
        load(state.openDoors);
        load(state.openWindows);
        load(state.lights);
        load(state.damagedWheels);
        load(state.components);
        load(state.paintRgb);
        load(state.finish);
        if (!valid_vehicle(EntityKind::Vehicle, state))
            throw std::runtime_error("invalid vehicle state");
        if (static_cast<std::size_t>(slot) <= states.size())
            states[static_cast<std::size_t>(slot - 1)] = state;
    }
    require_sqlite(db, result, SQLITE_DONE, operation);
}

Connection open_database(const std::filesystem::path &path,
                         std::span<std::optional<Position>> positions, std::span<VehicleState> states) {
    const auto utf8 = std::filesystem::absolute(path).u8string();
    sqlite3 *raw = nullptr;
    const int result = sqlite3_open_v2(reinterpret_cast<const char *>(utf8.c_str()), &raw,
                                       SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX,
                                       nullptr);
    Connection db(raw, sqlite3_close);
    require_sqlite(db.get(), result, SQLITE_OK, "could not open vehicle database");
    require_sqlite(db.get(), sqlite3_busy_timeout(db.get(), database_timeout_ms), SQLITE_OK,
                   "could not set vehicle database lock timeout");
    execute(db.get(), "PRAGMA trusted_schema=OFF", "could not configure vehicle database");

    Transaction transaction(db.get());
    initialize_schema(db.get());
    read_positions(db.get(), positions);
    read_states(db.get(), states);
    transaction.commit();
    return db;
}

void write_positions(sqlite3 *db, std::span<const Position> positions, std::span<const VehicleState> states) {
    constexpr auto operation = "could not save vehicle positions";
    Transaction transaction(db);
    const auto statement = prepare(db,
        "INSERT INTO main.vehicle_positions(slot,x,y,z) VALUES(?1,?2,?3,?4) "
        "ON CONFLICT(slot) DO UPDATE SET x=excluded.x,y=excluded.y,z=excluded.z", operation);
    const auto details = prepare(db,
        "INSERT INTO vehicle_state VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?) ON CONFLICT(slot) DO UPDATE SET "
        "yaw=excluded.yaw,pitch=excluded.pitch,roll=excluded.roll,speed=excluded.speed,running=excluded.running,"
        "fuel=excluded.fuel,damage=excluded.damage,doors=excluded.doors,windows=excluded.windows,"
        "lights=excluded.lights,wheels=excluded.wheels,parts=excluded.parts,paint=excluded.paint,"
        "finish=excluded.finish", operation);
    for (std::size_t index = 0; index < positions.size(); ++index) {
        const auto &position = positions[index];
        require_sqlite(db, sqlite3_bind_int(statement.get(), 1, static_cast<int>(index + 1)), SQLITE_OK,
                       operation);
        require_sqlite(db, sqlite3_bind_double(statement.get(), 2, position.x), SQLITE_OK, operation);
        require_sqlite(db, sqlite3_bind_double(statement.get(), 3, position.y), SQLITE_OK, operation);
        require_sqlite(db, sqlite3_bind_double(statement.get(), 4, position.z), SQLITE_OK, operation);
        require_sqlite(db, sqlite3_step(statement.get()), SQLITE_DONE, operation);
        require_sqlite(db, sqlite3_reset(statement.get()), SQLITE_OK, operation);
        if (!states.empty()) {
            auto *row = details.get();
            require_sqlite(db, sqlite3_bind_int(row, 1, static_cast<int>(index + 1)), SQLITE_OK, operation);
            int column = 2;
            for (int value : state_values(states[index]))
                require_sqlite(db, sqlite3_bind_int(row, column++, value), SQLITE_OK, operation);
            require_sqlite(db, sqlite3_step(row), SQLITE_DONE, operation);
            require_sqlite(db, sqlite3_reset(row), SQLITE_OK, operation);
        }
    }
    transaction.commit();
}
} // namespace

VehiclePositionStore::VehiclePositionStore(const std::filesystem::path &path, std::size_t vehicleCount) {
    if (path.empty() || vehicleCount == 0 || vehicleCount > max_slots)
        throw std::invalid_argument("vehicle database requires a file and 1 to 32 slots");
    initialPositions_.resize(vehicleCount);
    initialStates_.resize(vehicleCount);
    auto db = open_database(path, initialPositions_, initialStates_);
    worker_ = std::thread([this, db = std::move(db)] { run(db.get()); });
}

VehiclePositionStore::~VehiclePositionStore() {
    stop_and_join();
}

std::span<const std::optional<Position>> VehiclePositionStore::initial_positions() const noexcept {
    return initialPositions_;
}

void VehiclePositionStore::submit(std::vector<Position> positions) {
    submit(std::move(positions), {});
}

void VehiclePositionStore::submit(std::vector<Position> positions, std::vector<VehicleState> states) {
    if (!states.empty() && (states.size() != positions.size() ||
        !std::ranges::all_of(states, [](const VehicleState &s) { return valid_vehicle(EntityKind::Vehicle, s); })))
        throw std::invalid_argument("invalid fleet state");
    Snapshot snapshot{std::move(positions), std::move(states)};
    if (snapshot.positions.size() != initialPositions_.size() ||
        !std::ranges::all_of(snapshot.positions, valid_position))
        throw std::invalid_argument("vehicle position snapshot size or coordinates are invalid");
    {
        std::lock_guard lock(mutex_);
        if (closing_)
            throw std::logic_error("vehicle position store is closed");
        if (pending_ && snapshot.states.empty())
            snapshot.states = pending_->states;
        if (pending_ && *pending_ == snapshot)
            return;
        pending_ = std::move(snapshot);
    }
    ready_.notify_one();
}

std::optional<std::string> VehiclePositionStore::take_error() {
    std::exception_ptr error;
    {
        std::lock_guard lock(mutex_);
        error = std::exchange(pendingError_, {});
    }
    if (!error)
        return std::nullopt;
    try {
        std::rethrow_exception(error);
    } catch (const std::exception &exception) {
        return exception.what();
    } catch (...) {
        return "could not save vehicle positions";
    }
}

void VehiclePositionStore::finish() {
    stop_and_join();
    if (failedSave_)
        std::rethrow_exception(failedSave_);
}

void VehiclePositionStore::stop_and_join() {
    std::lock_guard joinLock(joinMutex_);
    {
        std::lock_guard lock(mutex_);
        closing_ = true;
    }
    ready_.notify_one();
    if (worker_.joinable())
        worker_.join();
}

void VehiclePositionStore::run(sqlite3 *db) {
    std::optional<Snapshot> saved;
    for (;;) {
        Snapshot snapshot;
        {
            std::unique_lock lock(mutex_);
            ready_.wait(lock, [&] { return closing_ || pending_.has_value(); });
            if (!pending_)
                return;
            snapshot = std::move(*pending_);
            pending_.reset();
        }
        try {
            const bool unchanged = saved ? *saved == snapshot :
                (snapshot.states.empty() || snapshot.states == initialStates_) &&
                std::ranges::equal(snapshot.positions, initialPositions_,
                    [](const Position &position, const std::optional<Position> &initial) {
                        return initial && position == *initial;
                    });
            if (!unchanged) {
                write_positions(db, snapshot.positions, snapshot.states);
                saved = std::move(snapshot);
            }
            failedSave_ = {};
        } catch (...) {
            failedSave_ = std::current_exception();
            std::lock_guard lock(mutex_);
            pendingError_ = failedSave_;
        }
    }
}
} // namespace vimp
// ROCLIC
