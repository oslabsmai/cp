#include "pkg/shm/errors.h"
#include "pkg/shm/mapping.h"
#include "pkg/shm/outbox.h"
#include "pkg/shm/protocol.h"
#include "pkg/shm/ring.h"
#include "pkg/shm/slot.h"
#include "tests/support/temp_dir.h"

#include <gtest/gtest.h>

#include <memory>

using namespace pkg::shm;

namespace {

Packet numbered(uint32_t id) {
    Packet packet = makePacket(PacketType::Cancel);
    packet.id = id;

    return packet;
}

}

TEST(Ring, FifoWithWrapAround) {
    static Ring ring;
    reset(ring);
    Packet out{};
    EXPECT_FALSE(pop(ring, out));

    for (int round = 0; round < 3; ++round) {
        for (uint32_t i = 0; i < kRingSize; ++i) {
            ASSERT_TRUE(push(ring, numbered(i)));
        }

        EXPECT_FALSE(push(ring, numbered(999)));

        for (uint32_t i = 0; i < kRingSize; ++i) {
            ASSERT_TRUE(pop(ring, out));
            EXPECT_EQ(out.id, i);
        }
    }
}

TEST(Fields, TruncateAndRead) {
    Packet packet = makePacket(PacketType::Send);
    setField(packet.to, std::string(100, 'x'));
    EXPECT_EQ(field(packet.to).size(), kNameSize - 1);
    setField(packet.text, "привет");
    EXPECT_EQ(field(packet.text), "привет");
}

TEST(Mapping, OneServerPerFile) {
    support::TempDir dir("mapping");
    ServerMapping server(dir.file("map"));
    EXPECT_THROW(ServerMapping second(dir.file("map")), AlreadyRunningError);
    EXPECT_THROW(ClientMapping(dir.file("other")), NotRunningError);
    EXPECT_THROW(ClientMapping(dir.path().string()), SystemError);
    std::filesystem::create_directory(dir.path() / "folder");
    EXPECT_THROW(ServerMapping(dir.file("folder")), SystemError);
}

TEST(Mapping, ClientsClaimDistinctSlotsUntilFull) {
    support::TempDir dir("slots");
    ServerMapping server(dir.file("map"));
    std::vector<std::unique_ptr<ClientMapping>> clients;

    for (std::size_t i = 0; i < kSlots; ++i) {
        clients.push_back(std::make_unique<ClientMapping>(dir.file("map")));
    }

    EXPECT_NE(&clients[0]->slot(), &clients[1]->slot());
    EXPECT_THROW(ClientMapping(dir.file("map")), NoFreeSlotError);
    release(clients[3]->slot());
    EXPECT_NO_THROW(ClientMapping(dir.file("map")));
}

TEST(Mapping, ClientNoticesServerStop) {
    support::TempDir dir("stop");
    auto server = std::make_unique<ServerMapping>(dir.file("map"));
    ClientMapping client(dir.file("map"));
    EXPECT_TRUE(client.serverAlive());
    server.reset();
    EXPECT_FALSE(client.serverAlive());
    ServerMapping restarted(dir.file("map"));
    EXPECT_FALSE(client.serverAlive());
}

TEST(Outbox, BacklogWaitsForSpace) {
    support::TempDir dir("outbox");
    ServerMapping server(dir.file("map"));
    ClientMapping client(dir.file("map"));
    Outbox outbox(server.region());
    outbox.send(0, numbered(1));
    outbox.open(0);

    for (uint32_t i = 0; i < kRingSize * 2; ++i) {
        outbox.send(0, numbered(i));
    }

    Packet packet{};

    for (uint32_t i = 0; i < kRingSize * 2; ++i) {
        if (!pop(client.slot().down, packet)) {
            EXPECT_TRUE(outbox.flush());
            ASSERT_TRUE(pop(client.slot().down, packet));
        }

        EXPECT_EQ(packet.id, i);
    }

    EXPECT_FALSE(outbox.flush());
}
