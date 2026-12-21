#pragma once
#include "service/chat/interfaces.h"

namespace adapters::repository::sqlite {

class Database;

class MailboxRepository : public service::chat::MailboxRepository {
public:
    explicit MailboxRepository(Database &db);

    void put(const models::Message &message) override;

    std::vector<models::Message> take(const std::string &login) override;

private:
    Database &db_;
};

}
