#include "adapters/client/errors.h"
#include "service/errors.h"
#include "tests/service/messenger/mocks.h"

using namespace messenger_test;
using testing::Return;
using testing::Throw;

TEST_F(MessengerTest, ScheduledAndCancelNeedLogin) {
    EXPECT_THROW(messenger.scheduled(), service::ForbiddenError);
    EXPECT_THROW(messenger.cancel(1), service::ForbiddenError);
}

TEST_F(MessengerTest, ScheduledIsForwarded) {
    loginAsAlice();
    std::vector<models::Message> mine{{1, "alice", "bob", "x", 0, 1}};
    EXPECT_CALL(connection, scheduled()).WillOnce(Return(mine));
    EXPECT_EQ(messenger.scheduled(), mine);
}

TEST_F(MessengerTest, CancelOfForeignMessageIsForbidden) {
    loginAsAlice();
    EXPECT_CALL(connection, cancel(2))
            .WillOnce(Throw(adapters::client::ForbiddenError("not yours")));
    EXPECT_THROW(messenger.cancel(2), service::ForbiddenError);
}
