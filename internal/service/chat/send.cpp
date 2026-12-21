#include "service/chat/service.h"
#include "service/chat/storage.h"
#include "service/errors.h"

namespace service::chat {

models::Delivery Service::send(models::SessionId session,
                               const std::string &to,
                               const std::string &text) {
    models::Message message = compose(session, to, text);
    return deliver(message);
}

models::Message Service::schedule(models::SessionId session,
                                  const std::string &to,
                                  const std::string &text,
                                  models::Timestamp at) {
    models::Message message = compose(session, to, text);

    if (at <= message.createdAt) {
        throw InvalidInputError(Field::Time, "delivery time has passed");
    }

    if (at - message.createdAt > models::kMaxDelayMs) {
        throw InvalidInputError(Field::Time, "delay exceeds 30 days");
    }

    message.deliverAt = at;

    return stored("schedule for " + to, [&] { return schedule_.add(std::move(message)); });
}

models::Message Service::compose(models::SessionId session,
                                 const std::string &to,
                                 const std::string &text) const {
    const std::string &from = loginOf(session);

    if (!models::validLogin(to)) {
        throw InvalidInputError(Field::Recipient, "invalid recipient");
    }

    if (!models::validText(text)) {
        throw InvalidInputError(Field::Text, "invalid text");
    }

    if (!stored("find " + to, [&] { return users_.exists(to); })) {
        throw NotFoundError("user " + to + " is not registered");
    }

    models::Timestamp now = clock_.now();

    return models::Message{0, from, to, text, now, now};
}

}
