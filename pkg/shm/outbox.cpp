#include "pkg/shm/outbox.h"

#include "pkg/shm/ring.h"

#include <thread>

namespace pkg::shm {

Outbox::Outbox(Region &region) : region_(region) {}

void Outbox::open(std::size_t slot) {
    open_.at(slot) = true;
    backlog_.at(slot).clear();
}

void Outbox::close(std::size_t slot) {
    open_.at(slot) = false;
    backlog_.at(slot).clear();
}

bool Outbox::isOpen(std::size_t slot) const {
    return slot < kSlots && open_[slot];
}

void Outbox::send(std::size_t slot, const Packet &packet) {
    if (!isOpen(slot)) {
        return;
    }

    if (backlog_[slot].empty() && push(region_.slots[slot].down, packet)) {
        return;
    }

    backlog_[slot].push_back(packet);
}

bool Outbox::flush() {
    bool sent = false;

    for (std::size_t slot = 0; slot < kSlots; ++slot) {
        auto &backlog = backlog_[slot];

        while (!backlog.empty() && push(region_.slots[slot].down, backlog.front())) {
            backlog.pop_front();
            sent = true;
        }
    }

    return sent;
}

void Outbox::drain(std::chrono::milliseconds timeout) {
    auto deadline = std::chrono::steady_clock::now() + timeout;

    while (std::chrono::steady_clock::now() < deadline) {
        flush();
        bool empty = true;

        for (const auto &backlog : backlog_) {
            empty = empty && backlog.empty();
        }

        if (empty) {
            return;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

}
