#include "service/errors.h"
#include "tests/service/chat/mocks.h"

using namespace chat_test;
using testing::Return;

TEST_F(ChatTest, ScheduledListsOwnMessages) {
    chat.login(1, "alice");
    std::vector<models::Message> mine{{3, "alice", "bob", "x", kNow, kNow + 1}};
    EXPECT_CALL(schedule, byAuthor("alice")).WillOnce(Return(mine));
    EXPECT_EQ(chat.scheduled(1), mine);
    EXPECT_THROW(chat.scheduled(9), service::ForbiddenError);
}

TEST_F(ChatTest, CancelOnlyOwnExistingMessage) {
    chat.login(1, "alice");
    EXPECT_CALL(schedule, find(1)).WillOnce(Return(std::nullopt));
    EXPECT_THROW(chat.cancel(1, 1), service::NotFoundError);

    EXPECT_CALL(schedule, find(2))
            .WillRepeatedly(Return(models::Message{2, "carol", "bob", "x", 0, 1}));
    EXPECT_CALL(schedule, remove(2)).Times(0);
    EXPECT_THROW(chat.cancel(1, 2), service::ForbiddenError);

    EXPECT_CALL(schedule, find(3)).WillOnce(Return(models::Message{3, "alice", "bob", "x", 0, 1}));
    EXPECT_CALL(schedule, remove(3));
    chat.cancel(1, 3);
}
