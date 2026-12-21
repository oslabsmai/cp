#include "adapters/notifier/shm/notifier.h"

#include "adapters/notifier/shm/dto.h"

namespace adapters::notifier::shm {

using pkg::shm::PacketType;

Notifier::Notifier(pkg::shm::Outbox &outbox) : outbox_(outbox) {}

void Notifier::incoming(models::SessionId session, const models::Message &message, bool stored) {
    push(session, toPacket(PacketType::Incoming, message, stored));
}

void Notifier::delivered(models::SessionId session, const models::Message &message, bool stored) {
    push(session, toPacket(PacketType::Delivered, message, stored));
}

void Notifier::shutdown(models::SessionId session) {
    push(session, pkg::shm::makePacket(PacketType::Shutdown));
}

void Notifier::push(models::SessionId session, const pkg::shm::Packet &packet) {
    if (session >= 0) {
        outbox_.send(static_cast<std::size_t>(session), packet);
    }
}

}
