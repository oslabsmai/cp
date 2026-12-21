#pragma once
#include "pkg/shm/layout.h"

#include <array>
#include <chrono>
#include <deque>

namespace pkg::shm {

class Outbox {
public:
    explicit Outbox(Region &region);

    void open(std::size_t slot);

    void close(std::size_t slot);

    bool isOpen(std::size_t slot) const;

    void send(std::size_t slot, const Packet &packet);

    bool flush();

    void drain(std::chrono::milliseconds timeout);

private:
    Region &region_;
    std::array<bool, kSlots> open_{};
    std::array<std::deque<Packet>, kSlots> backlog_;
};

}
