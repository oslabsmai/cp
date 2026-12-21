#include "service/errors.h"
#include "service/messenger/remote.h"
#include "service/messenger/service.h"

namespace service::messenger {

std::size_t Service::login(const std::string &name) {
    if (!self_.empty()) {
        throw ConflictError("already logged in as " + self_);
    }

    if (!models::validLogin(name)) {
        throw InvalidInputError(Field::Login, "invalid login");
    }

    std::size_t waiting = remote("login " + name, [&] { return connection_.login(name); });
    self_ = name;

    return waiting;
}

void Service::leave() {
    if (self_.empty()) {
        return;
    }

    self_.clear();

    try {
        connection_.logout();
    } catch (const adapters::client::Error &) {
    }
}

std::vector<std::string> Service::online() {
    requireLogin();
    return remote("online", [&] { return connection_.online(); });
}

std::optional<models::Notification> Service::nextNotification(std::stop_token stop,
                                                              std::chrono::milliseconds timeout) {
    return remote("notifications", [&] { return connection_.nextNotification(stop, timeout); });
}

void Service::requireLogin() const {
    if (self_.empty()) {
        throw ForbiddenError("not logged in");
    }
}

}
