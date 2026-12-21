#pragma once
#include "service/messenger/interfaces.h"

#include <chrono>
#include <string>

namespace service::messenger {

class Service {
public:
    Service(Connection &connection, const Clock &clock);

    std::size_t login(const std::string &name);

    const std::string &self() const {
        return self_;
    }

    void leave();

    std::vector<std::string> online();

    models::Delivery send(const std::string &to, const std::string &text);

    models::Message sendAfter(const std::string &to,
                              const std::string &text,
                              std::chrono::milliseconds delay);

    models::Message sendAt(const std::string &to, const std::string &text, models::TimeOfDay time);

    std::vector<models::Message> scheduled();

    void cancel(uint32_t id);

    std::optional<models::Notification> nextNotification(std::stop_token stop,
                                                         std::chrono::milliseconds timeout);

private:
    void requireLogin() const;

    std::string recipient(const std::string &to) const;

    models::Message schedule(const std::string &to, const std::string &text, models::Timestamp at);

    Connection &connection_;
    const Clock &clock_;
    std::string self_;
};

}
