#include "adapters/client/errors.h"
#include "adapters/client/shm/connection.h"
#include "pkg/shm/mapping.h"
#include "pkg/shm/protocol.h"
#include "pkg/shm/ring.h"
#include "tests/support/temp_dir.h"

#include <gtest/gtest.h>

#include <functional>
#include <thread>

using adapters::client::shm::Connection;
using pkg::shm::PacketType;
using namespace std::chrono_literals;

namespace {

class FakeServer {
public:
    using Answer = std::function<std::vector<pkg::shm::Packet>(const pkg::shm::Packet &)>;

    FakeServer(const std::string &path, Answer answer)
        : mapping_(path),
          answer_(std::move(answer)),
          thread_([this](std::stop_token stop) { serve(stop); }) {}

    pkg::shm::Region &region() {
        return mapping_.region();
    }

private:
    void serve(std::stop_token stop) {
        while (!stop.stop_requested()) {
            for (pkg::shm::Slot &slot : mapping_.region().slots) {
                pkg::shm::Packet request;

                while (slot.pid.load() != 0 && pkg::shm::pop(slot.up, request)) {
                    for (pkg::shm::Packet reply : answer_(request)) {
                        if (reply.requestId == 0 &&
                            pkg::shm::typeOf(reply) < PacketType::Incoming) {
                            reply.requestId = request.requestId;
                        }

                        pkg::shm::push(slot.down, reply);
                    }
                }
            }

            std::this_thread::sleep_for(50us);
        }
    }

    pkg::shm::ServerMapping mapping_;
    Answer answer_;
    std::jthread thread_;
};

pkg::shm::Packet error(pkg::shm::ErrorCode code,
                       pkg::shm::ErrorField field = pkg::shm::ErrorField::None) {
    pkg::shm::Packet packet = pkg::shm::makePacket(PacketType::Error);
    packet.id = static_cast<uint32_t>(code);
    packet.flags = static_cast<uint32_t>(field);

    return packet;
}

}

TEST(Connection, NoServerIsUnavailable) {
    support::TempDir dir("noserver");
    EXPECT_THROW(Connection(dir.file("map"), 100ms), adapters::client::UnavailableError);
}

TEST(Connection, RepliesAreMatchedAndNotificationsQueued) {
    support::TempDir dir("connection");
    FakeServer server(dir.file("map"), [](const pkg::shm::Packet &request) {
        std::vector<pkg::shm::Packet> replies;
        pkg::shm::Packet incoming = pkg::shm::makePacket(PacketType::Incoming);
        pkg::shm::setField(incoming.from, "bob");
        incoming.flags = pkg::shm::kStoredFlag;
        replies.push_back(incoming);
        pkg::shm::Packet ok = pkg::shm::makePacket(PacketType::Ok);
        ok.id = request.id + 7;
        replies.push_back(ok);

        return replies;
    });

    Connection connection(dir.file("map"), 1s);
    EXPECT_EQ(connection.login("alice"), 7u);
    auto notification = connection.nextNotification({}, 100ms);
    ASSERT_TRUE(notification);
    EXPECT_EQ(notification->kind, models::Notification::Kind::Incoming);
    EXPECT_EQ(notification->message.from, "bob");
    EXPECT_TRUE(notification->stored);
}

TEST(Connection, ErrorRepliesBecomeClientErrors) {
    support::TempDir dir("errors");
    FakeServer server(dir.file("map"), [](const pkg::shm::Packet &request) {
        switch (pkg::shm::typeOf(request)) {
            case PacketType::Send:
                return std::vector{error(pkg::shm::ErrorCode::NotFound)};
            case PacketType::Cancel:
                return std::vector{error(pkg::shm::ErrorCode::Forbidden)};
            default:
                return std::vector{
                        error(pkg::shm::ErrorCode::InvalidInput, pkg::shm::ErrorField::Time)};
        }
    });

    Connection connection(dir.file("map"), 1s);
    EXPECT_THROW(connection.send("bob", "x"), adapters::client::NotFoundError);
    EXPECT_THROW(connection.cancel(1), adapters::client::ForbiddenError);

    try {
        connection.schedule("bob", "x", 1);
        FAIL() << "expected InvalidInputError";
    } catch (const adapters::client::InvalidInputError &e) {
        EXPECT_EQ(e.field(), adapters::client::Field::Time);
    }
}

TEST(Connection, ListCollectsItemsUntilListEnd) {
    support::TempDir dir("list");
    FakeServer server(dir.file("map"), [](const pkg::shm::Packet &) {
        pkg::shm::Packet item = pkg::shm::makePacket(PacketType::Item);
        item.id = 5;
        pkg::shm::setField(item.to, "bob");

        return std::vector{item, item, pkg::shm::makePacket(PacketType::ListEnd)};
    });

    Connection connection(dir.file("map"), 1s);
    std::vector<models::Message> messages = connection.scheduled();
    ASSERT_EQ(messages.size(), 2u);
    EXPECT_EQ(messages[0].to, "bob");
}

TEST(Connection, SilentServerTimesOut) {
    support::TempDir dir("silent");
    FakeServer server(dir.file("map"),
                      [](const pkg::shm::Packet &) { return std::vector<pkg::shm::Packet>{}; });
    Connection connection(dir.file("map"), 50ms);
    EXPECT_THROW(connection.online(), adapters::client::UnavailableError);
}

TEST(Connection, StoppedServerIsNoticed) {
    support::TempDir dir("stopped");
    auto server = std::make_unique<FakeServer>(dir.file("map"), [](const pkg::shm::Packet &) {
        return std::vector<pkg::shm::Packet>{};
    });

    Connection connection(dir.file("map"), 1s);
    server.reset();
    EXPECT_THROW(connection.nextNotification({}, 50ms), adapters::client::UnavailableError);
}
