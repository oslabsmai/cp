#include "adapters/client/errors.h"
#include "service/errors.h"
#include "tests/service/messenger/mocks.h"

using namespace messenger_test;
using testing::Return;
using testing::Throw;

TEST_F(MessengerTest, LoginChecksNameBeforeCallingServer) {
    EXPECT_THROW(messenger.login("bad name"), service::InvalidInputError);
    EXPECT_THROW(messenger.login("me"), service::InvalidInputError);
}

TEST_F(MessengerTest, LoginRemembersSelf) {
    EXPECT_CALL(connection, login("alice")).WillOnce(Return(3));
    EXPECT_EQ(messenger.login("alice"), 3u);
    EXPECT_EQ(messenger.self(), "alice");
    EXPECT_THROW(messenger.login("bob"), service::ConflictError);
}

TEST_F(MessengerTest, ServerErrorsBecomeServiceErrors) {
    EXPECT_CALL(connection, login("alice"))
            .WillOnce(Throw(adapters::client::ConflictError("online")))
            .WillOnce(Throw(adapters::client::UnavailableError("gone")))
            .WillOnce(Throw(adapters::client::InternalError("bad packet")));
    EXPECT_THROW(messenger.login("alice"), service::ConflictError);
    EXPECT_THROW(messenger.login("alice"), service::UnavailableError);
    EXPECT_THROW(messenger.login("alice"), service::InternalError);
    EXPECT_TRUE(messenger.self().empty());
}

TEST_F(MessengerTest, LeaveLogsOutOnceAndIgnoresLostServer) {
    messenger.leave();
    loginAsAlice();
    EXPECT_CALL(connection, logout()).WillOnce(Throw(adapters::client::UnavailableError("gone")));
    messenger.leave();
    messenger.leave();
}

TEST_F(MessengerTest, OnlineNeedsLogin) {
    EXPECT_THROW(messenger.online(), service::ForbiddenError);
    loginAsAlice();
    EXPECT_CALL(connection, online()).WillOnce(Return(std::vector<std::string>{"alice", "bob"}));
    EXPECT_EQ(messenger.online().size(), 2u);
}

TEST_F(MessengerTest, LostServerWhileWaitingForNotifications) {
    EXPECT_CALL(connection, nextNotification)
            .WillOnce(Throw(adapters::client::UnavailableError("stopped")));
    EXPECT_THROW(messenger.nextNotification({}, std::chrono::milliseconds(10)),
                 service::UnavailableError);
}
