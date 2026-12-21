#include "adapters/repository/sqlite/statement.h"

#include "adapters/repository/sqlite/check.h"
#include "adapters/repository/sqlite/database.h"

#include <sqlite3.h>

namespace adapters::repository::sqlite {

Statement::Statement(const Database &db, const std::string &sql) : db_(db), sql_(sql) {
    check(sqlite3_prepare_v2(db.handle(), sql.c_str(), -1, &stmt_, nullptr),
          db.handle(),
          "prepare " + sql);
}

Statement::~Statement() {
    sqlite3_finalize(stmt_);
}

Statement &Statement::bind(int index, int64_t value) {
    check(sqlite3_bind_int64(stmt_, index, value), db_.handle(), "bind " + sql_);
    return *this;
}

Statement &Statement::bind(int index, const std::string &value) {
    check(sqlite3_bind_text(
                  stmt_, index, value.data(), static_cast<int>(value.size()), SQLITE_TRANSIENT),
          db_.handle(),
          "bind " + sql_);

    return *this;
}

bool Statement::step() {
    int code = sqlite3_step(stmt_);
    check(code, db_.handle(), "run " + sql_);

    return code == SQLITE_ROW;
}

int64_t Statement::integer(int column) const {
    return sqlite3_column_int64(stmt_, column);
}

std::string Statement::text(int column) const {
    const auto *data = reinterpret_cast<const char *>(sqlite3_column_text(stmt_, column));
    return data ? std::string(data, static_cast<std::size_t>(sqlite3_column_bytes(stmt_, column)))
                : std::string();
}

bool Statement::null(int column) const {
    return sqlite3_column_type(stmt_, column) == SQLITE_NULL;
}

}
