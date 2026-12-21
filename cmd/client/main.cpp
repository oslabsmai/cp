#include "application/client/app.h"
#include "application/signals.h"

#include <cstdio>
#include <exception>

int main(int argc, char **argv) {
    try {
        application::SignalStop signals;
        signals.start();

        return application::client::run(argc, argv, signals.source());
    } catch (const std::exception &error) {
        std::fprintf(stderr, "client: %s\n", error.what());
    }

    return 1;
}
