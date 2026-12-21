#include "adapters/notifier/shm/notifier.h"
#include "pkg/shm/mapping.h"
#include "pkg/shm/protocol.h"
#include "pkg/shm/ring.h"
#include "tests/support/temp_dir.h"

#include <gtest/gtest.h>

TEST(Notifier, WritesNotificationsToTheSessionSlot) {
    support::TempDir dir("notifier");
    pkg::shm::ServerMapping mapping(dir.file("map"));
    pkg::shm::ClientMapping client(dir.file("map"));
    pkg::shm::Outbox outbox(mapping.region());
    outbox.open(0);
    adapters::notifier::shm::Notifier notifier(outbox);

    notifier.delivered(0, {4, "alice", "bob", "hi", 1, 2}, true);
    notifier.shutdown(0);
    notifier.incoming(5, {}, false);

    pkg::shm::Packet packet{};
    ASSERT_TRUE(pkg::shm::pop(client.slot().down, packet));
    EXPECT_EQ(pkg::shm::typeOf(packet), pkg::shm::PacketType::Delivered);
    EXPECT_EQ(packet.requestId, 0u);
    EXPECT_EQ(packet.id, 4u);
    EXPECT_EQ(packet.flags, pkg::shm::kStoredFlag);
    EXPECT_EQ(pkg::shm::field(packet.to), "bob");
    ASSERT_TRUE(pkg::shm::pop(client.slot().down, packet));
    EXPECT_EQ(pkg::shm::typeOf(packet), pkg::shm::PacketType::Shutdown);
    EXPECT_FALSE(pkg::shm::pop(client.slot().down, packet));
}
