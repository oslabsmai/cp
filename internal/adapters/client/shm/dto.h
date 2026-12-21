#pragma once
#include "models/message.h"
#include "models/notification.h"
#include "pkg/shm/protocol.h"

#include <optional>
#include <string>

namespace adapters::client::shm {

pkg::shm::Packet request(pkg::shm::PacketType type,
                         const std::string &to = {},
                         const std::string &text = {});

models::Message toMessage(const pkg::shm::Packet &packet);

std::optional<models::Notification> toNotification(const pkg::shm::Packet &packet);

[[noreturn]] void raise(const pkg::shm::Packet &packet);

}
