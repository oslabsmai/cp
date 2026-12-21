#include "adapters/repository/errors.h"
#include "adapters/repository/sqlite/database.h"
#include "adapters/repository/sqlite/mailbox_repository.h"
#include "adapters/repository/sqlite/schedule_repository.h"
#include "adapters/repository/sqlite/user_repository.h"
#include "tests/support/temp_dir.h"

#include <gtest/gtest.h>

#include <fstream>

namespace sqlite = adapters::repository::sqlite;

namespace {

models::Message message(const std::string &from, const std::string &to, models::Timestamp at) {
    return models::Message{0, from, to, "tab\there ' \"кавычки\" -- ; DROP", 1, at};
}

std::vector<models::DeliveryReport> online(const std::vector<models::Message> &messages) {
    std::vector<models::DeliveryReport> reports;

    for (const models::Message &sent : messages) {
        reports.push_back({sent, models::Delivery::Online});
    }

    return reports;
}

}

TEST(UserRepository, PersistsLogins) {
    support::TempDir dir("sqlite_users");
    {
        sqlite::Database db(dir.file("store.db"));
        sqlite::UserRepository users(db);
        EXPECT_FALSE(users.exists("alice"));
        users.add("alice");
        users.add("alice");
    }

    sqlite::Database db(dir.file("store.db"));
    sqlite::UserRepository reopened(db);
    EXPECT_TRUE(reopened.exists("alice"));
    EXPECT_FALSE(reopened.exists("bob"));
}

TEST(ScheduleRepository, OrdersByTimeAndNeverReusesIds) {
    support::TempDir dir("sqlite_schedule");
    {
        sqlite::Database db(dir.file("store.db"));
        sqlite::ScheduleRepository schedule(db);
        EXPECT_EQ(schedule.add(message("alice", "bob", 300)).id, 1u);
        EXPECT_EQ(schedule.add(message("alice", "bob", 100)).id, 2u);
        EXPECT_EQ(schedule.add(message("carol", "bob", 200)).id, 3u);
    }

    sqlite::Database db(dir.file("store.db"));
    sqlite::ScheduleRepository schedule(db);
    EXPECT_EQ(schedule.size(), 3u);
    EXPECT_EQ(schedule.find(1)->text, "tab\there ' \"кавычки\" -- ; DROP");
    EXPECT_EQ(schedule.find(1)->deliverAt, 300);
    EXPECT_FALSE(schedule.find(99));
    std::vector<models::Message> mine = schedule.byAuthor("alice");
    ASSERT_EQ(mine.size(), 2u);
    EXPECT_EQ(mine[0].id, 2u);

    std::vector<models::Message> due = schedule.due(200);
    ASSERT_EQ(due.size(), 2u);
    EXPECT_EQ(due[0].id, 2u);
    EXPECT_EQ(due[1].id, 3u);
    EXPECT_EQ(schedule.size(), 3u);
    schedule.settle(online(due));
    EXPECT_FALSE(schedule.find(2));
    EXPECT_TRUE(schedule.due(200).empty());

    schedule.remove(1);
    EXPECT_EQ(schedule.size(), 0u);
    EXPECT_EQ(schedule.add(message("alice", "bob", 400)).id, 4u);
}

TEST(ScheduleRepository, EarlierMessageAfterEmptyCheckIsDue) {
    support::TempDir dir("sqlite_earliest");
    sqlite::Database db(dir.file("store.db"));
    sqlite::ScheduleRepository schedule(db);
    EXPECT_TRUE(schedule.due(1000).empty());
    schedule.add(message("alice", "bob", 500));
    schedule.add(message("alice", "bob", 2000));
    EXPECT_TRUE(schedule.due(400).empty());
    ASSERT_EQ(schedule.due(1000).size(), 1u);
    schedule.settle(online(schedule.due(1000)));
    schedule.add(message("alice", "bob", 1500));
    ASSERT_EQ(schedule.due(1600).size(), 1u);
    schedule.settle(online(schedule.due(1600)));
    schedule.remove(2);
    EXPECT_TRUE(schedule.due(5000).empty());
}

