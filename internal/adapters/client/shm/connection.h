#pragma once
#include "pkg/shm/mapping.h"
#include "pkg/shm/protocol.h"
#include "service/messenger/interfaces.h"

#include <chrono>
#include <deque>
#include <memory>
#include <mutex>

namespace adapters::client::shm {

class Connection final : public service::messenger::Connection {
public:
    Connection(const std::string &path, std::chrono::milliseconds timeout);

    ~Connection() override;

    std::size_t login(const std::string &name) override;

    models::Delivery send(const std::string &to, const std::string &text) override;

    models::Message schedule(const std::string &to,
                             const std::string &text,
                             models::Timestamp at) override;

    std::vector<models::Message> scheduled() override;

    void cancel(uint32_t id) override;

    std::vector<std::string> online() override;

    void logout() override;

    std::optional<models::Notification> nextNotification(
            std::stop_token stop, std::chrono::milliseconds timeout) override;

    void ping();

private:
    std::vector<pkg::shm::Packet> call(const pkg::shm::Packet &request, bool list);

    void write(const pkg::shm::Packet &packet);

    void pump();

    void requireServer() const;

    std::unique_ptr<pkg::shm::ClientMapping> mapping_;
    std::chrono::milliseconds timeout_;
    std::mutex callMutex_;
    std::mutex readMutex_;
    uint32_t lastRequest_ = 0;
    uint32_t pending_ = 0;
    std::vector<pkg::shm::Packet> replies_;
    std::deque<pkg::shm::Packet> notifications_;
    bool closed_ = false;
};

}
