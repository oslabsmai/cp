#include "application/server/app.h"
#include "application/signals.h"

#include <cstdio>
#include <exception>

int main(int argc, char **argv) {
    try {
        application::SignalStop signals;
        signals.start();

        return application::server::run(argc, argv, signals.source().get_token());
    } catch (const std::exception &error) {
        std::fprintf(stderr, "server: %s\n", error.what());
    }

    return 1;
}
