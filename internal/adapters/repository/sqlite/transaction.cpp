#include "adapters/repository/sqlite/transaction.h"

#include "adapters/repository/errors.h"
#include "adapters/repository/sqlite/database.h"

namespace adapters::repository::sqlite {

Transaction::Transaction(Database &db) : db_(db) {
    db_.exec("BEGIN IMMEDIATE");
}

Transaction::~Transaction() {
    if (!done_) {
        try {
            db_.exec("ROLLBACK");
        } catch (const Error &) {
        }
    }
}

void Transaction::commit() {
    db_.exec("COMMIT");
    done_ = true;
}

}
