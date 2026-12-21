#include "adapters/client/shm/connection.h"

#include "adapters/client/errors.h"
#include "adapters/client/shm/backoff.h"
#include "adapters/client/shm/dto.h"
#include "pkg/shm/errors.h"
#include "pkg/shm/ring.h"

namespace adapters::client::shm {
namespace {

using Clock = std::chrono::steady_clock;

}

Connection::Connection(const std::string &path, std::chrono::milliseconds timeout)
    : timeout_(timeout) {
    try {
        mapping_ = std::make_unique<pkg::shm::ClientMapping>(path);
    } catch (const pkg::shm::NotRunningError &error) {
        throw UnavailableError(std::string("connect: ") + error.what());
    } catch (const pkg::shm::NoFreeSlotError &error) {
        throw UnavailableError(std::string("connect: ") + error.what());
    } catch (const pkg::shm::Error &error) {
        throw InternalError(std::string("connect: ") + error.what());
    }
}

Connection::~Connection() {
    try {
        logout();
    } catch (const Error &) {
    }
}

std::vector<pkg::shm::Packet> Connection::call(const pkg::shm::Packet &request, bool list) {
    std::lock_guard callLock(callMutex_);

    if (closed_) {
        throw UnavailableError("connection is closed");
    }

    {
        std::lock_guard readLock(readMutex_);
        pending_ = ++lastRequest_;
        replies_.clear();
    }

    pkg::shm::Packet packet = request;
    packet.requestId = lastRequest_;
    write(packet);
    auto deadline = Clock::now() + timeout_;
    Backoff backoff;

    while (true) {
        {
            std::lock_guard readLock(readMutex_);
            pump();

            if (!replies_.empty()) {
                pkg::shm::PacketType last = pkg::shm::typeOf(replies_.back());

                if (last == pkg::shm::PacketType::Error) {
                    raise(replies_.back());
                }

                if (!list || last == pkg::shm::PacketType::ListEnd) {
                    pending_ = 0;
                    return std::move(replies_);
                }
            }
        }

        requireServer();

        if (Clock::now() >= deadline) {
            throw UnavailableError("server did not answer in time");
        }

        backoff.pause();
    }
}

void Connection::write(const pkg::shm::Packet &packet) {
    auto deadline = Clock::now() + timeout_;
    Backoff backoff;

    while (!pkg::shm::push(mapping_->slot().up, packet)) {
        requireServer();

        if (Clock::now() >= deadline) {
            throw UnavailableError("server does not read requests");
        }

        backoff.pause();
    }
}

void Connection::pump() {
    pkg::shm::Packet packet;

    while (pkg::shm::pop(mapping_->slot().down, packet)) {
        if (packet.requestId == 0) {
            notifications_.push_back(packet);
        } else if (packet.requestId == pending_) {
            replies_.push_back(packet);
        }
    }
}

void Connection::requireServer() const {
    if (!mapping_->serverAlive()) {
        throw UnavailableError("server stopped");
    }
}

}
