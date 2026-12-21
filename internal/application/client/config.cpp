#include "application/client/config.h"

#include <ostream>
#include <unistd.h>

namespace application::client {

std::optional<Config> parseConfig(int argc, char **argv, std::ostream &err) {
    Config config;
    int option = 0;
    bool valid = true;
    optind = 1;

    while (valid && (option = getopt(argc, argv, "p:")) != -1) {
        if (option == 'p') {
            config.mapPath = optarg;
        } else {
            valid = false;
        }
    }

    if (valid && optind < argc) {
        config.login = argv[optind++];
    }

    if (!valid || optind != argc) {
        err << "Использование: " << argv[0] << " [-p файл_mmap] [логин]\n";
        return std::nullopt;
    }

    return config;
}

}
