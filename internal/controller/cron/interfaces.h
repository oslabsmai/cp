#pragma once
#include "models/message.h"

#include <string>
#include <vector>

namespace controller::cron {

class DeliveryService {
public:
    virtual ~DeliveryService();

    virtual std::vector<models::DeliveryReport> deliverDue() = 0;
};

class Logger {
public:
    virtual ~Logger();

    virtual void info(const std::string &line) = 0;
};

}
