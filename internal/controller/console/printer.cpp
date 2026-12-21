#include "controller/console/printer.h"

#include "controller/console/format.h"
#include "service/errors.h"

namespace controller::console {

Printer::Printer(MessengerService &messenger,
                 terminal::Output &output,
                 std::function<void()> onServerGone)
    : messenger_(messenger),
      output_(output),
      onServerGone_(std::move(onServerGone)) {}

void Printer::run(std::stop_token stop) {
    while (!stop.stop_requested()) {
        std::optional<models::Notification> notification;

        try {
            notification = messenger_.nextNotification(stop, std::chrono::milliseconds(100));
        } catch (const service::Error &) {
            output_.print("! Связь с сервером потеряна");
            onServerGone_();

            return;
        }

        if (notification && !show(*notification)) {
            return;
        }
    }
}

void Printer::drain() {
    try {
        while (auto notification = messenger_.nextNotification({}, std::chrono::milliseconds(0))) {
            if (!show(*notification)) {
                return;
            }
        }
    } catch (const service::Error &) {
    }
}

bool Printer::show(const models::Notification &notification) {
    output_.print(formatNotification(notification));

    if (notification.kind == models::Notification::Kind::Shutdown) {
        onServerGone_();
        return false;
    }

    return true;
}

}
