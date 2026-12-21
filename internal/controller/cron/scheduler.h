#pragma once
#include "controller/cron/interfaces.h"

#include <chrono>

namespace controller::cron {

class Scheduler {
public:
    Scheduler(DeliveryService &delivery,
              Logger &log,
              std::chrono::milliseconds retryPause = std::chrono::seconds(1));

    bool tick();

private:
    DeliveryService &delivery_;
    Logger &log_;
    std::chrono::milliseconds retryPause_;
    std::chrono::steady_clock::time_point retryAt_;
};

}
