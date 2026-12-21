#include "service/chat/service.h"
#include "service/chat/storage.h"
#include "service/errors.h"

namespace service::chat {

std::size_t Service::login(models::SessionId session, const std::string &name) {
    if (sessions_.contains(session)) {
        throw ConflictError("session " + std::to_string(session) + " is already logged in");
    }

    if (!models::validLogin(name)) {
        throw InvalidInputError(Field::Login, "invalid login");
    }

    if (online_.contains(name)) {
        throw ConflictError("user " + name + " is already online");
    }

    std::vector<models::Message> waiting = stored("login " + name, [&] {
        if (!users_.exists(name)) {
            users_.add(name);
        }

        return mailbox_.take(name);
    });

    sessions_[session] = name;
    online_[name] = session;

    for (const models::Message &message : waiting) {
        notifier_.incoming(session, message, true);
    }

    return waiting.size();
}

void Service::logout(models::SessionId session) {
    auto it = sessions_.find(session);

    if (it == sessions_.end()) {
        return;
    }

    online_.erase(it->second);
    sessions_.erase(it);
}

std::vector<std::string> Service::online() const {
    std::vector<std::string> names;

    for (const auto &[name, session] : online_) {
        names.push_back(name);
    }

    return names;
}

void Service::shutdown() {
    for (const auto &[session, name] : sessions_) {
        notifier_.shutdown(session);
    }
}

const std::string &Service::loginOf(models::SessionId session) const {
    auto it = sessions_.find(session);

    if (it == sessions_.end()) {
        throw ForbiddenError("session " + std::to_string(session) + " is not logged in");
    }

    return it->second;
}

}
