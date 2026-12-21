#include "controller/shm/listener.h"

#include "pkg/shm/ring.h"
#include "pkg/shm/slot.h"

namespace controller::shm {

Listener::Listener(pkg::shm::Region &region,
                   pkg::shm::Outbox &outbox,
                   ChatService &chat,
                   Logger &log)
    : region_(region),
      outbox_(outbox),
      chat_(chat),
      log_(log) {}

bool Listener::poll() {
    bool busy = false;
    auto now = std::chrono::steady_clock::now();
    bool checkAlive = now - lastCheck_ >= std::chrono::milliseconds(100);

    if (checkAlive) {
        lastCheck_ = now;
    }

    for (std::size_t i = 0; i < pkg::shm::kSlots; ++i) {
        pkg::shm::Slot &slot = region_.slots[i];
        int32_t pid = slot.pid.load(std::memory_order_acquire);

        if (pid == 0) {
            continue;
        }

        if (slot.state.load(std::memory_order_acquire) != pkg::shm::kOnline) {
            if (checkAlive && !pkg::shm::processAlive(pid)) {
                pkg::shm::release(slot);
            }

            continue;
        }

        if (owner_[i] != pid || !outbox_.isOpen(i)) {
            owner_[i] = pid;
            outbox_.open(i);
        }

        pkg::shm::Packet packet;
        bool connected = true;

        while (connected && pkg::shm::pop(slot.up, packet)) {
            busy = true;
            connected = handle(i, packet);
        }

        if (connected && checkAlive && !pkg::shm::processAlive(pid)) {
            connected = false;
        }

        if (!connected) {
            drop(i);
        }
    }

    return busy;
}

void Listener::reply(std::size_t slot, const pkg::shm::Packet &packet) {
    outbox_.send(slot, packet);
}

void Listener::drop(std::size_t slot) {
    chat_.logout(static_cast<models::SessionId>(slot));

    if (!names_[slot].empty()) {
        log_.info(names_[slot] + " вышел");
        names_[slot].clear();
    }

    owner_[slot] = 0;
    outbox_.close(slot);
    pkg::shm::release(region_.slots[slot]);
}

}
