#include "application/server/bindings.h"

namespace application::server {

ChatBinding::ChatBinding(service::chat::Service &chat) : chat_(chat) {}

std::size_t ChatBinding::login(models::SessionId session, const std::string &name) {
    return chat_.login(session, name);
}

void ChatBinding::logout(models::SessionId session) {
    chat_.logout(session);
}

std::vector<std::string> ChatBinding::online() const {
    return chat_.online();
}

models::Delivery ChatBinding::send(models::SessionId session,
                                   const std::string &to,
                                   const std::string &text) {
    return chat_.send(session, to, text);
}

models::Message ChatBinding::schedule(models::SessionId session,
                                      const std::string &to,
                                      const std::string &text,
                                      models::Timestamp at) {
    return chat_.schedule(session, to, text, at);
}

std::vector<models::Message> ChatBinding::scheduled(models::SessionId session) const {
    return chat_.scheduled(session);
}

void ChatBinding::cancel(models::SessionId session, uint32_t id) {
    chat_.cancel(session, id);
}

std::vector<models::DeliveryReport> ChatBinding::deliverDue() {
    return chat_.deliverDue();
}

}
