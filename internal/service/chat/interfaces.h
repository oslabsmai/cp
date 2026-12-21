#pragma once
#include "models/message.h"
#include "models/user.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace service::chat {

class UserRepository {
public:
    virtual ~UserRepository();

    virtual bool exists(const std::string &login) const = 0;

    virtual void add(const std::string &login) = 0;
};

class ScheduleRepository {
public:
    virtual ~ScheduleRepository();

    virtual models::Message add(models::Message message) = 0;

    virtual std::optional<models::Message> find(uint32_t id) const = 0;

    virtual void remove(uint32_t id) = 0;

    virtual std::vector<models::Message> due(models::Timestamp now) const = 0;

    virtual void settle(const std::vector<models::DeliveryReport> &reports) = 0;

    virtual std::vector<models::Message> byAuthor(const std::string &author) const = 0;

    virtual std::size_t size() const = 0;
};

class MailboxRepository {
public:
    virtual ~MailboxRepository();

    virtual void put(const models::Message &message) = 0;

    virtual std::vector<models::Message> take(const std::string &login) = 0;
};

class Notifier {
public:
    virtual ~Notifier();

    virtual void incoming(models::SessionId session,
                          const models::Message &message,
                          bool stored) = 0;

    virtual void delivered(models::SessionId session,
                           const models::Message &message,
                           bool stored) = 0;

    virtual void shutdown(models::SessionId session) = 0;
};

class Clock {
public:
    virtual ~Clock();

    virtual models::Timestamp now() const = 0;
};

}
