#include "controller/console/command.h"

#include <gtest/gtest.h>

using controller::console::Command;
using controller::console::parseCommand;
using controller::console::parseDelay;
using controller::console::parseTimeOfDay;
using namespace std::chrono_literals;

TEST(Command, Delays) {
    EXPECT_EQ(parseDelay("90"), 90s);
    EXPECT_EQ(parseDelay("30s"), 30s);
    EXPECT_EQ(parseDelay("15m"), 15min);
    EXPECT_EQ(parseDelay("2h"), 2h);
    EXPECT_EQ(parseDelay("1d"), 24h);

    for (const char *bad : {"0", "m", "10x", "-5", "9999999999"}) {
        EXPECT_FALSE(parseDelay(bad)) << bad;
    }
}

TEST(Command, TimeOfDay) {
    auto time = parseTimeOfDay("07:05:09");
    ASSERT_TRUE(time);
    EXPECT_EQ(time->hour, 7);
    EXPECT_EQ(time->minute, 5);
    EXPECT_EQ(time->second, 9);
    EXPECT_TRUE(parseTimeOfDay("12:30"));

    for (const char *bad : {"24:00", "12:60", "12", "12:30x", ""}) {
        EXPECT_FALSE(parseTimeOfDay(bad)) << bad;
    }
}

TEST(Command, SendKeepsSpacesInText) {
    Command command = parseCommand("  send bob  привет,  как дела  ");
    EXPECT_EQ(command.kind, Command::Kind::Send);
    EXPECT_EQ(command.to, "bob");
    EXPECT_EQ(command.text, "привет,  как дела");
}

TEST(Command, LaterAndAt) {
    Command later = parseCommand("later 5m me купить хлеб");
    EXPECT_EQ(later.kind, Command::Kind::Later);
    EXPECT_EQ(later.delay, 5min);
    EXPECT_EQ(later.to, "me");
    EXPECT_EQ(later.text, "купить хлеб");
    Command at = parseCommand("at 18:30 bob созвон");
    EXPECT_EQ(at.kind, Command::Kind::At);
    EXPECT_EQ(at.time.hour, 18);
}

TEST(Command, Simple) {
    EXPECT_EQ(parseCommand("").kind, Command::Kind::Empty);
    EXPECT_EQ(parseCommand("help").kind, Command::Kind::Help);
    EXPECT_EQ(parseCommand("exit").kind, Command::Kind::Exit);
    EXPECT_EQ(parseCommand("list").kind, Command::Kind::List);
    EXPECT_EQ(parseCommand("who").kind, Command::Kind::Who);
    Command cancel = parseCommand("cancel 12");
    EXPECT_EQ(cancel.kind, Command::Kind::Cancel);
    EXPECT_EQ(cancel.id, 12u);
}

TEST(Command, Invalid) {
    for (const char *line : {"send bob",
                             "later 5 bob",
                             "later x bob hi",
                             "at 25:00 bob hi",
                             "cancel",
                             "cancel abc",
                             "cancel 1 2",
                             "jump"}) {
        EXPECT_EQ(parseCommand(line).kind, Command::Kind::Invalid) << line;
    }
}
