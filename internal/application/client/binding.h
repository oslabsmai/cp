#pragma once
#include "controller/console/interfaces.h"
#include "service/messenger/service.h"

namespace application::client {

class MessengerBinding : public controller::console::MessengerService {
public:
    explicit MessengerBinding(service::messenger::Service &messenger);

    std::size_t login(const std::string &name) override;

    void leave() override;

    std::vector<std::string> online() override;

    models::Delivery send(const std::string &to, const std::string &text) override;

    models::Message sendAfter(const std::string &to,
                              const std::string &text,
                              std::chrono::milliseconds delay) override;

    models::Message sendAt(const std::string &to,
                           const std::string &text,
                           models::TimeOfDay time) override;

    std::vector<models::Message> scheduled() override;

    void cancel(uint32_t id) override;

    std::optional<models::Notification> nextNotification(
            std::stop_token stop, std::chrono::milliseconds timeout) override;

private:
    service::messenger::Service &messenger_;
};

}
