#pragma once
#include <csignal>
#include <stop_token>
#include <thread>

namespace application {

class SignalStop {
public:
    SignalStop();

    ~SignalStop();

    SignalStop(const SignalStop &) = delete;

    SignalStop &operator=(const SignalStop &) = delete;

    void start();

    std::stop_source &source() {
        return source_;
    }

private:
    sigset_t signals_;
    std::stop_source source_;
    std::thread waiter_;
};

}
