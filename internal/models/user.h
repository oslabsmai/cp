#pragma once
#include <cstddef>
#include <string_view>

namespace models {

using SessionId = int;

constexpr std::size_t kMaxLogin = 16;

bool validLogin(std::string_view login);

}
