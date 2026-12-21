#include "application/server/config.h"

#include <ostream>
#include <stdexcept>
#include <unistd.h>

namespace application::server {

std::optional<Config> parseConfig(int argc, char **argv, std::ostream &err) {
    Config config;
    int option = 0;
    bool valid = true;
    optind = 1;

    while (valid && (option = getopt(argc, argv, "p:s:i:")) != -1) {
        switch (option) {
            case 'p':
                config.mapPath = optarg;
                break;
            case 's':
                config.storePath = optarg;
                break;
            case 'i':
                try {
                    std::size_t end = 0;
                    config.idle = std::chrono::microseconds(std::stol(optarg, &end));
                    valid = optarg[end] == '\0';
                } catch (const std::logic_error &) {
                    valid = false;
                }

                valid = valid && config.idle.count() >= 0;

                break;
            default:
                valid = false;
        }
    }

    if (!valid || optind != argc) {
        err << "Использование: " << argv[0] << " [-p файл_mmap] [-s файл_бд] [-i пауза_мкс]\n";
        return std::nullopt;
    }

    return config;
}

}
