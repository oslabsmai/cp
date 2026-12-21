#include "application/bench/scenarios.h"

#include "adapters/client/shm/connection.h"
#include "adapters/clock/system/clock.h"
#include "application/bench/stats.h"

#include <cstdio>
#include <exception>
#include <memory>
#include <stdexcept>
#include <thread>

namespace application::bench {
namespace {

using Connection = adapters::client::shm::Connection;
using Steady = std::chrono::steady_clock;
using std::chrono::milliseconds;

std::unique_ptr<Connection> connect(const std::string &path, const std::string &login) {
    auto connection = std::make_unique<Connection>(path, milliseconds(3000));
    connection->login(login);

    return connection;
}

models::Notification expect(Connection &connection,
                            models::Notification::Kind kind,
                            milliseconds timeout) {
    auto deadline = Steady::now() + timeout;

    while (Steady::now() < deadline) {
        auto notification = connection.nextNotification({}, timeout);

        if (notification && notification->kind == kind) {
            return *notification;
        }
    }

    throw std::runtime_error("expected notification did not arrive");
}

double microsSince(Steady::time_point start) {
    return std::chrono::duration<double, std::micro>(Steady::now() - start).count();
}

}

void pingLatency(const std::string &path, const std::string &login, int count) {
    auto connection = connect(path, login);
    std::vector<double> samples;

    for (int i = 0; i < count; ++i) {
        auto start = Steady::now();
        connection->ping();
        samples.push_back(microsSince(start));
    }

    printStats("Ping (туда-обратно)", samples, "мкс");
}

void selfMessageLatency(const std::string &path, const std::string &login, int count) {
    auto connection = connect(path, login);
    std::vector<double> samples;

    for (int i = 0; i < count; ++i) {
        auto start = Steady::now();
        connection->send(login, "latency probe");
        expect(*connection, models::Notification::Kind::Incoming, milliseconds(1000));
        samples.push_back(microsSince(start));
    }

    printStats("Сообщение себе", samples, "мкс");
}

void delayAccuracy(const std::string &path, const std::string &login, int count) {
    auto connection = connect(path, login);
    adapters::clock::system::Clock clock;
    models::Timestamp base = clock.now();

    for (int i = 0; i < count; ++i) {
        connection->schedule(
                login, "accuracy " + std::to_string(i), base + 300 + models::Timestamp{100} * i);
    }

    std::vector<double> lateness;

    for (int i = 0; i < count; ++i) {
        models::Notification n =
                expect(*connection, models::Notification::Kind::Incoming, milliseconds(5000));
        auto nowUs = std::chrono::duration_cast<std::chrono::microseconds>(
                             std::chrono::system_clock::now().time_since_epoch())
                             .count();
        lateness.push_back(static_cast<double>(nowUs - n.message.deliverAt * 1000) / 1000.0);
    }

    printStats("Опоздание отложенного сообщения", lateness, "мс");
}

void throughput(const std::string &path, const std::string &prefix, int clients, int perClient) {
    std::vector<std::unique_ptr<Connection>> connections;
    std::vector<std::string> logins;

    for (int i = 0; i < clients; ++i) {
        logins.push_back(prefix + "t" + std::to_string(clients) + "_" + std::to_string(i));
        connections.push_back(connect(path, logins.back()));
    }

    std::vector<std::exception_ptr> failures(connections.size());
    auto start = Steady::now();
    {
        std::vector<std::jthread> workers;

        for (int i = 0; i < clients; ++i) {
            workers.emplace_back([&connection = *connections[i],
                                  &login = logins[i],
                                  &failure = failures[i],
                                  perClient] {
                try {
                    for (int k = 0; k < perClient; ++k) {
                        connection.send(login, "throughput");
                        expect(connection,
                               models::Notification::Kind::Incoming,
                               milliseconds(2000));
                    }
                } catch (...) {
                    failure = std::current_exception();
                }
            });
        }
    }

    double seconds = microsSince(start) / 1e6;

    for (const std::exception_ptr &failure : failures) {
        if (failure) {
            std::rethrow_exception(failure);
        }
    }

    std::printf("%-34s %d клиентов x %d: %.0f сообщений/с\n",
                "Пропускная способность",
                clients,
                perClient,
                static_cast<double>(clients) * perClient / seconds);
}

void offlineDelivery(const std::string &path, const std::string &prefix) {
    std::string author = prefix + "a";
    std::string reader = prefix + "r";
    connect(path, reader)->logout();
    adapters::clock::system::Clock clock;
    connect(path, author)->schedule(reader, "written while you were away", clock.now() + 500);
    std::this_thread::sleep_for(milliseconds(900));
    auto connection = connect(path, reader);
    models::Notification n =
            expect(*connection, models::Notification::Kind::Incoming, milliseconds(2000));

    if (!n.stored || n.message.from != author) {
        throw std::runtime_error("delivery after the author left failed");
    }

    std::printf("%-34s OK: адресат получил сообщение из ящика при входе\n",
                "Доставка после выхода автора");
}

}
