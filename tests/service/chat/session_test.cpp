#include "adapters/repository/errors.h"
#include "service/errors.h"
#include "tests/service/chat/mocks.h"

using namespace chat_test;
using testing::Return;
using testing::Throw;

TEST_F(ChatTest, LoginRegistersNewUserAndPushesMailbox) {
    std::vector<models::Message> waiting{{0, "bob", "alice", "one", 1, 1},
                                         {0, "bob", "alice", "two", 2, 2}};
    EXPECT_CALL(users, exists("alice")).WillOnce(Return(false));
    EXPECT_CALL(users, add("alice"));
    EXPECT_CALL(mailbox, take("alice")).WillOnce(Return(waiting));
    EXPECT_CALL(notifier, incoming(1, waiting[0], true));
    EXPECT_CALL(notifier, incoming(1, waiting[1], true));

    EXPECT_EQ(chat.login(1, "alice"), 2u);
    EXPECT_EQ(chat.online(), std::vector<std::string>{"alice"});
}

TEST_F(ChatTest, LoginKnownUserIsNotAddedAgain) {
    EXPECT_CALL(users, add).Times(0);
    EXPECT_EQ(chat.login(1, "alice"), 0u);
}

TEST_F(ChatTest, LoginRejectsBadInputAndDuplicates) {
    try {
        chat.login(1, "bad name");
        FAIL() << "expected InvalidInputError";
    } catch (const service::InvalidInputError &error) {
        EXPECT_EQ(error.field(), service::Field::Login);
    }

    chat.login(1, "alice");
    EXPECT_THROW(chat.login(2, "alice"), service::ConflictError);
    EXPECT_THROW(chat.login(1, "carol"), service::ConflictError);
}

TEST_F(ChatTest, LoginTurnsStorageFailureIntoInternalError) {
    EXPECT_CALL(users, exists("alice"))
            .WillOnce(Throw(adapters::repository::UnavailableError("disk")));
    EXPECT_THROW(chat.login(1, "alice"), service::InternalError);
    EXPECT_TRUE(chat.online().empty());
}

TEST_F(ChatTest, LogoutFreesTheName) {
    chat.login(1, "alice");
    chat.logout(1);
    chat.logout(1);
    EXPECT_TRUE(chat.online().empty());
    EXPECT_NO_THROW(chat.login(2, "alice"));
}

TEST_F(ChatTest, ShutdownNotifiesEverySession) {
    chat.login(1, "alice");
    chat.login(2, "bob");
    EXPECT_CALL(notifier, shutdown(1));
    EXPECT_CALL(notifier, shutdown(2));
    chat.shutdown();
}
