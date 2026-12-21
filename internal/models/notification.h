#pragma once
#include "models/message.h"

namespace models {

struct Notification {
    enum class Kind {
        Incoming,
        Delivered,
        Shutdown,
    };

    Kind kind = Kind::Incoming;
    Message message;
    bool stored = false;
};

}
