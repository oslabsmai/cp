#include "adapters/client/shm/backoff.h"
#include "adapters/client/shm/connection.h"
#include "adapters/client/shm/dto.h"

namespace adapters::client::shm {

std::optional<models::Notification> Connection::nextNotification(
        std::stop_token stop, std::chrono::milliseconds timeout) {
    auto deadline = std::chrono::steady_clock::now() + timeout;
    Backoff backoff;

    while (!stop.stop_requested()) {
        {
            std::lock_guard readLock(readMutex_);
            pump();

            while (!notifications_.empty()) {
                pkg::shm::Packet packet = notifications_.front();
                notifications_.pop_front();

                if (auto notification = toNotification(packet)) {
                    return notification;
                }
            }
        }

        requireServer();

        if (std::chrono::steady_clock::now() >= deadline) {
            return std::nullopt;
        }

        backoff.pause();
    }

    return std::nullopt;
}

}
