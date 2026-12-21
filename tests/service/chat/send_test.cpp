#include "adapters/repository/errors.h"
#include "service/errors.h"
#include "tests/service/chat/mocks.h"

using namespace chat_test;
using testing::_;
using testing::Field;
using testing::Return;
using testing::Throw;

namespace {

service::Field invalidField(const std::function<void()> &call) {
    try {
        call();
    } catch (const service::InvalidInputError &error) {
        return error.field();
    }

    ADD_FAILURE() << "expected InvalidInputError";

    return service::Field::Login;
}

}

TEST_F(ChatTest, SendNeedsLogin) {
    EXPECT_THROW(chat.send(1, "bob", "hi"), service::ForbiddenError);
}

TEST_F(ChatTest, SendValidatesInput) {
    chat.login(1, "alice");
    EXPECT_EQ(invalidField([&] { chat.send(1, "bad name", "hi"); }), service::Field::Recipient);
    EXPECT_EQ(invalidField([&] { chat.send(1, "bob", ""); }), service::Field::Text);
    EXPECT_CALL(users, exists("nobody")).WillOnce(Return(false));
    EXPECT_THROW(chat.send(1, "nobody", "hi"), service::NotFoundError);
}

TEST_F(ChatTest, SendToOnlineUserNotifiesAtOnce) {
    chat.login(1, "alice");
    chat.login(2, "bob");
    models::Message expected{0, "alice", "bob", "hello", kNow, kNow};
    EXPECT_CALL(notifier, incoming(2, expected, false));
    EXPECT_CALL(mailbox, put).Times(0);
    EXPECT_EQ(chat.send(1, "bob", "hello"), models::Delivery::Online);
}

TEST_F(ChatTest, SendToOfflineUserGoesToMailbox) {
    chat.login(1, "alice");
    EXPECT_CALL(mailbox, put(Field(&models::Message::to, "bob")));
    EXPECT_EQ(chat.send(1, "bob", "hello"), models::Delivery::Stored);
}

TEST_F(ChatTest, ScheduleStoresDelayedMessage) {
    chat.login(1, "alice");
    models::Message stored{7, "alice", "bob", "later", kNow, kNow + 5000};
    EXPECT_CALL(schedule, add(Field(&models::Message::deliverAt, kNow + 5000)))
            .WillOnce(Return(stored));
    EXPECT_EQ(chat.schedule(1, "bob", "later", kNow + 5000), stored);
}

TEST_F(ChatTest, ScheduleRejectsPastAndFarTime) {
    chat.login(1, "alice");
    EXPECT_CALL(schedule, add).Times(0);
    EXPECT_EQ(invalidField([&] { chat.schedule(1, "bob", "x", kNow); }), service::Field::Time);
    EXPECT_EQ(invalidField([&] { chat.schedule(1, "bob", "x", kNow + models::kMaxDelayMs + 1); }),
              service::Field::Time);
}

TEST_F(ChatTest, ScheduleStorageFailureIsInternal) {
    chat.login(1, "alice");
    EXPECT_CALL(schedule, add(_))
            .WillOnce(Throw(adapters::repository::UnavailableError("disk full")));
    EXPECT_THROW(chat.schedule(1, "bob", "x", kNow + 1000), service::InternalError);
}
