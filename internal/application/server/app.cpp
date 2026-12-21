#include "application/server/app.h"

#include "adapters/clock/system/clock.h"
#include "adapters/notifier/shm/notifier.h"
#include "adapters/repository/errors.h"
#include "adapters/repository/sqlite/database.h"
#include "adapters/repository/sqlite/mailbox_repository.h"
#include "adapters/repository/sqlite/schedule_repository.h"
#include "adapters/repository/sqlite/user_repository.h"
#include "application/server/bindings.h"
#include "application/server/config.h"
#include "application/server/log.h"
#include "controller/cron/scheduler.h"
#include "controller/shm/listener.h"
#include "pkg/shm/errors.h"
#include "pkg/shm/mapping.h"
#include "pkg/shm/outbox.h"
#include "service/chat/service.h"

#include <iostream>
#include <sys/resource.h>
#include <thread>

namespace application::server {
namespace {

double cpuSeconds() {
    rusage usage{};

    if (getrusage(RUSAGE_SELF, &usage) != 0) {
        return 0;
    }

    return static_cast<double>(usage.ru_utime.tv_sec + usage.ru_stime.tv_sec) +
           static_cast<double>(usage.ru_utime.tv_usec + usage.ru_stime.tv_usec) / 1e6;
}

int serve(const Config &config, std::stop_token stop) {
    adapters::repository::sqlite::Database db(config.storePath);
    adapters::repository::sqlite::UserRepository users(db);
    adapters::repository::sqlite::ScheduleRepository schedule(db);
    adapters::repository::sqlite::MailboxRepository mailbox(db);
    pkg::shm::ServerMapping mapping(config.mapPath);
    pkg::shm::Outbox outbox(mapping.region());
    adapters::notifier::shm::Notifier notifier(outbox);
    adapters::clock::system::Clock clock;
    service::chat::Service chat(users, schedule, mailbox, notifier, clock);

    ChatBinding binding(chat);
    Log log(std::cout);
    controller::shm::Listener listener(mapping.region(), outbox, binding, log);
    controller::cron::Scheduler scheduler(binding, log);

    std::cout << "Сервер запущен: " << config.mapPath << ", данные в " << config.storePath
              << ", ждут отправки: " << chat.pending() << ". Ctrl+C — остановка" << std::endl;
    auto started = std::chrono::steady_clock::now();
    double cpuStarted = cpuSeconds();

    while (!stop.stop_requested()) {
        bool busy = listener.poll();
        busy = scheduler.tick() || busy;
        busy = outbox.flush() || busy;

        if (!busy && config.idle.count() > 0) {
            std::this_thread::sleep_for(config.idle);
        }
    }

    chat.shutdown();
    outbox.drain(std::chrono::milliseconds(200));
    double wall = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
    double cpu = cpuSeconds() - cpuStarted;
    std::cout << "Сервер остановлен. Ждут отправки: " << chat.pending() << ". Время работы " << wall
              << " с, процессор " << cpu << " с (" << (wall > 0 ? 100.0 * cpu / wall : 0) << "%)"
              << std::endl;

    return 0;
}

}

int run(int argc, char **argv, std::stop_token stop) {
    std::optional<Config> config = parseConfig(argc, argv, std::cerr);

    if (!config) {
        return 2;
    }

    try {
        return serve(*config, stop);
    } catch (const pkg::shm::Error &error) {
        std::cerr << "Общая память: " << error.what() << std::endl;
    } catch (const adapters::repository::Error &error) {
        std::cerr << "Хранилище: " << error.what() << std::endl;
    }

    return 1;
}

}
