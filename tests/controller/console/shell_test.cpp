#include "controller/console/shell.h"
#include "service/errors.h"
#include "tests/controller/console/mocks.h"

#include <sstream>
#include <unistd.h>

using namespace console_test;
using namespace std::chrono_literals;
using testing::Return;
using testing::Throw;

namespace {

struct Pipe {
    Pipe() {
        EXPECT_EQ(pipe(fds), 0);
    }

    ~Pipe() {
        ::close(fds[0]);
    }

    int fds[2]{-1, -1};
};

class ShellTest : public testing::Test {
protected:
    std::string run(const std::string &lines) {
        EXPECT_EQ(::write(pipe_.fds[1], lines.data(), lines.size()),
                  static_cast<ssize_t>(lines.size()));
        ::close(pipe_.fds[1]);
        shell.run({});

        return out.str();
    }

    Pipe pipe_;
    testing::StrictMock<MessengerServiceMock> messenger;
    std::ostringstream out;
    controller::console::terminal::Output output{out};
    controller::console::terminal::LineReader input{pipe_.fds[0]};
    controller::console::Shell shell{messenger, input, output};
};

}

TEST_F(ShellTest, StartGreetsWithWaitingCount) {
    EXPECT_CALL(messenger, login("alice")).WillOnce(Return(2));
    EXPECT_TRUE(shell.start("alice", {}));
    EXPECT_NE(out.str().find("Добро пожаловать, alice. Пока вас не было, "
                             "пришло сообщений: 2"),
              std::string::npos);
}

TEST_F(ShellTest, StartReportsLoginConflict) {
    EXPECT_CALL(messenger, login("alice")).WillOnce(Throw(service::ConflictError("online")));
    EXPECT_FALSE(shell.start("alice", {}));
    EXPECT_NE(out.str().find("! Пользователь alice уже в сети"), std::string::npos);
}

TEST_F(ShellTest, CommandsCallServiceAndPrintResults) {
    EXPECT_CALL(messenger, send("bob", "привет")).WillOnce(Return(models::Delivery::Stored));
    EXPECT_CALL(messenger, sendAfter("me", "хлеб", std::chrono::milliseconds(5min)))
            .WillOnce(Return(models::Message{3, "alice", "alice", "хлеб", 0, 1000}));
    EXPECT_CALL(messenger, cancel(3));
    EXPECT_CALL(messenger, online()).WillOnce(Return(std::vector<std::string>{"alice", "bob"}));

    std::string text = run("send bob привет\nlater 5m me хлеб\ncancel 3\nwho\n");

    EXPECT_NE(text.find("bob не в сети"), std::string::npos);
    EXPECT_NE(text.find("Напоминание #3 запланировано"), std::string::npos);
    EXPECT_NE(text.find("Сообщение #3 отменено"), std::string::npos);
    EXPECT_NE(text.find("В сети: alice, bob"), std::string::npos);
}

TEST_F(ShellTest, ErrorsArePrintedAndShellGoesOn) {
    EXPECT_CALL(messenger, send("nobody", "hi")).WillOnce(Throw(service::NotFoundError("no user")));
    EXPECT_CALL(messenger, scheduled()).WillOnce(Return(std::vector<models::Message>{}));
    std::string text = run("send nobody hi\njump\nlist\n");
    EXPECT_NE(text.find("! Пользователь nobody не найден"), std::string::npos);
    EXPECT_NE(text.find("! Неизвестная команда jump"), std::string::npos);
    EXPECT_NE(text.find("Запланированных сообщений: 0"), std::string::npos);
}

TEST_F(ShellTest, LostServerStopsTheShell) {
    EXPECT_CALL(messenger, online()).WillOnce(Throw(service::UnavailableError("gone")));
    std::string text = run("who\nwho\n");
    EXPECT_NE(text.find("! Нет связи с сервером"), std::string::npos);
}

TEST_F(ShellTest, ExitStops) {
    std::string text = run("exit\nwho\n");
    EXPECT_TRUE(text.empty());
}
