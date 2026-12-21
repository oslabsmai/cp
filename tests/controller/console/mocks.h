#pragma once
#include "controller/console/interfaces.h"

#include <gmock/gmock.h>

namespace console_test {

class MessengerServiceMock : public controller::console::MessengerService {
public:
    MOCK_METHOD(std::size_t, login, (const std::string &name), (override));
    MOCK_METHOD(void, leave, (), (override));
    MOCK_METHOD(std::vector<std::string>, online, (), (override));
    MOCK_METHOD(models::Delivery,
                send,
                (const std::string &to, const std::string &text),
                (override));
    MOCK_METHOD(models::Message,
                sendAfter,
                (const std::string &to, const std::string &text, std::chrono::milliseconds delay),
                (override));
    MOCK_METHOD(models::Message,
                sendAt,
                (const std::string &to, const std::string &text, models::TimeOfDay time),
                (override));
    MOCK_METHOD(std::vector<models::Message>, scheduled, (), (override));
    MOCK_METHOD(void, cancel, (uint32_t id), (override));
    MOCK_METHOD((std::optional<models::Notification>),
                nextNotification,
                (std::stop_token stop, std::chrono::milliseconds timeout),
                (override));
};

}
