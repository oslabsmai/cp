#pragma once
#include "controller/console/interfaces.h"
#include "controller/console/terminal/output.h"

#include <functional>
#include <stop_token>

namespace controller::console {

class Printer {
public:
    Printer(MessengerService &messenger,
            terminal::Output &output,
            std::function<void()> onServerGone);

    void run(std::stop_token stop);

    void drain();

private:
    bool show(const models::Notification &notification);

    MessengerService &messenger_;
    terminal::Output &output_;
    std::function<void()> onServerGone_;
};

}
