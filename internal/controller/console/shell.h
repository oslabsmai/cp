#pragma once
#include "controller/console/command.h"
#include "controller/console/interfaces.h"
#include "controller/console/terminal/line_reader.h"
#include "controller/console/terminal/output.h"

#include <stop_token>
#include <string>

namespace controller::console {

class Shell {
public:
    Shell(MessengerService &messenger, terminal::LineReader &input, terminal::Output &output);

    bool start(std::string login, std::stop_token stop);

    void run(std::stop_token stop);

private:
    bool execute(const Command &command);

    MessengerService &messenger_;
    terminal::LineReader &input_;
    terminal::Output &output_;
};

}
