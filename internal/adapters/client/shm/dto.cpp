#include "adapters/client/shm/dto.h"

#include "adapters/client/errors.h"

namespace adapters::client::shm {

using pkg::shm::PacketType;

pkg::shm::Packet request(PacketType type, const std::string &to, const std::string &text) {
    pkg::shm::Packet packet = pkg::shm::makePacket(type);
    pkg::shm::setField(packet.to, to);
    pkg::shm::setField(packet.text, text);

    return packet;
}

models::Message toMessage(const pkg::shm::Packet &packet) {
    return models::Message{packet.id,
                           pkg::shm::field(packet.from),
                           pkg::shm::field(packet.to),
                           pkg::shm::field(packet.text),
                           packet.createdAt,
                           packet.deliverAt};
}

std::optional<models::Notification> toNotification(const pkg::shm::Packet &packet) {
    using Kind = models::Notification::Kind;
    bool stored = (packet.flags & pkg::shm::kStoredFlag) != 0;

    switch (pkg::shm::typeOf(packet)) {
        case PacketType::Incoming:
            return models::Notification{Kind::Incoming, toMessage(packet), stored};
        case PacketType::Delivered:
            return models::Notification{Kind::Delivered, toMessage(packet), stored};
        case PacketType::Shutdown:
            return models::Notification{Kind::Shutdown, {}, false};
        default:
            return std::nullopt;
    }
}

void raise(const pkg::shm::Packet &packet) {
    using pkg::shm::ErrorCode;
    using pkg::shm::ErrorField;
    std::string reason = "server: " + pkg::shm::field(packet.text);

    switch (static_cast<ErrorCode>(packet.id)) {
        case ErrorCode::InvalidInput: {
            Field field = Field::None;

            switch (static_cast<ErrorField>(packet.flags)) {
                case ErrorField::Login:
                    field = Field::Login;
                    break;
                case ErrorField::Recipient:
                    field = Field::Recipient;
                    break;
                case ErrorField::Text:
                    field = Field::Text;
                    break;
                case ErrorField::Time:
                    field = Field::Time;
                    break;
                case ErrorField::None:
                    break;
            }

            throw InvalidInputError(field, reason);
        }
        case ErrorCode::NotFound:
            throw NotFoundError(reason);
        case ErrorCode::Conflict:
            throw ConflictError(reason);
        case ErrorCode::Forbidden:
            throw ForbiddenError(reason);
        default:
            throw InternalError(reason);
    }
}

}
