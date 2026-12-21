#pragma once
#include "models/time.h"

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace controller::console {

struct Command {
    enum class Kind {
        Empty,
        Help,
        Exit,
        Login,
        Send,
        Later,
        At,
        List,
        Cancel,
        Who,
        Invalid,
    };

    Kind kind = Kind::Empty;
    std::string to;
    std::string text;
    std::chrono::milliseconds delay{0};
    models::TimeOfDay time;
    uint32_t id = 0;
    std::string error;
};

Command parseCommand(std::string_view line);

std::optional<std::chrono::milliseconds> parseDelay(std::string_view text);

std::optional<models::TimeOfDay> parseTimeOfDay(std::string_view text);

}
