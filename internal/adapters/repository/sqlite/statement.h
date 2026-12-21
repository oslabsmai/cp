#pragma once
#include <cstdint>
#include <string>

struct sqlite3_stmt;

namespace adapters::repository::sqlite {

class Database;

class Statement {
public:
    Statement(const Database &db, const std::string &sql);

    ~Statement();

    Statement(const Statement &) = delete;

    Statement &operator=(const Statement &) = delete;

    Statement &bind(int index, int64_t value);

    Statement &bind(int index, const std::string &value);

    bool step();

    int64_t integer(int column) const;

    std::string text(int column) const;

    bool null(int column) const;

private:
    const Database &db_;
    std::string sql_;
    sqlite3_stmt *stmt_ = nullptr;
};

}
