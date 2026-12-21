#pragma once
#include <stop_token>

namespace application::client {

int run(int argc, char **argv, std::stop_source &stop);

}