TEST(MailboxRepository, TakeEmptiesTheBoxInArrivalOrder) {
    support::TempDir dir("sqlite_mailbox");
    {
        sqlite::Database db(dir.file("store.db"));
        sqlite::MailboxRepository mailbox(db);
        models::Message first = message("alice", "bob", 9);
        first.id = 7;
        mailbox.put(first);
        mailbox.put(message("carol", "bob", 2));
        mailbox.put(message("bob", "alice", 3));
    }

    sqlite::Database db(dir.file("store.db"));
    sqlite::MailboxRepository mailbox(db);
    std::vector<models::Message> box = mailbox.take("bob");
    ASSERT_EQ(box.size(), 2u);
    EXPECT_EQ(box[0].from, "alice");
    EXPECT_EQ(box[0].id, 7u);
    EXPECT_EQ(box[0].deliverAt, 9);
    EXPECT_EQ(box[1].from, "carol");
    EXPECT_TRUE(mailbox.take("bob").empty());
    EXPECT_EQ(mailbox.take("alice").size(), 1u);
}

TEST(ScheduleRepository, SettleMovesOfflineMessagesToTheMailbox) {
    support::TempDir dir("sqlite_settle");
    {
        sqlite::Database db(dir.file("store.db"));
        sqlite::ScheduleRepository schedule(db);
        models::Message toBob = schedule.add(message("alice", "bob", 100));
        models::Message toCarol = schedule.add(message("alice", "carol", 100));
        schedule.settle({{toBob, models::Delivery::Online}, {toCarol, models::Delivery::Stored}});
    }

    sqlite::Database db(dir.file("store.db"));
    EXPECT_EQ(sqlite::ScheduleRepository(db).size(), 0u);
    sqlite::MailboxRepository mailbox(db);
    EXPECT_TRUE(mailbox.take("bob").empty());
    std::vector<models::Message> box = mailbox.take("carol");
    ASSERT_EQ(box.size(), 1u);
    EXPECT_EQ(box[0].id, 2u);
}

TEST(ScheduleRepository, FailedSettleLosesAndDuplicatesNothing) {
    support::TempDir dir("sqlite_settle_failure");
    models::Message first;
    models::Message second;
    std::vector<models::DeliveryReport> reports;
    {
        sqlite::Database db(dir.file("store.db"));
        sqlite::ScheduleRepository schedule(db);
        first = schedule.add(message("alice", "carol", 100));
        second = schedule.add(message("alice", "dave", 100));
        reports = {{first, models::Delivery::Stored}, {second, models::Delivery::Stored}};
        db.exec("CREATE TRIGGER failure BEFORE INSERT ON mailbox WHEN NEW.recipient = 'dave' "
                "BEGIN SELECT RAISE(ABORT, 'disk full'); END");
        EXPECT_THROW(schedule.settle(reports), adapters::repository::UnavailableError);
        EXPECT_EQ(schedule.due(100), (std::vector{first, second}));
    }

    sqlite::Database db(dir.file("store.db"));
    sqlite::ScheduleRepository schedule(db);
    sqlite::MailboxRepository mailbox(db);
    EXPECT_EQ(schedule.due(100), (std::vector{first, second}));
    EXPECT_TRUE(mailbox.take("carol").empty());

    db.exec("DROP TRIGGER failure");
    schedule.settle(reports);
    EXPECT_TRUE(schedule.due(100).empty());
    EXPECT_EQ(mailbox.take("carol"), std::vector{first});
    EXPECT_EQ(mailbox.take("dave"), std::vector{second});
}

TEST(Database, ForeignFileIsCorrupted) {
    support::TempDir dir("sqlite_corrupted");
    std::ofstream(dir.path() / "store.db") << std::string(4096, 'x');
    EXPECT_THROW(sqlite::Database(dir.file("store.db")), adapters::repository::CorruptedError);
}

TEST(Database, MissingDirectoryIsUnavailable) {
    support::TempDir dir("sqlite_missing");
    EXPECT_THROW(sqlite::Database(dir.file("missing/store.db")),
                 adapters::repository::UnavailableError);
}
