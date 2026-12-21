#pragma once
#include "controller/shm/interfaces.h"
#include "pkg/shm/layout.h"
#include "pkg/shm/outbox.h"

#include <array>
#include <chrono>
#include <string>

namespace controller::shm {

class Listener {
public:
    Listener(pkg::shm::Region &region, pkg::shm::Outbox &outbox, ChatService &chat, Logger &log);

    bool poll();

private:
    bool handle(std::size_t slot, const pkg::shm::Packet &packet);

    void reply(std::size_t slot, const pkg::shm::Packet &packet);

    void drop(std::size_t slot);

    pkg::shm::Region &region_;
    pkg::shm::Outbox &outbox_;
    ChatService &chat_;
    Logger &log_;
    std::array<int32_t, pkg::shm::kSlots> owner_{};
    std::array<std::string, pkg::shm::kSlots> names_{};
    std::chrono::steady_clock::time_point lastCheck_{};
};

}
