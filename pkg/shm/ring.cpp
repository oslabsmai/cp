#include "pkg/shm/ring.h"

namespace pkg::shm {

bool push(Ring &ring, const Packet &packet) {
    uint32_t head = ring.head.load(std::memory_order_relaxed);
    uint32_t tail = ring.tail.load(std::memory_order_acquire);

    if (head - tail >= kRingSize) {
        return false;
    }

    ring.items[head % kRingSize] = packet;
    ring.head.store(head + 1, std::memory_order_release);

    return true;
}

bool pop(Ring &ring, Packet &packet) {
    uint32_t tail = ring.tail.load(std::memory_order_relaxed);
    uint32_t head = ring.head.load(std::memory_order_acquire);

    if (tail == head) {
        return false;
    }

    packet = ring.items[tail % kRingSize];
    ring.tail.store(tail + 1, std::memory_order_release);

    return true;
}

void reset(Ring &ring) {
    ring.head.store(0, std::memory_order_relaxed);
    ring.tail.store(0, std::memory_order_relaxed);
}

}
