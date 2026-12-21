#include "adapters/clock/system/clock.h"

#include <gtest/gtest.h>

#include <ctime>

TEST(SystemClock, NextOccurrenceIsTheNearestFutureMoment) {
    adapters::clock::system::Clock clock;
    models::Timestamp now = clock.now();
    models::Timestamp at = clock.nextOccurrence({12, 30, 0});
    EXPECT_GT(at, now);
    EXPECT_LE(at, now + 25LL * 3600 * 1000);
    auto seconds = static_cast<std::time_t>(at / 1000);
    std::tm local{};
    localtime_r(&seconds, &local);
    EXPECT_EQ(local.tm_hour, 12);
    EXPECT_EQ(local.tm_min, 30);
    EXPECT_EQ(local.tm_sec, 0);
}
