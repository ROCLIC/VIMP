// ROCLIC
#include "engine/resources/resource_database.hpp"
#include "engine/resources/storage_codec.hpp"
#include <libpq-fe.h>
#include <cstdlib>
#include <stdexcept>

namespace vimp {
namespace {
class PostgresAdapter final : public TransactionalAdapter {
    using Connection = std::unique_ptr<PGconn, decltype(&PQfinish)>;
    using Reply = std::unique_ptr<PGresult, decltype(&PQclear)>;
    Connection connection_{nullptr, PQfinish};

    Reply query(const char *sql, std::initializer_list<const char *> params = {}) {
        Reply reply(PQexecParams(connection_.get(), sql, static_cast<int>(params.size()),
                                 nullptr, params.begin(), nullptr, nullptr, 0), PQclear);
        if (!reply || (PQresultStatus(reply.get()) != PGRES_COMMAND_OK &&
                       PQresultStatus(reply.get()) != PGRES_TUPLES_OK))
            throw std::runtime_error("PostgreSQL operation failed");
        return reply;
    }

  public:
    PostgresAdapter() {
        const char *database = std::getenv("PGDATABASE");
        if (!database || !*database)
            throw std::runtime_error("Missing PGDATABASE");
        const char *names[] = {"dbname", "connect_timeout", "application_name", nullptr};
        const char *values[] = {database, "3", "vimp-storage", nullptr};
        connection_.reset(PQconnectdbParams(names, values, 0));
        if (!connection_ || PQstatus(connection_.get()) != CONNECTION_OK)
            throw std::runtime_error("PostgreSQL connection failed");
        query("SET search_path = pg_catalog");
        query("SET statement_timeout = 3000");
        query("CREATE TABLE IF NOT EXISTS public.vimp_resource_values("
              "resource varchar(32) NOT NULL, item varchar(32) NOT NULL, "
              "payload varchar(257) NOT NULL, PRIMARY KEY(resource,item))");
    }

    void begin() override { query("BEGIN ISOLATION LEVEL READ COMMITTED"); }
    void finish(bool commit) override { query(commit ? "COMMIT" : "ROLLBACK"); }

    // ROCLIC
    void execute(StorageOperation operation, const std::string &key,
                 const std::optional<ResourceSetting> &value, StorageResult &result) override {
        const auto name = result.resource.c_str();
        if (operation == StorageOperation::Get) {
            auto reply = query("SELECT payload FROM public.vimp_resource_values WHERE resource=$1 AND item=$2",
                               {name, key.c_str()});
            if (PQntuples(reply.get()) == 0) {
                result.status = "missing";
                return;
            }
            result.value = storage::unpack(PQgetvalue(reply.get(), 0, 0));
            result.status = "ok";
            return;
        }
        if (operation == StorageOperation::Erase) {
            auto reply = query("DELETE FROM public.vimp_resource_values WHERE resource=$1 AND item=$2",
                               {name, key.c_str()});
            result.status = std::string_view(PQcmdTuples(reply.get())) == "1" ? "removed" : "missing";
            return;
        }
        const auto encoded = storage::pack(value.value());
        if (!transactionActive_)
            begin();
        // A failing command discards the connection and rolls back uncommitted writes.
        query("SELECT pg_advisory_xact_lock(1447644496,hashtext($1))", {name});
        auto reply = query("INSERT INTO public.vimp_resource_values(resource,item,payload) "
                           "SELECT $1::varchar,$2::varchar,$3::varchar WHERE "
                           "EXISTS(SELECT 1 FROM public.vimp_resource_values WHERE resource=$1 AND item=$2) "
                           "OR (SELECT count(*) FROM public.vimp_resource_values WHERE resource=$1)<128 "
                           "ON CONFLICT(resource,item) DO UPDATE SET payload=excluded.payload",
                           {name, key.c_str(), encoded.c_str()});
        if (!transactionActive_)
            finish(true);
        result.status = std::string_view(PQcmdTuples(reply.get())) == "1" ? "stored" : "quota";
    }
};
} // namespace

StorageFactory postgres_storage() {
    return [] { return std::make_unique<PostgresAdapter>(); };
}
} // namespace vimp
// ROCLIC
