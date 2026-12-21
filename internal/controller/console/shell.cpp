#include "controller/console/shell.h"

#include "controller/console/error_text.h"
#include "controller/console/format.h"

namespace controller::console {

Shell::Shell(MessengerService &messenger, terminal::LineReader &input, terminal::Output &output)
    : messenger_(messenger),
      input_(input),
      output_(output) {}

bool Shell::start(std::string login, std::stop_token stop) {
    while (login.empty()) {
        output_.prompt("Логин: ");
        auto status = terminal::LineReader::Status::Timeout;

        while (status == terminal::LineReader::Status::Timeout) {
            if (stop.stop_requested()) {
                return false;
            }

            status = input_.read(login, 100);
        }

        if (status == terminal::LineReader::Status::End) {
            return false;
        }
    }

    Command command;
    command.kind = Command::Kind::Login;
    command.to = login;

    try {
        std::size_t waiting = messenger_.login(login);
        std::string greeting = "* Добро пожаловать, " + login;

        if (waiting > 0) {
            greeting += ". Пока вас не было, пришло сообщений: " + std::to_string(waiting);
        }

        output_.print(greeting + ". help — список команд");

        return true;
    } catch (const service::Error &error) {
        output_.print("! " + errorText(error, command));
        return false;
    }
}

void Shell::run(std::stop_token stop) {
    std::string line;

    while (!stop.stop_requested()) {
        auto status = input_.read(line, 100);

        if (status == terminal::LineReader::Status::Timeout) {
            continue;
        }

        if (status == terminal::LineReader::Status::End || !execute(parseCommand(line))) {
            return;
        }
    }
}

}
