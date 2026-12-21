#include "adapters/repository/sqlite/schedule_repository.h"

#include "adapters/repository/sqlite/database.h"
#include "adapters/repository/sqlite/mailbox_repository.h"
#include "adapters/repository/sqlite/message_row.h"
#include "adapters/repository/sqlite/statement.h"
#include "adapters/repository/sqlite/transaction.h"

#include <algorithm>
#include <limits>
#include <sqlite3.h>

namespace adapters::repository::sqlite {
namespace {

constexpr const char kColumns[] = "id, sender, recipient, text, created_at, deliver_at";

std::vector<models::Message> readAll(Statement &select) {
    std::vector<models::Message> result;

    while (select.step()) {
        result.push_back(readMessage(select));
    }

    return result;
}

}

ScheduleRepository::ScheduleRepository(Database &db) : db_(db) {}

models::Message ScheduleRepository::add(models::Message message) {
    Statement insert(db_,
                     "INSERT INTO schedule (sender, recipient, text, "
                     "created_at, deliver_at) VALUES (?, ?, ?, ?, ?)");
    bindMessage(insert, 1, message);
    insert.step();
    message.id = static_cast<uint32_t>(sqlite3_last_insert_rowid(db_.handle()));

    if (earliest_) {
        earliest_ = std::min(*earliest_, message.deliverAt);
    }

    return message;
}

std::optional<models::Message> ScheduleRepository::find(uint32_t id) const {
    Statement select(db_, std::string("SELECT ") + kColumns + " FROM schedule WHERE id = ?");

    if (!select.bind(1, int64_t{id}).step()) {
        return std::nullopt;
    }

    return readMessage(select);
}

void ScheduleRepository::remove(uint32_t id) {
    Statement erase(db_, "DELETE FROM schedule WHERE id = ?");
    erase.bind(1, int64_t{id}).step();
    earliest_.reset();
}

std::vector<models::Message> ScheduleRepository::due(models::Timestamp now) const {
    if (earliest() > now) {
        return {};
    }

    Statement select(db_,
                     std::string("SELECT ") + kColumns +
                             " FROM schedule WHERE deliver_at <= ? "
                             "ORDER BY deliver_at, id");

    return readAll(select.bind(1, now));
}

void ScheduleRepository::settle(const std::vector<models::DeliveryReport> &reports) {
    Transaction transaction(db_);
    MailboxRepository mailbox(db_);

    for (const models::DeliveryReport &report : reports) {
        if (report.delivery == models::Delivery::Stored) {
            mailbox.put(report.message);
        }

        remove(report.message.id);
    }

    transaction.commit();
}

std::vector<models::Message> ScheduleRepository::byAuthor(const std::string &author) const {
    Statement select(db_,
                     std::string("SELECT ") + kColumns +
                             " FROM schedule WHERE sender = ? "
                             "ORDER BY deliver_at, id");

    return readAll(select.bind(1, author));
}

models::Timestamp ScheduleRepository::earliest() const {
    if (!earliest_) {
        Statement select(db_, "SELECT MIN(deliver_at) FROM schedule");
        select.step();
        earliest_ =
                select.null(0) ? std::numeric_limits<models::Timestamp>::max() : select.integer(0);
    }

    return *earliest_;
}

std::size_t ScheduleRepository::size() const {
    Statement count(db_, "SELECT COUNT(*) FROM schedule");
    count.step();

    return static_cast<std::size_t>(count.integer(0));
}

}
