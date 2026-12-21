#include "controller/shm/listener.h"
#include "pkg/shm/mapping.h"
#include "pkg/shm/protocol.h"
#include "pkg/shm/ring.h"
#include "service/errors.h"
#include "tests/support/temp_dir.h"

#include <gmock/gmock.h>

using pkg::shm::PacketType;
using testing::_;
using testing::Return;
using testing::Throw;

namespace {

class ChatServiceMock : public controller::shm::ChatService {
public:
    MOCK_METHOD(std::size_t, login, (models::SessionId, const std::string &), (override));
    MOCK_METHOD(void, logout, (models::SessionId), (override));
    MOCK_METHOD(std::vector<std::string>, online, (), (const, override));
    MOCK_METHOD(models::Delivery,
                send,
                (models::SessionId, const std::string &, const std::string &),
                (override));
    MOCK_METHOD(models::Message,
                schedule,
                (models::SessionId, const std::string &, const std::string &, models::Timestamp),
                (override));
    MOCK_METHOD(std::vector<models::Message>, scheduled, (models::SessionId), (const, override));
    MOCK_METHOD(void, cancel, (models::SessionId, uint32_t), (override));
};

class LoggerMock : public controller::shm::Logger {
public:
    MOCK_METHOD(void, info, (const std::string &), (override));
};

class ListenerTest : public testing::Test {
protected:
    pkg::shm::Packet ask(pkg::shm::Packet request) {
        request.requestId = ++lastRequest_;
        EXPECT_TRUE(pkg::shm::push(client.slot().up, request));
        listener.poll();
        outbox.flush();
        pkg::shm::Packet reply{};
        EXPECT_TRUE(pkg::shm::pop(client.slot().down, reply));
        EXPECT_EQ(reply.requestId, lastRequest_);

        return reply;
    }

    support::TempDir dir{"listener"};
    pkg::shm::ServerMapping mapping{dir.file("map")};
    pkg::shm::ClientMapping client{dir.file("map")};
    pkg::shm::Outbox outbox{mapping.region()};
    testing::StrictMock<ChatServiceMock> chat;
    testing::NiceMock<LoggerMock> log;
    controller::shm::Listener listener{mapping.region(), outbox, chat, log};
    uint32_t lastRequest_ = 0;
};

}

TEST_F(ListenerTest, LoginReplyCarriesWaitingCount) {
    EXPECT_CALL(chat, login(0, "alice")).WillOnce(Return(2));
    pkg::shm::Packet request = pkg::shm::makePacket(PacketType::Login);
    pkg::shm::setField(request.from, "alice");
    pkg::shm::Packet reply = ask(request);
    EXPECT_EQ(pkg::shm::typeOf(reply), PacketType::Ok);
    EXPECT_EQ(reply.id, 2u);
}

TEST_F(ListenerTest, ServiceErrorBecomesErrorCode) {
    EXPECT_CALL(chat, schedule(0, "bob", "x", 5))
            .WillOnce(Throw(service::InvalidInputError(service::Field::Time, "passed")));
    pkg::shm::Packet request = pkg::shm::makePacket(PacketType::Schedule);
    pkg::shm::setField(request.to, "bob");
    pkg::shm::setField(request.text, "x");
    request.deliverAt = 5;
    pkg::shm::Packet reply = ask(request);
    EXPECT_EQ(pkg::shm::typeOf(reply), PacketType::Error);
    EXPECT_EQ(reply.id, static_cast<uint32_t>(pkg::shm::ErrorCode::InvalidInput));
    EXPECT_EQ(reply.flags, static_cast<uint32_t>(pkg::shm::ErrorField::Time));
}

TEST_F(ListenerTest, InternalDetailsDoNotLeak) {
    EXPECT_CALL(chat, online()).WillOnce(Throw(service::InternalError("/var/db")));
    pkg::shm::Packet reply = ask(pkg::shm::makePacket(PacketType::Online));
    EXPECT_EQ(reply.id, static_cast<uint32_t>(pkg::shm::ErrorCode::Internal));
    EXPECT_EQ(pkg::shm::field(reply.text), "internal error");
}

TEST_F(ListenerTest, ScheduledListEndsWithListEnd) {
    EXPECT_CALL(chat, scheduled(0))
            .WillOnce(Return(std::vector<models::Message>{{1, "a", "b", "x", 0, 1},
                                                          {2, "a", "c", "y", 0, 2}}));
    pkg::shm::Packet first = ask(pkg::shm::makePacket(PacketType::Scheduled));
    EXPECT_EQ(pkg::shm::typeOf(first), PacketType::Item);
    pkg::shm::Packet packet{};
    ASSERT_TRUE(pkg::shm::pop(client.slot().down, packet));
    EXPECT_EQ(packet.id, 2u);
    ASSERT_TRUE(pkg::shm::pop(client.slot().down, packet));
    EXPECT_EQ(pkg::shm::typeOf(packet), PacketType::ListEnd);
}

TEST_F(ListenerTest, LogoutFreesTheSlot) {
    EXPECT_CALL(chat, logout(0));
    ASSERT_TRUE(pkg::shm::push(client.slot().up, pkg::shm::makePacket(PacketType::Logout)));
    listener.poll();
    EXPECT_EQ(client.slot().pid.load(), 0);
    EXPECT_FALSE(outbox.isOpen(0));
}
