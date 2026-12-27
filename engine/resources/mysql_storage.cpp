// ROCLIC
#include "engine/resources/resource_database.hpp"
#include "engine/resources/storage_codec.hpp"
#include <mysql.h>
#include <array>
#include <cstdlib>
#include <stdexcept>

namespace vimp {
namespace {
using Statement = std::unique_ptr<MYSQL_STMT, decltype(&mysql_stmt_close)>;
using Connection = std::unique_ptr<MYSQL, decltype(&mysql_close)>;

void require_sql(bool ok) {
    if (!ok)
        throw std::runtime_error("Resource SQL operation failed");
}

class MysqlAdapter final : public TransactionalAdapter {
    Connection db_{mysql_init(nullptr), mysql_close};

    void command(const char *sql) {
        require_sql(mysql_query(db_.get(), sql) == 0);
    }

    std::map<std::string, Statement, std::less<>> prepared_;

    MYSQL_STMT *run(std::string_view sql, std::initializer_list<std::string_view> args) {
        auto entry = prepared_.find(sql);
        if (entry == prepared_.end()) {
            Statement statement(mysql_stmt_init(db_.get()), mysql_stmt_close);
            require_sql(statement && mysql_stmt_prepare(statement.get(), sql.data(),
                                                         static_cast<unsigned long>(sql.size())) == 0);
            entry = prepared_.emplace(std::string(sql), std::move(statement)).first;
            ++preparedCount_;
        }
        auto *stmt = entry->second.get();
        require_sql(mysql_stmt_reset(stmt) == 0);
        std::array<MYSQL_BIND, 4> bindings{};
        std::array<unsigned long, 4> sizes{};
        require_sql(args.size() <= bindings.size() && mysql_stmt_param_count(stmt) == args.size());
        std::size_t i = 0;
        for (const auto arg : args) {
            sizes[i] = static_cast<unsigned long>(arg.size());
            bindings[i].buffer_type = MYSQL_TYPE_STRING;
            bindings[i].buffer = const_cast<char *>(arg.data());
            bindings[i].buffer_length = sizes[i];
            bindings[i].length = &sizes[i];
            ++i;
        }
        require_sql(mysql_stmt_bind_param(stmt, bindings.data()) == 0 && mysql_stmt_execute(stmt) == 0);
        return stmt;
    }

    static std::optional<std::string> scalar(MYSQL_STMT *stmt) {
        struct Release {
            MYSQL_STMT *statement;
            ~Release() { mysql_stmt_free_result(statement); }
        } release{stmt};
        std::array<char, 258> bytes{};
        MYSQL_BIND output{};
        unsigned long length = 0;
        my_bool nullValue = 0;
        output.buffer_type = MYSQL_TYPE_STRING;
        output.buffer = bytes.data();
        output.buffer_length = static_cast<unsigned long>(bytes.size());
        output.length = &length;
        output.is_null = &nullValue;
        require_sql(mysql_stmt_field_count(stmt) == 1 &&
                    mysql_stmt_bind_result(stmt, &output) == 0);
        const auto status = mysql_stmt_fetch(stmt);
        if (status == MYSQL_NO_DATA)
            return {};
        require_sql(status == 0 && !nullValue && length <= 257);
        return std::string(bytes.data(), length);
    }

