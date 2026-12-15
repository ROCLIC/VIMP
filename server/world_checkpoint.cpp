// ROCLIC
#include "server/world_checkpoint.hpp"
#include <cmath>
#include <limits>
#include <memory>
#include <sqlite3.h>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace vimp {
namespace {
using Database = std::unique_ptr<sqlite3, decltype(&sqlite3_close)>;
using Statement = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;
constexpr char originalSchema[] =
    "CREATE TABLE vimp_world_v1("
    "key INTEGER PRIMARY KEY,kind INTEGER NOT NULL,state INTEGER NOT NULL,"
    "x REAL NOT NULL,y REAL NOT NULL,z REAL NOT NULL) STRICT";

constexpr char healthSchema[] =
    "CREATE TABLE vimp_world_v1("
    "key INTEGER PRIMARY KEY,kind INTEGER NOT NULL,state INTEGER NOT NULL,"
    "x REAL NOT NULL,y REAL NOT NULL,z REAL NOT NULL, health INTEGER NOT NULL DEFAULT 100) STRICT";

constexpr char schema[] =
    "CREATE TABLE vimp_world_v1("
    "key INTEGER PRIMARY KEY,kind INTEGER NOT NULL,state INTEGER NOT NULL,"
    "x REAL NOT NULL,y REAL NOT NULL,z REAL NOT NULL, health INTEGER NOT NULL DEFAULT 100,"
    " equipment INTEGER NOT NULL DEFAULT 0) STRICT";

enum class Layout { Original, Health, Current };

void check(int result) {
    if (result != SQLITE_OK)
        throw std::runtime_error(sqlite3_errstr(result));
}

Statement prepare(sqlite3 *db, const char *sql) {
    sqlite3_stmt *raw = nullptr;
    const int result = sqlite3_prepare_v2(db, sql, -1, &raw, nullptr);
    Statement stmt(raw, sqlite3_finalize);
    check(result);
    return stmt;
}

struct Checkpoint {
    Database db;
    Layout layout;
};

Checkpoint open_checkpoint(const std::filesystem::path &path, bool writing) {
    if (path.empty())
        throw std::invalid_argument("Empty checkpoint path");
    const auto utf8 = path.u8string();
    sqlite3 *raw = nullptr;
    const auto flags = writing ? SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE : SQLITE_OPEN_READONLY;
    const int result = sqlite3_open_v2(reinterpret_cast<const char *>(utf8.c_str()), &raw, flags, nullptr);
    Database db(raw, sqlite3_close);
    check(result);
    check(sqlite3_busy_timeout(raw, 150));
    check(sqlite3_exec(raw, writing ? "BEGIN IMMEDIATE" : "BEGIN", nullptr, nullptr, nullptr));
    auto tables = prepare(raw, "SELECT sql FROM main.sqlite_schema LIMIT 2");
    const int first = sqlite3_step(tables.get());
    if (first == SQLITE_DONE && writing) {
        check(sqlite3_exec(raw, schema, nullptr, nullptr, nullptr));
        return {std::move(db), Layout::Current};
    }
    if (first != SQLITE_ROW || sqlite3_column_type(tables.get(), 0) != SQLITE_TEXT)
        throw std::runtime_error("Missing world checkpoint schema");
    const auto *sql = reinterpret_cast<const char *>(sqlite3_column_text(tables.get(), 0));
    const auto length = static_cast<std::size_t>(sqlite3_column_bytes(tables.get(), 0));
    const bool original = sql && std::string_view(sql, length) == originalSchema;
    const bool withHealth = sql && std::string_view(sql, length) == healthSchema;
    if (!sql || (!original && !withHealth && std::string_view(sql, length) != schema) ||
        sqlite3_step(tables.get()) != SQLITE_DONE)
        throw std::runtime_error("Incompatible world checkpoint");
    if (original && writing)
        check(sqlite3_exec(raw, "ALTER TABLE vimp_world_v1 ADD COLUMN health INTEGER NOT NULL DEFAULT 100",
                           nullptr, nullptr, nullptr));
    if ((original || withHealth) && writing)
        check(sqlite3_exec(raw, "ALTER TABLE vimp_world_v1 ADD COLUMN equipment INTEGER NOT NULL DEFAULT 0",
                           nullptr, nullptr, nullptr));
    const auto layout = original ? Layout::Original : withHealth ? Layout::Health : Layout::Current;
    return {std::move(db), writing ? Layout::Current : layout};
}

void validate(const Entity &entity) {
    if (entity.kind < EntityKind::Object || entity.kind > last_entity_kind ||
        entity.kind == EntityKind::Player || entity.kind == EntityKind::Traffic ||
        !valid_state(entity.kind, entity.state) || !valid_status(entity.kind, entity.status))
        throw std::invalid_argument("Invalid persistent entity");
    for (const double v : {entity.position.x, entity.position.y, entity.position.z})
        if (!std::isfinite(v) || std::abs(v) > 1'000'000.0)
            throw std::invalid_argument("Invalid persistent position");
}
} // namespace

