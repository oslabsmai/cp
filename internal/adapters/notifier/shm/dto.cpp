#include "adapters/notifier/shm/dto.h"

namespace adapters::notifier::shm {

pkg::shm::Packet toPacket(pkg::shm::PacketType type, const models::Message &message, bool stored) {
    pkg::shm::Packet packet = pkg::shm::makePacket(type);
    packet.id = message.id;
    packet.flags = stored ? pkg::shm::kStoredFlag : 0;
    packet.createdAt = message.createdAt;
    packet.deliverAt = message.deliverAt;
    pkg::shm::setField(packet.from, message.from);
    pkg::shm::setField(packet.to, message.to);
    pkg::shm::setField(packet.text, message.text);

    return packet;
}

}
