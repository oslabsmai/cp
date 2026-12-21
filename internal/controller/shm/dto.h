#pragma once
#include "models/message.h"
#include "pkg/shm/protocol.h"
#include "service/errors.h"

namespace controller::shm {

pkg::shm::Packet okReply(uint32_t requestId);

pkg::shm::Packet messageReply(pkg::shm::PacketType type,
                              uint32_t requestId,
                              const models::Message &message);

pkg::shm::Packet errorReply(uint32_t requestId, const service::Error &error);

}
