#pragma once
#include "controller/cron/interfaces.h"
#include "controller/shm/interfaces.h"

#include <iosfwd>

namespace application::server {

class Log : public controller::shm::Logger, public controller::cron::Logger {
public:
    explicit Log(std::ostream &out);

    void info(const std::string &line) override;

private:
    std::ostream &out_;
};

}
