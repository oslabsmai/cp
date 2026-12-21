#include "adapters/client/errors.h"
#include "adapters/client/shm/connection.h"
#include "adapters/client/shm/dto.h"

namespace adapters::client::shm {

using pkg::shm::PacketType;

std::size_t Connection::login(const std::string &name) {
    pkg::shm::Packet packet = request(PacketType::Login);
    pkg::shm::setField(packet.from, name);

    return call(packet, false).front().id;
}

models::Delivery Connection::send(const std::string &to, const std::string &text) {
    pkg::shm::Packet reply = call(request(PacketType::Send, to, text), false).front();
    return (reply.flags & pkg::shm::kStoredFlag) != 0 ? models::Delivery::Stored
                                                      : models::Delivery::Online;
}

models::Message Connection::schedule(const std::string &to,
                                     const std::string &text,
                                     models::Timestamp at) {
    pkg::shm::Packet packet = request(PacketType::Schedule, to, text);
    packet.deliverAt = at;

    return toMessage(call(packet, false).front());
}

std::vector<models::Message> Connection::scheduled() {
    std::vector<models::Message> messages;

    for (const pkg::shm::Packet &packet : call(request(PacketType::Scheduled), true)) {
        if (pkg::shm::typeOf(packet) == PacketType::Item) {
            messages.push_back(toMessage(packet));
        }
    }

    return messages;
}

void Connection::cancel(uint32_t id) {
    pkg::shm::Packet packet = request(PacketType::Cancel);
    packet.id = id;
    call(packet, false);
}

std::vector<std::string> Connection::online() {
    std::string names = pkg::shm::field(call(request(PacketType::Online), false).front().text);
    std::vector<std::string> result;
    std::size_t start = 0;

    while (start < names.size()) {
        std::size_t end = names.find(' ', start);
        result.push_back(names.substr(start, end - start));

        if (end == std::string::npos) {
            break;
        }

        start = end + 1;
    }

    return result;
}

void Connection::ping() {
    call(request(PacketType::Ping), false);
}

void Connection::logout() {
    std::lock_guard callLock(callMutex_);

    if (closed_) {
        return;
    }

    closed_ = true;
    write(request(PacketType::Logout));
}

}
