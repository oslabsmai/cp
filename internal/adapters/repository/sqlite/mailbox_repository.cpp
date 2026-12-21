#include "adapters/repository/sqlite/mailbox_repository.h"

#include "adapters/repository/sqlite/message_row.h"
#include "adapters/repository/sqlite/statement.h"
#include "adapters/repository/sqlite/transaction.h"

namespace adapters::repository::sqlite {

MailboxRepository::MailboxRepository(Database &db) : db_(db) {}

void MailboxRepository::put(const models::Message &message) {
    Statement insert(db_,
                     "INSERT INTO mailbox (id, sender, recipient, text, "
                     "created_at, deliver_at) VALUES (?, ?, ?, ?, ?, ?)");
    insert.bind(1, int64_t{message.id});
    bindMessage(insert, 2, message);
    insert.step();
}

std::vector<models::Message> MailboxRepository::take(const std::string &login) {
    Transaction transaction(db_);
    Statement select(db_,
                     "SELECT id, sender, recipient, text, created_at, "
                     "deliver_at FROM mailbox WHERE recipient = ? "
                     "ORDER BY seq");
    std::vector<models::Message> box;
    select.bind(1, login);

    while (select.step()) {
        box.push_back(readMessage(select));
    }

    if (box.empty()) {
        return box;
    }

    Statement erase(db_, "DELETE FROM mailbox WHERE recipient = ?");
    erase.bind(1, login).step();
    transaction.commit();

    return box;
}

}
