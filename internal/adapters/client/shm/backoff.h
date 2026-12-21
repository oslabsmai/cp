#pragma once
#include <chrono>
#include <thread>

namespace adapters::client::shm {

class Backoff {
public:
    void pause() {
        if (++attempts_ < kSpins) {
            std::this_thread::yield();
            return;
        }

        std::this_thread::sleep_for(std::chrono::microseconds(200));
    }

private:
    static constexpr int kSpins = 2000;
    int attempts_ = 0;
};

}
