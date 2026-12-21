// ROCLIC
#pragma once
#include <sqlite3.h>
#include <memory>

namespace vimp::storage {
inline bool ensure_schema(sqlite3 *db) {
    const auto run = [&](const char *sql) {
        return sqlite3_exec(db, sql, nullptr, nullptr, nullptr) == SQLITE_OK;
    };
    const auto version = [&]() -> int {
        sqlite3_stmt *raw = nullptr;
        const auto code = sqlite3_prepare_v2(db,
            "SELECT version FROM vimp_storage_schema WHERE module='resources'", -1, &raw, nullptr);
        std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> statement(raw, sqlite3_finalize);
        if (code != SQLITE_OK)
            return -1;
        const int state = sqlite3_step(raw);
        if (state == SQLITE_DONE)
            return 0;
        if (state != SQLITE_ROW || sqlite3_column_type(raw, 0) != SQLITE_INTEGER ||
            sqlite3_column_int64(raw, 0) != 1 || sqlite3_step(raw) != SQLITE_DONE)
            return -1;
        return 1;
    };
    if (!run("PRAGMA trusted_schema=OFF; PRAGMA max_page_count=1024;"))
        return false;
    if (version() == 1)
        return run("SELECT resource,key,value FROM resource_values LIMIT 0;"
                   "SELECT resource,revision FROM vimp_resource_revisions LIMIT 0;");

    // ROCLIC
    if (!run("BEGIN IMMEDIATE"))
        return false;
    bool valid = run("CREATE TABLE IF NOT EXISTS vimp_storage_schema("
                     "module TEXT PRIMARY KEY,version INTEGER NOT NULL) WITHOUT ROWID;");
    const int current = valid ? version() : -1;
    if (current == 0) {
        valid = run(R"sql(
            CREATE TABLE IF NOT EXISTS resource_values(
                resource TEXT NOT NULL, key TEXT NOT NULL, value BLOB NOT NULL,
                PRIMARY KEY(resource,key)
            ) WITHOUT ROWID;
            CREATE TABLE vimp_resource_revisions(
                resource TEXT PRIMARY KEY, revision INTEGER NOT NULL CHECK(revision>=1)
            ) WITHOUT ROWID;
            INSERT INTO vimp_resource_revisions SELECT resource,count(*) FROM resource_values GROUP BY resource;
            CREATE TRIGGER vimp_insert AFTER INSERT ON resource_values BEGIN
                INSERT INTO vimp_resource_revisions VALUES(NEW.resource,1)
                ON CONFLICT(resource) DO UPDATE SET revision=revision+1;
            END;
            CREATE TRIGGER vimp_update AFTER UPDATE ON resource_values BEGIN
                UPDATE vimp_resource_revisions SET revision=revision+1 WHERE resource=OLD.resource;
                INSERT INTO vimp_resource_revisions SELECT NEW.resource,1 WHERE NEW.resource<>OLD.resource
                ON CONFLICT(resource) DO UPDATE SET revision=revision+1;
            END;
            CREATE TRIGGER vimp_erase AFTER DELETE ON resource_values BEGIN
                UPDATE vimp_resource_revisions SET revision=revision+1 WHERE resource=OLD.resource;
            END;
            SELECT resource,key,value FROM resource_values LIMIT 0;
            INSERT INTO vimp_storage_schema VALUES('resources',1);
        )sql");
    } else {
        valid = current == 1;
    }
    if (valid && run("COMMIT"))
        return true;
    run("ROLLBACK");
    return false;
}
} // namespace vimp::storage
// ROCLIC
