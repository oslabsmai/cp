#pragma once
#include <cstdint>

namespace models {

using Timestamp = int64_t;

constexpr Timestamp kMaxDelayMs = 30LL * 24 * 60 * 60 * 1000;

struct TimeOfDay {
    int hour = 0;
    int minute = 0;
    int second = 0;

    bool valid() const;
};

}
