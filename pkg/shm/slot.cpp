#include "pkg/shm/slot.h"

#include "pkg/shm/ring.h"

#include <cerrno>
#include <csignal>

namespace pkg::shm {

bool processAlive(int32_t pid) {
    if (pid <= 0) {
        return false;
    }

    return ::kill(pid, 0) == 0 || errno == EPERM;
}

Slot *claim(Region &region, int32_t pid) {
    for (Slot &slot : region.slots) {
        int32_t expected = 0;

        if (slot.pid.compare_exchange_strong(expected, pid, std::memory_order_acq_rel)) {
            reset(slot.up);
            reset(slot.down);
            slot.state.store(kOnline, std::memory_order_release);

            return &slot;
        }
    }

    return nullptr;
}

void release(Slot &slot) {
    slot.state.store(kFree, std::memory_order_release);
    slot.pid.store(0, std::memory_order_release);
}

}
