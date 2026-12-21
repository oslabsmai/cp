#include "adapters/repository/errors.h"
#include "service/errors.h"
#include "tests/service/chat/mocks.h"

using namespace chat_test;
using testing::_;
using testing::ElementsAre;
using testing::Field;
using testing::Return;
using testing::Throw;

TEST_F(ChatTest, DeliverDueSendsOnlineStoresOfflineAndTellsAuthor) {
    chat.login(1, "alice");
    chat.login(2, "bob");
    models::Message toBob{1, "alice", "bob", "hi", 0, kNow};
    models::Message toCarol{2, "alice", "carol", "hi", 0, kNow};
    models::Message reminder{3, "alice", "alice", "note", 0, kNow};
    EXPECT_CALL(schedule, due(kNow)).WillOnce(Return(std::vector{toBob, toCarol, reminder}));
    testing::InSequence order;
    EXPECT_CALL(schedule,
                settle(ElementsAre(
                        Field(&models::DeliveryReport::delivery, models::Delivery::Online),
                        Field(&models::DeliveryReport::delivery, models::Delivery::Stored),
                        Field(&models::DeliveryReport::delivery, models::Delivery::Online))));
    EXPECT_CALL(notifier, incoming(2, toBob, false));
    EXPECT_CALL(notifier, delivered(1, toBob, false));
    EXPECT_CALL(notifier, delivered(1, toCarol, true));
    EXPECT_CALL(notifier, incoming(1, reminder, false));

    std::vector<models::DeliveryReport> reports = chat.deliverDue();

    ASSERT_EQ(reports.size(), 3u);
    EXPECT_EQ(reports[0].delivery, models::Delivery::Online);
    EXPECT_EQ(reports[1].delivery, models::Delivery::Stored);
}

TEST_F(ChatTest, DelayedMessageIsDeliveredAfterAuthorLeft) {
    chat.login(1, "alice");
    chat.login(2, "bob");
    chat.logout(1);
    models::Message message{1, "alice", "bob", "bye", 0, kNow};
    EXPECT_CALL(schedule, due(kNow)).WillOnce(Return(std::vector{message}));
    EXPECT_CALL(notifier, incoming(2, message, false));

    EXPECT_EQ(chat.deliverDue().size(), 1u);
}

TEST_F(ChatTest, NothingDue) {
    EXPECT_CALL(schedule, due(kNow)).WillOnce(Return(std::vector<models::Message>{}));
    EXPECT_CALL(schedule, settle).Times(0);
    EXPECT_TRUE(chat.deliverDue().empty());
}

TEST_F(ChatTest, StorageFailureKeepsDueMessagesForTheNextAttempt) {
    chat.login(1, "alice");
    chat.login(2, "bob");
    models::Message message{1, "alice", "bob", "hi", 0, kNow};
    EXPECT_CALL(schedule, due(kNow)).WillRepeatedly(Return(std::vector{message}));
    EXPECT_CALL(schedule, settle(_))
            .WillOnce(Throw(adapters::repository::UnavailableError("disk full")))
            .WillOnce(Return());

    EXPECT_THROW(chat.deliverDue(), service::InternalError);
    testing::Mock::VerifyAndClearExpectations(&notifier);

    EXPECT_CALL(notifier, incoming(2, message, false));
    EXPECT_CALL(notifier, delivered(1, message, false));
    EXPECT_EQ(chat.deliverDue().size(), 1u);
}
