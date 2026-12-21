#include "controller/console/format.h"

#include <gtest/gtest.h>

using controller::console::formatNotification;

TEST(Format, DelayedIncomingFromMailbox) {
    models::Notification n{
            models::Notification::Kind::Incoming, {1, "alice", "bob", "hi", 0, 60000}, true};
    std::string line = formatNotification(n);
    EXPECT_NE(line.find("alice: hi"), std::string::npos);
    EXPECT_NE(line.find("отложенное"), std::string::npos);
    EXPECT_NE(line.find("пока вас не было"), std::string::npos);
}

TEST(Format, ReminderAndDelivered) {
    models::Notification reminder{
            models::Notification::Kind::Incoming, {1, "a", "a", "note", 0, 0}, false};
    EXPECT_NE(formatNotification(reminder).find("напоминание: note"), std::string::npos);
    models::Notification delivered{
            models::Notification::Kind::Delivered, {5, "a", "bob", "x", 0, 1}, true};
    EXPECT_EQ(formatNotification(delivered),
              "* Отложенное #5: bob не в сети, сообщение ждёт входа");
}
