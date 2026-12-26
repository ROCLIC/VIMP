// ROCLIC
#pragma once
#include "server/admission.hpp"
#include <mutex>
#include <chrono>
#include <filesystem>
#include <memory>
#include <set>
#include <sqlite3.h>
#include <stdexcept>
#include <string>
#include <thread>

namespace vimp {
class BanReader {
  public:
    using Names = AdmissionPolicy;
    BanReader(const std::filesystem::path &path, std::string scope)
        : file_(path.u8string()), scope_(std::move(scope)), snapshot_(read()),
          worker_([this](std::stop_token stop) {
              while (!stop.stop_requested()) {
                  std::this_thread::sleep_for(std::chrono::milliseconds(250));
                  try {
                      publish(read());
                  } catch (const std::runtime_error &) {
                      publish(nullptr);
                  }
              }
          }) {}
    auto snapshot() const {
        std::lock_guard lock(mutex_);
        return snapshot_;
    }

  private:
    std::shared_ptr<const Names> read() const {
        sqlite3 *raw = nullptr;
        const auto code = sqlite3_open_v2(reinterpret_cast<const char *>(file_.c_str()), &raw,
                                          SQLITE_OPEN_READONLY, nullptr);
        std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db(raw, sqlite3_close);
        if (code != SQLITE_OK)
            throw std::runtime_error("Cannot read moderation database");
        sqlite3_busy_timeout(raw, 100);
        sqlite3_db_config(raw, SQLITE_DBCONFIG_TRUSTED_SCHEMA, 0, nullptr);
        // ROCLIC
        const char *query =
            "SELECT 0,EXISTS(SELECT 1 FROM restricted_servers WHERE scope=?1) FROM servers WHERE id=?1 "
            "UNION ALL SELECT 1,player FROM player_bans WHERE scope=?1 AND expires>unixepoch() "
            "UNION ALL SELECT 2,player FROM player_allowlist WHERE scope=?1 ORDER BY 1 LIMIT 2050";
        sqlite3_stmt *statement = nullptr;
        const auto prepared = sqlite3_prepare_v2(raw, query, -1, &statement, nullptr);
        std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> stmt(statement, sqlite3_finalize);
        if (prepared != SQLITE_OK ||
            sqlite3_bind_text(statement, 1, scope_.c_str(), -1, SQLITE_STATIC) != SQLITE_OK)
            throw std::runtime_error("Cannot query moderation database");
        auto names = std::make_shared<Names>();
        if (sqlite3_step(statement) != SQLITE_ROW || sqlite3_column_int(statement, 0) != 0)
            throw std::runtime_error("Missing moderation scope");
        names->restricted = sqlite3_column_int(statement, 1) != 0;
        int result;
        while ((result = sqlite3_step(statement)) == SQLITE_ROW) {
            auto &entries = sqlite3_column_int(statement, 0) == 1 ? names->banned : names->allowed;
            const auto *text = sqlite3_column_text(statement, 1);
            const auto size = sqlite3_column_bytes(statement, 1);
            if (!text || size < 1 || size > 32 || entries.size() >= 1024)
                throw std::runtime_error("Invalid moderation record");
            entries.emplace(reinterpret_cast<const char *>(text), static_cast<std::size_t>(size));
        }
        if (result != SQLITE_DONE)
            throw std::runtime_error("Cannot load moderation records");
        return names;
    }
    std::u8string file_;
    std::string scope_;
    void publish(std::shared_ptr<const Names> next) {
        std::lock_guard lock(mutex_);
        if (!snapshot_ || !next || *snapshot_ != *next)
            snapshot_.swap(next);
    }
    mutable std::mutex mutex_;
    std::shared_ptr<const Names> snapshot_;
    std::jthread worker_;
};
} // namespace vimp
// ROCLIC
