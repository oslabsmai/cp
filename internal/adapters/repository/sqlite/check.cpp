#include "adapters/repository/sqlite/check.h"

#include "adapters/repository/errors.h"

#include <sqlite3.h>

namespace adapters::repository::sqlite {

void check(int code, sqlite3 *db, const std::string &op) {
    if (code == SQLITE_OK || code == SQLITE_ROW || code == SQLITE_DONE) {
        return;
    }

    std::string what = op + ": " + (db ? sqlite3_errmsg(db) : sqlite3_errstr(code));
    int primary = code & 0xff;

    if (primary == SQLITE_CORRUPT || primary == SQLITE_NOTADB) {
        throw CorruptedError(what);
    }

    throw UnavailableError(what);
}

}
