#include "adapters/repository/sqlite/message_row.h"

#include "adapters/repository/sqlite/statement.h"

namespace adapters::repository::sqlite {

models::Message readMessage(const Statement &row) {
    return models::Message{static_cast<uint32_t>(row.integer(0)),
                           row.text(1),
                           row.text(2),
                           row.text(3),
                           row.integer(4),
                           row.integer(5)};
}

void bindMessage(Statement &statement, int first, const models::Message &message) {
    statement.bind(first, message.from)
            .bind(first + 1, message.to)
            .bind(first + 2, message.text)
            .bind(first + 3, message.createdAt)
            .bind(first + 4, message.deliverAt);
}

}
