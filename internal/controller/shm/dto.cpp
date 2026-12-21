#include "controller/shm/dto.h"

namespace controller::shm {

using pkg::shm::ErrorCode;
using pkg::shm::ErrorField;
using pkg::shm::PacketType;

pkg::shm::Packet okReply(uint32_t requestId) {
    return pkg::shm::makePacket(PacketType::Ok, requestId);
}

pkg::shm::Packet messageReply(PacketType type, uint32_t requestId, const models::Message &message) {
    pkg::shm::Packet packet = pkg::shm::makePacket(type, requestId);
    packet.id = message.id;
    packet.createdAt = message.createdAt;
    packet.deliverAt = message.deliverAt;
    pkg::shm::setField(packet.from, message.from);
    pkg::shm::setField(packet.to, message.to);
    pkg::shm::setField(packet.text, message.text);

    return packet;
}

pkg::shm::Packet errorReply(uint32_t requestId, const service::Error &error) {
    pkg::shm::Packet packet = pkg::shm::makePacket(PacketType::Error, requestId);
    ErrorCode code = ErrorCode::Internal;
    ErrorField field = ErrorField::None;

    if (const auto *invalid = dynamic_cast<const service::InvalidInputError *>(&error)) {
        code = ErrorCode::InvalidInput;

        switch (invalid->field()) {
            case service::Field::Login:
                field = ErrorField::Login;
                break;
            case service::Field::Recipient:
                field = ErrorField::Recipient;
                break;
            case service::Field::Text:
                field = ErrorField::Text;
                break;
            case service::Field::Time:
                field = ErrorField::Time;
                break;
        }
    } else if (dynamic_cast<const service::NotFoundError *>(&error)) {
        code = ErrorCode::NotFound;
    } else if (dynamic_cast<const service::ConflictError *>(&error)) {
        code = ErrorCode::Conflict;
    } else if (dynamic_cast<const service::ForbiddenError *>(&error)) {
        code = ErrorCode::Forbidden;
    }

    packet.id = static_cast<uint32_t>(code);
    packet.flags = static_cast<uint32_t>(field);
    pkg::shm::setField(packet.text, code == ErrorCode::Internal ? "internal error" : error.what());

    return packet;
}

}
