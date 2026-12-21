#pragma once
#include <iosfwd>
#include <optional>
#include <string>

namespace application::client {

struct Config {
    std::string mapPath = "/tmp/delaymsg.mm";
    std::string login;
};

std::optional<Config> parseConfig(int argc, char **argv, std::ostream &err);

}
