#pragma once
#include "pkg/shm/outbox.h"
#include "service/chat/interfaces.h"

namespace adapters::notifier::shm {

class Notifier : public service::chat::Notifier {
public:
    explicit Notifier(pkg::shm::Outbox &outbox);

    void incoming(models::SessionId session, const models::Message &message, bool stored) override;

    void delivered(models::SessionId session, const models::Message &message, bool stored) override;

    void shutdown(models::SessionId session) override;

private:
    void push(models::SessionId session, const pkg::shm::Packet &packet);

    pkg::shm::Outbox &outbox_;
};

}
