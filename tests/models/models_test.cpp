#include "models/message.h"
#include "models/time.h"
#include "models/user.h"

#include <gtest/gtest.h>

TEST(Models, ValidLogin) {
    EXPECT_TRUE(models::validLogin("alice_1"));
    EXPECT_TRUE(models::validLogin("a-b"));
    EXPECT_FALSE(models::validLogin(""));
    EXPECT_FALSE(models::validLogin("me"));
    EXPECT_FALSE(models::validLogin("with space"));
    EXPECT_FALSE(models::validLogin("алиса"));
    EXPECT_FALSE(models::validLogin("seventeen_chars_x"));
}

TEST(Models, ValidText) {
    EXPECT_TRUE(models::validText("привет"));
    EXPECT_FALSE(models::validText(""));
    EXPECT_FALSE(models::validText("two\nlines"));
    EXPECT_TRUE(models::validText(std::string(models::kMaxText, 'x')));
    EXPECT_FALSE(models::validText(std::string(models::kMaxText + 1, 'x')));
}

TEST(Models, MessageKinds) {
    models::Message message{1, "a", "a", "t", 10, 10};
    EXPECT_TRUE(message.reminder());
    EXPECT_FALSE(message.delayed());
    message.deliverAt = 11;
    EXPECT_TRUE(message.delayed());
}

TEST(Models, TimeOfDay) {
    EXPECT_TRUE((models::TimeOfDay{23, 59, 59}.valid()));
    EXPECT_FALSE((models::TimeOfDay{24, 0, 0}.valid()));
    EXPECT_FALSE((models::TimeOfDay{12, 60, 0}.valid()));
}
