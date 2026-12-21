#pragma once
#include "controller/cron/interfaces.h"
#include "controller/shm/interfaces.h"
#include "service/chat/service.h"

namespace application::server {

class ChatBinding : public controller::shm::ChatService, public controller::cron::DeliveryService {
public:
    explicit ChatBinding(service::chat::Service &chat);

    std::size_t login(models::SessionId session, const std::string &name) override;

    void logout(models::SessionId session) override;

    std::vector<std::string> online() const override;

    models::Delivery send(models::SessionId session,
                          const std::string &to,
                          const std::string &text) override;

    models::Message schedule(models::SessionId session,
                             const std::string &to,
                             const std::string &text,
                             models::Timestamp at) override;

    std::vector<models::Message> scheduled(models::SessionId session) const override;

    void cancel(models::SessionId session, uint32_t id) override;

    std::vector<models::DeliveryReport> deliverDue() override;

private:
    service::chat::Service &chat_;
};

}
