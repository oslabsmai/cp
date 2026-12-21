#pragma once
#include "service/chat/service.h"

#include <gmock/gmock.h>

namespace chat_test {

class UserRepositoryMock : public service::chat::UserRepository {
public:
    MOCK_METHOD(bool, exists, (const std::string &login), (const, override));
    MOCK_METHOD(void, add, (const std::string &login), (override));
};

class ScheduleRepositoryMock : public service::chat::ScheduleRepository {
public:
    MOCK_METHOD(models::Message, add, (models::Message message), (override));
    MOCK_METHOD(std::optional<models::Message>, find, (uint32_t id), (const, override));
    MOCK_METHOD(void, remove, (uint32_t id), (override));
    MOCK_METHOD(std::vector<models::Message>, due, (models::Timestamp now), (const, override));
    MOCK_METHOD(void, settle, (const std::vector<models::DeliveryReport> &reports), (override));
    MOCK_METHOD(std::vector<models::Message>,
                byAuthor,
                (const std::string &author),
                (const, override));
    MOCK_METHOD(std::size_t, size, (), (const, override));
};

class MailboxRepositoryMock : public service::chat::MailboxRepository {
public:
    MOCK_METHOD(void, put, (const models::Message &message), (override));
    MOCK_METHOD(std::vector<models::Message>, take, (const std::string &login), (override));
};

class NotifierMock : public service::chat::Notifier {
public:
    MOCK_METHOD(void,
                incoming,
                (models::SessionId session, const models::Message &message, bool stored),
                (override));
    MOCK_METHOD(void,
                delivered,
                (models::SessionId session, const models::Message &message, bool stored),
                (override));
    MOCK_METHOD(void, shutdown, (models::SessionId session), (override));
};

class ClockMock : public service::chat::Clock {
public:
    MOCK_METHOD(models::Timestamp, now, (), (const, override));
};

constexpr models::Timestamp kNow = 1'000'000;

class ChatTest : public testing::Test {
protected:
    ChatTest() {
        using testing::_;
        using testing::Return;
        ON_CALL(clock, now()).WillByDefault(Return(kNow));
        ON_CALL(users, exists(_)).WillByDefault(Return(true));
        ON_CALL(mailbox, take(_)).WillByDefault(Return(std::vector<models::Message>{}));
    }

    testing::NiceMock<UserRepositoryMock> users;
    testing::NiceMock<ScheduleRepositoryMock> schedule;
    testing::NiceMock<MailboxRepositoryMock> mailbox;
    testing::StrictMock<NotifierMock> notifier;
    testing::NiceMock<ClockMock> clock;
    service::chat::Service chat{users, schedule, mailbox, notifier, clock};
};

}
