#include "models/message.h"

#include <algorithm>

namespace models {

bool validText(std::string_view text) {
    if (text.empty() || text.size() > kMaxText) {
        return false;
    }

    return std::ranges::none_of(text, [](char c) { return c == '\n' || c == '\r' || c == '\0'; });
}

}
