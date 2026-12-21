#include "controller/cron/scheduler.h"
#include "service/errors.h"

#include <gmock/gmock.h>

#include <thread>

using testing::HasSubstr;
using testing::Return;
using testing::Throw;

namespace {

class DeliveryServiceMock : public controller::cron::DeliveryService {
public:
    MOCK_METHOD(std::vector<models::DeliveryReport>, deliverDue, (), (override));
};

class LoggerMock : public controller::cron::Logger {
public:
    MOCK_METHOD(void, info, (const std::string &), (override));
};

}

TEST(Scheduler, LogsEveryDelivery) {
    DeliveryServiceMock delivery;
    testing::StrictMock<LoggerMock> log;
    controller::cron::Scheduler scheduler(delivery, log);
    EXPECT_CALL(delivery, deliverDue())
            .WillOnce(Return(std::vector<models::DeliveryReport>{
                    {{1, "alice", "bob", "x", 0, 1}, models::Delivery::Online},
                    {{2, "alice", "carol", "x", 0, 1}, models::Delivery::Stored}}))
            .WillOnce(Return(std::vector<models::DeliveryReport>{}));
    EXPECT_CALL(log, info(HasSubstr("#1 alice -> bob: доставлено")));
    EXPECT_CALL(log, info(HasSubstr("#2 alice -> carol: в ящик")));
    EXPECT_TRUE(scheduler.tick());
    EXPECT_FALSE(scheduler.tick());
}

TEST(Scheduler, ServiceErrorIsLoggedNotThrown) {
    DeliveryServiceMock delivery;
    testing::StrictMock<LoggerMock> log;
    controller::cron::Scheduler scheduler(delivery, log);
    EXPECT_CALL(delivery, deliverDue()).WillOnce(Throw(service::InternalError("disk")));
    EXPECT_CALL(log, info(HasSubstr("ошибка доставки")));
    EXPECT_FALSE(scheduler.tick());
}

TEST(Scheduler, WaitsBeforeRetryAfterError) {
    DeliveryServiceMock delivery;
    testing::NiceMock<LoggerMock> log;
    controller::cron::Scheduler scheduler(delivery, log, std::chrono::milliseconds(50));
    EXPECT_CALL(delivery, deliverDue())
            .WillOnce(Throw(service::InternalError("disk")))
            .WillOnce(Return(std::vector<models::DeliveryReport>{
                    {{1, "alice", "bob", "x", 0, 1}, models::Delivery::Online}}));
    EXPECT_FALSE(scheduler.tick());
    EXPECT_FALSE(scheduler.tick());
    std::this_thread::sleep_for(std::chrono::milliseconds(60));
    EXPECT_TRUE(scheduler.tick());
}
