#include "application/client/app.h"

#include "adapters/client/errors.h"
#include "adapters/client/shm/connection.h"
#include "adapters/clock/system/clock.h"
#include "application/client/binding.h"
#include "application/client/config.h"
#include "controller/console/printer.h"
#include "controller/console/shell.h"
#include "service/messenger/service.h"

#include <iostream>
#include <memory>
#include <thread>
#include <unistd.h>

namespace application::client {

int run(int argc, char **argv, std::stop_source &stop) {
    namespace console = controller::console;
    std::optional<Config> config = parseConfig(argc, argv, std::cerr);

    if (!config) {
        return 2;
    }

    std::unique_ptr<adapters::client::shm::Connection> connection;

    try {
        connection = std::make_unique<adapters::client::shm::Connection>(config->mapPath,
                                                                         std::chrono::seconds(3));
    } catch (const adapters::client::Error &error) {
        std::cerr << "Сервер недоступен: " << error.what() << std::endl;
        return 1;
    }

    adapters::clock::system::Clock clock;
    service::messenger::Service messenger(*connection, clock);
    MessengerBinding binding(messenger);

    console::terminal::Output output(std::cout);
    console::terminal::LineReader input(STDIN_FILENO);
    console::Shell shell(binding, input, output);

    if (!shell.start(config->login, stop.get_token())) {
        return 1;
    }

    console::Printer printer(binding, output, [&stop] { stop.request_stop(); });
    {
        std::jthread printing([&printer](std::stop_token token) { printer.run(token); });
        shell.run(stop.get_token());
    }

    printer.drain();
    messenger.leave();

    return 0;
}

}
