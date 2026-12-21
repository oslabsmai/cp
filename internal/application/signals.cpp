#include "application/signals.h"

#include <cerrno>
#include <pthread.h>
#include <system_error>

namespace application {
namespace {

constexpr int kWake = SIGUSR1;

}

SignalStop::SignalStop() {
    if (std::signal(SIGINT, SIG_DFL) == SIG_ERR || std::signal(SIGTERM, SIG_DFL) == SIG_ERR) {
        throw std::system_error(errno, std::generic_category(), "reset signals");
    }

    if (sigemptyset(&signals_) != 0 || sigaddset(&signals_, SIGINT) != 0 ||
        sigaddset(&signals_, SIGTERM) != 0 || sigaddset(&signals_, kWake) != 0) {
        throw std::system_error(errno, std::generic_category(), "fill signal set");
    }

    int code = pthread_sigmask(SIG_BLOCK, &signals_, nullptr);

    if (code != 0) {
        throw std::system_error(code, std::generic_category(), "block signals");
    }
}

SignalStop::~SignalStop() {
    if (waiter_.joinable()) {
        pthread_kill(waiter_.native_handle(), kWake);
        waiter_.join();
    }
}

void SignalStop::start() {
    waiter_ = std::thread([this] {
        int signal = 0;

        while (sigwait(&signals_, &signal) == 0 && signal != kWake) {
            source_.request_stop();
        }
    });
}

}
