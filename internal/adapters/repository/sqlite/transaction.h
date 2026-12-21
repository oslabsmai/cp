#pragma once

namespace adapters::repository::sqlite {

class Database;

class Transaction {
public:
    explicit Transaction(Database &db);

    ~Transaction();

    Transaction(const Transaction &) = delete;

    Transaction &operator=(const Transaction &) = delete;

    void commit();

private:
    Database &db_;
    bool done_ = false;
};

}
