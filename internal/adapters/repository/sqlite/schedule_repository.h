#pragma once
#include "service/chat/interfaces.h"

namespace adapters::repository::sqlite {

class Database;

class ScheduleRepository : public service::chat::ScheduleRepository {
public:
    explicit ScheduleRepository(Database &db);

    models::Message add(models::Message message) override;

    std::optional<models::Message> find(uint32_t id) const override;

    void remove(uint32_t id) override;

    std::vector<models::Message> due(models::Timestamp now) const override;

    void settle(const std::vector<models::DeliveryReport> &reports) override;

    std::vector<models::Message> byAuthor(const std::string &author) const override;

    std::size_t size() const override;

private:
    models::Timestamp earliest() const;

    Database &db_;
    mutable std::optional<models::Timestamp> earliest_;
};

}
