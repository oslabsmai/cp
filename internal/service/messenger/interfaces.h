#pragma once
#include "models/message.h"
#include "models/notification.h"
#include "models/time.h"
#include "models/user.h"

#include <chrono>
#include <cstdint>
#include <optional>
#include <stop_token>
#include <string>
#include <vector>

namespace service::messenger {

class Connection {
public:
    virtual ~Connection();

    virtual std::size_t login(const std::string &name) = 0;

    virtual models::Delivery send(const std::string &to, const std::string &text) = 0;

    virtual models::Message schedule(const std::string &to,
                                     const std::string &text,
                                     models::Timestamp at) = 0;

    virtual std::vector<models::Message> scheduled() = 0;

    virtual void cancel(uint32_t id) = 0;

    virtual std::vector<std::string> online() = 0;

    virtual void logout() = 0;

    virtual std::optional<models::Notification> nextNotification(
            std::stop_token stop, std::chrono::milliseconds timeout) = 0;
};

class Clock {
public:
    virtual ~Clock();

    virtual models::Timestamp now() const = 0;

    virtual models::Timestamp nextOccurrence(models::TimeOfDay time) const = 0;
};

}
