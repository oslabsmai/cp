#include "controller/console/printer.h"
#include "service/errors.h"
#include "tests/controller/console/mocks.h"

#include <sstream>

using namespace console_test;
using testing::_;
using testing::Return;
using testing::Throw;

TEST(Printer, PrintsUntilShutdown) {
    testing::StrictMock<MessengerServiceMock> messenger;
    models::Notification incoming{
            models::Notification::Kind::Incoming, {0, "bob", "alice", "hi", 0, 0}, false};
    models::Notification shutdown{models::Notification::Kind::Shutdown, {}, false};
    EXPECT_CALL(messenger, nextNotification(_, _))
            .WillOnce(Return(std::nullopt))
            .WillOnce(Return(incoming))
            .WillOnce(Return(shutdown));
    std::ostringstream out;
    controller::console::terminal::Output output(out);
    int gone = 0;
    controller::console::Printer printer(messenger, output, [&] { ++gone; });

    printer.run({});

    EXPECT_NE(out.str().find("bob: hi"), std::string::npos);
    EXPECT_NE(out.str().find("! Сервер завершил работу"), std::string::npos);
    EXPECT_EQ(gone, 1);
}

TEST(Printer, LostServer) {
    testing::StrictMock<MessengerServiceMock> messenger;
    EXPECT_CALL(messenger, nextNotification(_, _))
            .WillOnce(Throw(service::UnavailableError("gone")));
    std::ostringstream out;
    controller::console::terminal::Output output(out);
    int gone = 0;
    controller::console::Printer printer(messenger, output, [&] { ++gone; });
    printer.run({});
    EXPECT_NE(out.str().find("Связь с сервером потеряна"), std::string::npos);
    EXPECT_EQ(gone, 1);
}
