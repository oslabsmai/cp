#pragma once
#include <chrono>
#include <iosfwd>
#include <optional>
#include <string>

namespace application::server {

struct Config {
    std::string mapPath = "/tmp/delaymsg.mm";
    std::string storePath = "delaymsg.db";
    std::chrono::microseconds idle{500};
};

std::optional<Config> parseConfig(int argc, char **argv, std::ostream &err);

}
