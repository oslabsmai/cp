#include "application/bench/app.h"

#include "adapters/client/errors.h"
#include "application/bench/scenarios.h"

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <unistd.h>

namespace application::bench {
namespace {

constexpr int kMinCount = 10;
constexpr int kMaxCount = 1000000;

std::optional<int> parseCount(const char *text) {
    int value = 0;
    const char *end = text + std::strlen(text);
    auto [last, error] = std::from_chars(text, end, value);

    if (error != std::errc() || last != end || value < 1 || value > kMaxCount) {
        return std::nullopt;
    }

    return std::max(kMinCount, value);
}

}

int run(int argc, char **argv) {
    std::string path = "/tmp/delaymsg.mm";
    std::optional<int> count = 2000;
    int option = 0;
    optind = 1;

    while ((option = getopt(argc, argv, "p:n:")) != -1) {
        if (option == 'p') {
            path = optarg;
        } else if (option == 'n') {
            count = parseCount(optarg);
        } else {
            count.reset();
        }

        if (!count) {
            std::cerr << "Использование: " << argv[0] << " [-p файл_mmap] [-n повторов]\n";
            return 2;
        }
    }

    std::string prefix = "b" + std::to_string(getpid() % 100000);

    try {
        pingLatency(path, prefix + "p", *count);
        selfMessageLatency(path, prefix + "s", *count);
        delayAccuracy(path, prefix + "d", 20);
        throughput(path, prefix, 1, *count * 2);
        throughput(path, prefix, 4, *count * 2);
        throughput(path, prefix, 16, *count);
        offlineDelivery(path, prefix);
    } catch (const adapters::client::Error &error) {
        std::cerr << "bench: " << error.what() << std::endl;
        return 1;
    } catch (const std::runtime_error &error) {
        std::cerr << "bench: " << error.what() << std::endl;
        return 1;
    }

    if (std::fflush(stdout) != 0 || std::ferror(stdout) != 0) {
        std::cerr << "bench: cannot write results" << std::endl;
        return 1;
    }

    return 0;
}

}