  public:
    explicit MysqlAdapter(bool maria) {
        const char *file = std::getenv(maria ? "VIMP_MARIADB_FILE" : "VIMP_MYSQL_FILE");
        constexpr unsigned timeout = 3;
        const my_bool reconnect = 0;
        require_sql(db_ && file && std::filesystem::path(file).is_absolute() &&
                    std::filesystem::is_regular_file(file) &&
                    !mysql_options(db_.get(), MYSQL_READ_DEFAULT_FILE, file) &&
                    !mysql_options(db_.get(), MYSQL_OPT_RECONNECT, &reconnect) &&
                    !mysql_options(db_.get(), MYSQL_OPT_CONNECT_TIMEOUT, &timeout) &&
                    !mysql_options(db_.get(), MYSQL_OPT_READ_TIMEOUT, &timeout) &&
                    !mysql_options(db_.get(), MYSQL_OPT_WRITE_TIMEOUT, &timeout));
        require_sql(mysql_real_connect(db_.get(), nullptr, nullptr, nullptr, nullptr, 0, nullptr, 0));
        const std::string_view version = mysql_get_server_info(db_.get());
        require_sql((version.find("MariaDB") != std::string_view::npos) == maria);
        command("SET SESSION innodb_lock_wait_timeout=2");
        command("CREATE TABLE IF NOT EXISTS vimp_storage_schema("
                "module VARBINARY(32) PRIMARY KEY,version INTEGER NOT NULL) ENGINE=InnoDB");
        command("INSERT IGNORE INTO vimp_storage_schema VALUES('resources',1)");
        if (scalar(run("SELECT version FROM vimp_storage_schema WHERE module=?", {"resources"})) != "1")
            throw StorageSchemaError();
        command("CREATE TABLE IF NOT EXISTS vimp_resource_values("
                "resource VARBINARY(32) NOT NULL,item VARBINARY(32) NOT NULL,"
                "payload VARBINARY(257) NOT NULL, PRIMARY KEY(resource,item)) ENGINE=InnoDB");
        command("CREATE TABLE IF NOT EXISTS vimp_resource_locks("
                "resource VARBINARY(32) PRIMARY KEY) ENGINE=InnoDB");
    }

    void begin() override { command("START TRANSACTION"); }
    void finish(bool commit) override { command(commit ? "COMMIT" : "ROLLBACK"); }

    // ROCLIC
    void execute(StorageOperation operation, const std::string &key,
                 const std::optional<ResourceSetting> &value, StorageResult &result) override {
        const auto &name = result.resource;
        if (operation == StorageOperation::Get) {
            if (transactionActive_)
                run("INSERT INTO vimp_resource_locks(resource) VALUES(?) "
                    "ON DUPLICATE KEY UPDATE resource=?", {name, name});
            const auto payload = scalar(run(transactionActive_
                ? "SELECT payload FROM vimp_resource_values WHERE resource=? AND item=? FOR UPDATE"
                : "SELECT payload FROM vimp_resource_values WHERE resource=? AND item=?", {name, key}));
            if (payload)
                result.value = storage::unpack(*payload);
            result.status = payload ? "ok" : "missing";
            return;
        }
        if (operation == StorageOperation::Erase) {
            auto stmt = run("DELETE FROM vimp_resource_values WHERE resource=? AND item=?", {name, key});
            result.status = mysql_stmt_affected_rows(stmt) ? "removed" : "missing";
            return;
        }
        const auto encoded = storage::pack(value.value());
        if (!transactionActive_)
            begin();
        // Serialize quota checks for this resource, including its first insert.
        run("INSERT INTO vimp_resource_locks(resource) VALUES(?) "
            "ON DUPLICATE KEY UPDATE resource=?", {name, name});
        const auto allowed = scalar(run(
            "SELECT EXISTS(SELECT 1 FROM vimp_resource_values WHERE resource=? AND item=?) "
            "OR (SELECT COUNT(*) FROM vimp_resource_values WHERE resource=?)<128",
            {name, key, name}));
        require_sql(allowed && (*allowed == "0" || *allowed == "1"));
        if (*allowed == "1")
            run("INSERT INTO vimp_resource_values(resource,item,payload) VALUES(?,?,?) "
                "ON DUPLICATE KEY UPDATE payload=?", {name, key, encoded, encoded});
        if (!transactionActive_)
            finish(true);
        result.status = *allowed == "1" ? "stored" : "quota";
    }
};
} // namespace

StorageFactory mysql_storage() {
    return [] { return std::make_unique<MysqlAdapter>(false); };
}

StorageFactory mariadb_storage() {
    return [] { return std::make_unique<MysqlAdapter>(true); };
}
} // namespace vimp
// ROCLIC
