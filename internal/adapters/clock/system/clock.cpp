#include "adapters/clock/system/clock.h"

#include <chrono>
#include <ctime>

namespace adapters::clock::system {
namespace {

std::time_t localMoment(std::time_t day, models::TimeOfDay time, int addDays) {
    std::tm local{};

    if (localtime_r(&day, &local) == nullptr) {
        return -1;
    }

    local.tm_mday += addDays;
    local.tm_hour = time.hour;
    local.tm_min = time.minute;
    local.tm_sec = time.second;
    local.tm_isdst = -1;

    return std::mktime(&local);
}

}

models::Timestamp Clock::now() const {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
                   std::chrono::system_clock::now().time_since_epoch())
            .count();
}

models::Timestamp Clock::nextOccurrence(models::TimeOfDay time) const {
    models::Timestamp current = now();
    auto today = static_cast<std::time_t>(current / 1000);
    std::time_t moment = localMoment(today, time, 0);

    if (static_cast<models::Timestamp>(moment) * 1000 <= current) {
        moment = localMoment(today, time, 1);
    }

    return static_cast<models::Timestamp>(moment) * 1000;
}

}
