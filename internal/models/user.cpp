#include "models/user.h"

#include <algorithm>

namespace models {

bool validLogin(std::string_view login) {
    if (login.empty() || login.size() > kMaxLogin || login == "me") {
        return false;
    }

    return std::ranges::all_of(login, [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
               c == '_' || c == '-';
    });
}

}
