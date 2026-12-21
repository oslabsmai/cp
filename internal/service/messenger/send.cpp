#include "service/errors.h"
#include "service/messenger/remote.h"
#include "service/messenger/service.h"

namespace service::messenger {

models::Delivery Service::send(const std::string &to, const std::string &text) {
    std::string target = recipient(to);

    if (!models::validText(text)) {
        throw InvalidInputError(Field::Text, "invalid text");
    }

    return remote("send to " + target, [&] { return connection_.send(target, text); });
}

models::Message Service::sendAfter(const std::string &to,
                                   const std::string &text,
                                   std::chrono::milliseconds delay) {
    if (delay.count() <= 0 || delay.count() > models::kMaxDelayMs) {
        throw InvalidInputError(Field::Time, "delay must be within 30 days");
    }

    return schedule(to, text, clock_.now() + delay.count());
}

models::Message Service::sendAt(const std::string &to,
                                const std::string &text,
                                models::TimeOfDay time) {
    if (!time.valid()) {
        throw InvalidInputError(Field::Time, "invalid time of day");
    }

    return schedule(to, text, clock_.nextOccurrence(time));
}

models::Message Service::schedule(const std::string &to,
                                  const std::string &text,
                                  models::Timestamp at) {
    std::string target = recipient(to);

    if (!models::validText(text)) {
        throw InvalidInputError(Field::Text, "invalid text");
    }

    return remote("schedule for " + target, [&] { return connection_.schedule(target, text, at); });
}

std::string Service::recipient(const std::string &to) const {
    requireLogin();

    if (to == "me") {
        return self_;
    }

    if (!models::validLogin(to)) {
        throw InvalidInputError(Field::Recipient, "invalid recipient");
    }

    return to;
}

}
