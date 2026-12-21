#pragma once
#include <string>

struct sqlite3;

namespace adapters::repository::sqlite {

void check(int code, sqlite3 *db, const std::string &op);

}
