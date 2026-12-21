#include "application/server/log.h"

#include <ctime>
#include <ostream>
#include <string_view>

namespace application::server {

Log::Log(std::ostream &out) : out_(out) {}

void Log::info(const std::string &line) {
    std::time_t now = std::time(nullptr);
    std::tm local{};
    char time[16];
    std::size_t size = 0;

    if (localtime_r(&now, &local) != nullptr) {
        size = std::strftime(time, sizeof time, "%H:%M:%S", &local);
    }

    out_ << "[" << std::string_view(time, size) << "] " << line << std::endl;
}

}
