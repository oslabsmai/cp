#pragma once
#include "service/messenger/service.h"

#include <gmock/gmock.h>

namespace messenger_test {

class ConnectionMock : public service::messenger::Connection {
public:
    MOCK_METHOD(std::size_t, login, (const std::string &name), (override));
    MOCK_METHOD(models::Delivery,
                send,
                (const std::string &to, const std::string &text),
                (override));
    MOCK_METHOD(models::Message,
                schedule,
                (const std::string &to, const std::string &text, models::Timestamp at),
                (override));
    MOCK_METHOD(std::vector<models::Message>, scheduled, (), (override));
    MOCK_METHOD(void, cancel, (uint32_t id), (override));
    MOCK_METHOD(std::vector<std::string>, online, (), (override));
    MOCK_METHOD(void, logout, (), (override));
    MOCK_METHOD((std::optional<models::Notification>),
                nextNotification,
                (std::stop_token stop, std::chrono::milliseconds timeout),
                (override));
};

class ClockMock : public service::messenger::Clock {
public:
    MOCK_METHOD(models::Timestamp, now, (), (const, override));
    MOCK_METHOD(models::Timestamp, nextOccurrence, (models::TimeOfDay time), (const, override));
};

constexpr models::Timestamp kNow = 5'000'000;

class MessengerTest : public testing::Test {
protected:
    MessengerTest() {
        ON_CALL(clock, now()).WillByDefault(testing::Return(kNow));
    }

    void loginAsAlice() {
        EXPECT_CALL(connection, login("alice")).WillOnce(testing::Return(0));
        messenger.login("alice");
    }

    testing::StrictMock<ConnectionMock> connection;
    testing::NiceMock<ClockMock> clock;
    service::messenger::Service messenger{connection, clock};
};

}
