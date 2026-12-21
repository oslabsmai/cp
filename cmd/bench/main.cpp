#include "application/bench/app.h"

#include <cstdio>
#include <exception>

int main(int argc, char **argv) {
    try {
        return application::bench::run(argc, argv);
    } catch (const std::exception &error) {
        std::fprintf(stderr, "bench: %s\n", error.what());
    }

    return 1;
}
