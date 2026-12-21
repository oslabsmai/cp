#pragma once
#include <string>

struct sqlite3;

namespace adapters::repository::sqlite {

class Database {
public:
    explicit Database(const std::string &path);

    ~Database();

    Database(const Database &) = delete;

    Database &operator=(const Database &) = delete;

    void exec(const std::string &sql);

    sqlite3 *handle() const {
        return db_;
    }

    const std::string &path() const {
        return path_;
    }

private:
    void migrate();

    std::string path_;
    sqlite3 *db_ = nullptr;
};

}
