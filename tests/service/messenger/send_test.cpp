#include "adapters/client/errors.h"
#include "service/errors.h"
#include "tests/service/messenger/mocks.h"

using namespace messenger_test;
using namespace std::chrono_literals;
using testing::_;
using testing::Return;
using testing::Throw;

TEST_F(MessengerTest, SendNeedsLogin) {
    EXPECT_THROW(messenger.send("bob", "hi"), service::ForbiddenError);
}

TEST_F(MessengerTest, MeMeansOwnLogin) {
    loginAsAlice();
    EXPECT_CALL(connection, send("alice", "note")).WillOnce(Return(models::Delivery::Online));
    EXPECT_EQ(messenger.send("me", "note"), models::Delivery::Online);
}

TEST_F(MessengerTest, SendChecksInputLocally) {
    loginAsAlice();
    EXPECT_THROW(messenger.send("bad name", "hi"), service::InvalidInputError);
    EXPECT_THROW(messenger.send("bob", ""), service::InvalidInputError);
}

TEST_F(MessengerTest, UnknownRecipientFromServer) {
    loginAsAlice();
    EXPECT_CALL(connection, send("nobody", "hi"))
            .WillOnce(Throw(adapters::client::NotFoundError("no user")));
    EXPECT_THROW(messenger.send("nobody", "hi"), service::NotFoundError);
}

TEST_F(MessengerTest, SendAfterAddsDelayToNow) {
    loginAsAlice();
    models::Message stored{4, "alice", "bob", "x", kNow, kNow + 90'000};
    EXPECT_CALL(connection, schedule("bob", "x", kNow + 90'000)).WillOnce(Return(stored));
    EXPECT_EQ(messenger.sendAfter("bob", "x", 90s), stored);
}

TEST_F(MessengerTest, SendAfterRejectsBadDelay) {
    loginAsAlice();

    for (auto delay : {0ms, -5ms, std::chrono::milliseconds(models::kMaxDelayMs + 1)}) {
        try {
            messenger.sendAfter("bob", "x", delay);
            ADD_FAILURE() << "expected InvalidInputError";
        } catch (const service::InvalidInputError &error) {
            EXPECT_EQ(error.field(), service::Field::Time);
        }
    }
}

TEST_F(MessengerTest, SendAtUsesNextOccurrence) {
    loginAsAlice();
    models::TimeOfDay time{18, 30, 0};
    EXPECT_CALL(clock, nextOccurrence(_)).WillOnce(Return(kNow + 1000));
    EXPECT_CALL(connection, schedule("alice", "call mom", kNow + 1000))
            .WillOnce(Return(models::Message{}));
    messenger.sendAt("me", "call mom", time);
    EXPECT_THROW(messenger.sendAt("me", "x", models::TimeOfDay{25, 0, 0}),
                 service::InvalidInputError);
}

TEST_F(MessengerTest, TimeRejectedByServerKeepsField) {
    loginAsAlice();
    EXPECT_CALL(connection, schedule)
            .WillOnce(Throw(
                    adapters::client::InvalidInputError(adapters::client::Field::Time, "passed")));

    try {
        messenger.sendAfter("bob", "x", 1s);
        FAIL() << "expected InvalidInputError";
    } catch (const service::InvalidInputError &error) {
        EXPECT_EQ(error.field(), service::Field::Time);
    }
}
