#include "adapters/repository/sqlite/database.h"

#include "adapters/repository/sqlite/check.h"
#include "adapters/repository/sqlite/statement.h"

#include <sqlite3.h>

namespace adapters::repository::sqlite {
namespace {

constexpr const char *kSchema[] = {
        R"sql(CREATE TABLE IF NOT EXISTS users (
  login TEXT PRIMARY KEY
))sql",
        R"sql(CREATE TABLE IF NOT EXISTS schedule (
  id         INTEGER PRIMARY KEY AUTOINCREMENT,
  sender     TEXT    NOT NULL,
  recipient  TEXT    NOT NULL,
  text       TEXT    NOT NULL,
  created_at INTEGER NOT NULL,
  deliver_at INTEGER NOT NULL
))sql",
        "CREATE INDEX IF NOT EXISTS schedule_due ON schedule (deliver_at, id)",
        "CREATE INDEX IF NOT EXISTS schedule_sender ON schedule (sender)",
        R"sql(CREATE TABLE IF NOT EXISTS mailbox (
  seq        INTEGER PRIMARY KEY AUTOINCREMENT,
  id         INTEGER NOT NULL,
  sender     TEXT    NOT NULL,
  recipient  TEXT    NOT NULL,
  text       TEXT    NOT NULL,
  created_at INTEGER NOT NULL,
  deliver_at INTEGER NOT NULL
))sql",
        "CREATE INDEX IF NOT EXISTS mailbox_recipient ON mailbox (recipient, seq)",
};

}

Database::Database(const std::string &path) : path_(path) {
    int code = sqlite3_open_v2(path.c_str(),
                               &db_,
                               SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_NOMUTEX,
                               nullptr);

    try {
        check(code, db_, "open " + path);
        check(sqlite3_busy_timeout(db_, 1000), db_, "set busy timeout");
        exec("PRAGMA journal_mode=WAL");
        exec("PRAGMA synchronous=FULL");
        migrate();
    } catch (...) {
        sqlite3_close(db_);
        throw;
    }
}

Database::~Database() {
    sqlite3_close(db_);
}

void Database::exec(const std::string &sql) {
    Statement(*this, sql).step();
}

void Database::migrate() {
    for (const char *sql : kSchema) {
        exec(sql);
    }
}

}
