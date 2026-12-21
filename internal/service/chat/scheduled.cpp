#include "service/chat/service.h"
#include "service/chat/storage.h"
#include "service/errors.h"

namespace service::chat {

std::vector<models::Message> Service::scheduled(models::SessionId session) const {
    const std::string &author = loginOf(session);
    return stored("list scheduled of " + author, [&] { return schedule_.byAuthor(author); });
}

void Service::cancel(models::SessionId session, uint32_t id) {
    const std::string &author = loginOf(session);
    std::string operation = "cancel #" + std::to_string(id);
    std::optional<models::Message> message = stored(operation, [&] { return schedule_.find(id); });

    if (!message) {
        throw NotFoundError("no scheduled message #" + std::to_string(id));
    }

    if (message->from != author) {
        throw ForbiddenError("message #" + std::to_string(id) + " belongs to another user");
    }

    stored(operation, [&] { schedule_.remove(id); });
}

std::size_t Service::pending() const {
    return stored("count scheduled", [&] { return schedule_.size(); });
}

}