// ROCLIC
void save_checkpoint(const std::filesystem::path &path, const IGameAdapter &world,
                     const PersistentEntities &selected) {
    if (selected.size() > max_simulated_entities)
        throw std::invalid_argument("Too many persistent entities");
    std::map<EntityId, Entity> live;
    for (const auto &entity : world.entities())
        if (!entity.id || !live.emplace(entity.id, entity).second || live.size() > max_simulated_entities)
            throw std::invalid_argument("Invalid world inventory");
    auto db = open_checkpoint(path, true).db;
    // Closing the connection rolls back the transaction if any row fails.
    check(sqlite3_exec(db.get(), "DELETE FROM vimp_world_v1", nullptr, nullptr, nullptr));
    auto insert = prepare(db.get(), "INSERT INTO vimp_world_v1 VALUES(?,?,?,?,?,?,?,?)");
    for (const auto &[key, id] : selected) {
        auto node = live.extract(id);
        if (!key || node.empty() || world.is_temporary(id))
            throw std::invalid_argument("Missing, temporary or repeated persistent entity");
        const auto &entity = node.mapped();
        validate(entity);
        auto *stmt = insert.get();
        check(sqlite3_bind_int64(stmt, 1, key));
        check(sqlite3_bind_int(stmt, 2, static_cast<int>(entity.kind)));
        check(sqlite3_bind_int(stmt, 3, static_cast<int>(entity.state)));
        check(sqlite3_bind_double(stmt, 4, entity.position.x));
        check(sqlite3_bind_double(stmt, 5, entity.position.y));
        check(sqlite3_bind_double(stmt, 6, entity.position.z));
        check(sqlite3_bind_int(stmt, 7, entity.status.health));
        check(sqlite3_bind_int(stmt, 8, static_cast<int>(entity.status.equipment)));
        if (sqlite3_step(stmt) != SQLITE_DONE)
            throw std::runtime_error("Cannot write world checkpoint");
        check(sqlite3_reset(stmt));
    }
    check(sqlite3_exec(db.get(), "COMMIT", nullptr, nullptr, nullptr));
}

PersistentEntities restore_checkpoint(const std::filesystem::path &path, IStatefulGameAdapter &world) {
    auto [db, layout] = open_checkpoint(path, false);
    const auto *select = "SELECT key,kind,state,x,y,z,health,equipment FROM vimp_world_v1 ORDER BY key";
    if (layout == Layout::Original)
        select = "SELECT key,kind,state,x,y,z,100,0 FROM vimp_world_v1 ORDER BY key";
    else if (layout == Layout::Health)
        select = "SELECT key,kind,state,x,y,z,health,0 FROM vimp_world_v1 ORDER BY key";
    auto query = prepare(db.get(), select);
    auto *stmt = query.get();
    PersistentEntities restored;
    try {
        for (;;) {
            const int result = sqlite3_step(stmt);
            if (result == SQLITE_DONE)
                break;
            if (result != SQLITE_ROW || restored.size() >= max_simulated_entities)
                throw std::runtime_error("Invalid world checkpoint length");
            const auto key = sqlite3_column_int64(stmt, 0);
            const auto kind = sqlite3_column_int64(stmt, 1);
            const auto state = sqlite3_column_int64(stmt, 2);
            const auto health = sqlite3_column_int64(stmt, 6);
            const auto gear = sqlite3_column_int64(stmt, 7);
            if (gear < 0 || gear > static_cast<int>(Equipment::BackpackAndRadio))
                throw std::runtime_error("Invalid persisted equipment");
            if (health < 0 || health > 100 || key <= 0 || key > std::numeric_limits<std::uint32_t>::max() ||
                kind < 0 || kind > 255 || state < 0 || state > 255)
                throw std::runtime_error("Invalid world checkpoint row");
            Entity entry{0, {sqlite3_column_double(stmt, 3), sqlite3_column_double(stmt, 4),
                                   sqlite3_column_double(stmt, 5)},
                               static_cast<EntityKind>(kind), static_cast<EntityState>(state)};
            entry.status.health = static_cast<std::uint8_t>(health);
            entry.status.equipment = static_cast<Equipment>(gear);
            validate(entry);
            auto &slot = restored[static_cast<std::uint32_t>(key)];
            const auto id = world.spawn_entity(entry.position, entry.kind);
            if (!id)
                throw std::runtime_error("World cannot hold checkpoint");
            slot = *id;
            if (gear && !world.set_equipment(slot, entry.status.equipment))
                throw std::runtime_error("World rejected persisted equipment");
            if (health != 100 && !world.set_health(slot, static_cast<int>(health)))
                throw std::runtime_error("World rejected persisted health");
            if (entry.state != EntityState::Idle && !world.set_state(slot, entry.state))
                throw std::runtime_error("World rejected persisted activity");
        }
    } catch (...) {
        for (const auto &[key, id] : restored)
            if (id)
                world.despawn_entity(id);
        throw;
    }
    return restored;
}
} // namespace vimp
// ROCLIC
