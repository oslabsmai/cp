#include "application/client/binding.h"

namespace application::client {

MessengerBinding::MessengerBinding(service::messenger::Service &messenger)
    : messenger_(messenger) {}

std::size_t MessengerBinding::login(const std::string &name) {
    return messenger_.login(name);
}

void MessengerBinding::leave() {
    messenger_.leave();
}

std::vector<std::string> MessengerBinding::online() {
    return messenger_.online();
}

models::Delivery MessengerBinding::send(const std::string &to, const std::string &text) {
    return messenger_.send(to, text);
}

models::Message MessengerBinding::sendAfter(const std::string &to,
                                            const std::string &text,
                                            std::chrono::milliseconds delay) {
    return messenger_.sendAfter(to, text, delay);
}

models::Message MessengerBinding::sendAt(const std::string &to,
                                         const std::string &text,
                                         models::TimeOfDay time) {
    return messenger_.sendAt(to, text, time);
}

std::vector<models::Message> MessengerBinding::scheduled() {
    return messenger_.scheduled();
}

void MessengerBinding::cancel(uint32_t id) {
    messenger_.cancel(id);
}

std::optional<models::Notification> MessengerBinding::nextNotification(
        std::stop_token stop, std::chrono::milliseconds timeout) {
    return messenger_.nextNotification(stop, timeout);
}

}
