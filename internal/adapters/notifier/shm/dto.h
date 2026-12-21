#pragma once
#include "models/message.h"
#include "pkg/shm/protocol.h"

namespace adapters::notifier::shm {

pkg::shm::Packet toPacket(pkg::shm::PacketType type, const models::Message &message, bool stored);

}
