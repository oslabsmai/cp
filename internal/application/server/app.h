#pragma once
#include <stop_token>

namespace application::server {

int run(int argc, char **argv, std::stop_token stop);

}
