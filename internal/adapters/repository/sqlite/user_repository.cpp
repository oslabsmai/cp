#include "adapters/repository/sqlite/user_repository.h"

#include "adapters/repository/sqlite/statement.h"

namespace adapters::repository::sqlite {

UserRepository::UserRepository(Database &db) : db_(db) {}

bool UserRepository::exists(const std::string &login) const {
    Statement select(db_, "SELECT 1 FROM users WHERE login = ?");
    return select.bind(1, login).step();
}

void UserRepository::add(const std::string &login) {
    Statement insert(db_, "INSERT OR IGNORE INTO users (login) VALUES (?)");
    insert.bind(1, login).step();
}

}
