#include "controller/shm/dto.h"
#include "controller/shm/listener.h"

namespace controller::shm {

using pkg::shm::PacketType;

bool Listener::handle(std::size_t slot, const pkg::shm::Packet &packet) {
    auto session = static_cast<models::SessionId>(slot);
    uint32_t id = packet.requestId;

    try {
        switch (pkg::shm::typeOf(packet)) {
            case PacketType::Logout:
                return false;
            case PacketType::Ping:
                reply(slot, pkg::shm::makePacket(PacketType::Pong, id));
                break;
            case PacketType::Login: {
                std::string name = pkg::shm::field(packet.from);
                pkg::shm::Packet ok = okReply(id);
                ok.id = static_cast<uint32_t>(chat_.login(session, name));
                reply(slot, ok);
                names_[slot] = name;
                log_.info(name + " вошёл");

                break;
            }
            case PacketType::Send: {
                models::Delivery delivery = chat_.send(
                        session, pkg::shm::field(packet.to), pkg::shm::field(packet.text));
                pkg::shm::Packet ok = okReply(id);
                ok.flags = delivery == models::Delivery::Stored ? pkg::shm::kStoredFlag : 0;
                reply(slot, ok);

                break;
            }
            case PacketType::Schedule: {
                models::Message message = chat_.schedule(session,
                                                         pkg::shm::field(packet.to),
                                                         pkg::shm::field(packet.text),
                                                         packet.deliverAt);
                reply(slot, messageReply(PacketType::Ok, id, message));
                log_.info(message.from + " запланировал #" + std::to_string(message.id) + " для " +
                          message.to);

                break;
            }
            case PacketType::Scheduled:
                for (const models::Message &message : chat_.scheduled(session)) {
                    reply(slot, messageReply(PacketType::Item, id, message));
                }

                reply(slot, pkg::shm::makePacket(PacketType::ListEnd, id));

                break;
            case PacketType::Cancel:
                chat_.cancel(session, packet.id);
                reply(slot, okReply(id));
                log_.info(names_[slot] + " отменил #" + std::to_string(packet.id));

                break;
            case PacketType::Online: {
                std::string names;

                for (const std::string &name : chat_.online()) {
                    names += (names.empty() ? "" : " ") + name;
                }

                pkg::shm::Packet ok = okReply(id);
                pkg::shm::setField(ok.text, names);
                reply(slot, ok);

                break;
            }
            default:
                reply(slot,
                      errorReply(
                              id,
                              service::InvalidInputError(service::Field::Text, "unknown request")));
        }
    } catch (const service::Error &error) {
        if (dynamic_cast<const service::InternalError *>(&error)) {
            log_.info(std::string("ошибка: ") + error.what());
        }

        reply(slot, errorReply(id, error));
    }

    return true;
}

}
