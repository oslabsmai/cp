#include "adapters/client/shm/connection.h"
#include "adapters/clock/system/clock.h"
#include "adapters/notifier/shm/notifier.h"
#include "adapters/repository/sqlite/database.h"
#include "adapters/repository/sqlite/mailbox_repository.h"
#include "adapters/repository/sqlite/schedule_repository.h"
#include "adapters/repository/sqlite/user_repository.h"
#include "application/server/bindings.h"
#include "controller/cron/scheduler.h"
#include "controller/shm/listener.h"
#include "pkg/shm/mapping.h"
#include "service/chat/service.h"
#include "service/errors.h"
#include "service/messenger/service.h"
#include "tests/support/temp_dir.h"

#include <gtest/gtest.h>

#include <thread>

using namespace std::chrono_literals;

namespace {

class SilentLog : public controller::shm::Logger, public controller::cron::Logger {
public:
    void info(const std::string &) override {}
};

class Server {
public:
    explicit Server(const support::TempDir &dir)
        : db_(dir.file("store.db")),
          users_(db_),
          schedule_(db_),
          mailbox_(db_),
          mapping_(dir.file("map")),
          thread_([this](std::stop_token stop) {
              while (!stop.stop_requested()) {
                  listener_.poll();
                  scheduler_.tick();
                  outbox_.flush();
                  std::this_thread::sleep_for(100us);
              }
          }) {}

private:
    adapters::repository::sqlite::Database db_;
    adapters::repository::sqlite::UserRepository users_;
    adapters::repository::sqlite::ScheduleRepository schedule_;
    adapters::repository::sqlite::MailboxRepository mailbox_;
    pkg::shm::ServerMapping mapping_;
    pkg::shm::Outbox outbox_{mapping_.region()};
    adapters::notifier::shm::Notifier notifier_{outbox_};
    adapters::clock::system::Clock clock_;
    service::chat::Service chat_{users_, schedule_, mailbox_, notifier_, clock_};
    application::server::ChatBinding binding_{chat_};
    SilentLog log_;
    controller::shm::Listener listener_{mapping_.region(), outbox_, binding_, log_};
    controller::cron::Scheduler scheduler_{binding_, log_};
    std::jthread thread_;
};

struct Client {
    Client(const support::TempDir &dir, const std::string &name)
        : connection(dir.file("map"), 2s),
          messenger(connection, clock) {
        messenger.login(name);
    }

    models::Notification next() {
        auto n = messenger.nextNotification({}, 3s);

        if (!n) {
            throw std::runtime_error("no notification");
        }

        return *n;
    }

    adapters::client::shm::Connection connection;
    adapters::clock::system::Clock clock;
    service::messenger::Service messenger;
};

}

TEST(EndToEnd, DelayedMessageArrivesAfterAuthorLeft) {
    support::TempDir dir("e2e");
    Server server(dir);
    Client bob(dir, "bob");
    {
        Client alice(dir, "alice");
        models::Message scheduled = alice.messenger.sendAfter("bob", "bye", 300ms);
        EXPECT_EQ(scheduled.id, 1u);
        alice.messenger.leave();
    }

    models::Notification n = bob.next();
    EXPECT_EQ(n.message.from, "alice");
    EXPECT_EQ(n.message.text, "bye");
    EXPECT_FALSE(n.stored);
}

TEST(EndToEnd, OfflineRecipientAndErrorsTravelThroughTheLayers) {
    support::TempDir dir("e2e_offline");
    Server server(dir);
    {
        Client carol(dir, "carol");
        carol.messenger.leave();
    }

    Client alice(dir, "alice");
    EXPECT_EQ(alice.messenger.send("carol", "hi"), models::Delivery::Stored);
    EXPECT_THROW(alice.messenger.send("nobody", "hi"), service::NotFoundError);
    EXPECT_THROW(alice.messenger.cancel(99), service::NotFoundError);
    EXPECT_THROW(Client(dir, "alice"), service::ConflictError);

    Client carol(dir, "carol");
    models::Notification n = carol.next();
    EXPECT_TRUE(n.stored);
    EXPECT_EQ(n.message.text, "hi");
}
