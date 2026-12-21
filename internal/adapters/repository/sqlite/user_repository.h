#pragma once
#include "service/chat/interfaces.h"

namespace adapters::repository::sqlite {

class Database;

class UserRepository : public service::chat::UserRepository {
public:
    explicit UserRepository(Database &db);

    bool exists(const std::string &login) const override;

    void add(const std::string &login) override;

private:
    Database &db_;
};

}
