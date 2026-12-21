#pragma once
#include "models/message.h"
#include "models/notification.h"
#include "models/time.h"

#include <chrono>
#include <optional>
#include <stop_token>
#include <string>
#include <vector>

namespace controller::console {

class MessengerService {
public:
    virtual ~MessengerService();

    virtual std::size_t login(const std::string &name) = 0;

    virtual void leave() = 0;

    virtual std::vector<std::string> online() = 0;

    virtual models::Delivery send(const std::string &to, const std::string &text) = 0;

    virtual models::Message sendAfter(const std::string &to,
                                      const std::string &text,
                                      std::chrono::milliseconds delay) = 0;

    virtual models::Message sendAt(const std::string &to,
                                   const std::string &text,
                                   models::TimeOfDay time) = 0;

    virtual std::vector<models::Message> scheduled() = 0;

    virtual void cancel(uint32_t id) = 0;

    virtual std::optional<models::Notification> nextNotification(
            std::stop_token stop, std::chrono::milliseconds timeout) = 0;
};

}
