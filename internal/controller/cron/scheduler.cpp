#include "controller/cron/scheduler.h"

#include "service/errors.h"

namespace controller::cron {

Scheduler::Scheduler(DeliveryService &delivery, Logger &log, std::chrono::milliseconds retryPause)
    : delivery_(delivery),
      log_(log),
      retryPause_(retryPause) {}

bool Scheduler::tick() {
    if (std::chrono::steady_clock::now() < retryAt_) {
        return false;
    }

    std::vector<models::DeliveryReport> reports;

    try {
        reports = delivery_.deliverDue();
    } catch (const service::Error &error) {
        log_.info(std::string("ошибка доставки: ") + error.what());
        retryAt_ = std::chrono::steady_clock::now() + retryPause_;

        return false;
    }

    for (const models::DeliveryReport &report : reports) {
        const models::Message &m = report.message;
        log_.info("отложенное #" + std::to_string(m.id) + " " + m.from + " -> " + m.to +
                  (report.delivery == models::Delivery::Online ? ": доставлено" : ": в ящик"));
    }

    return !reports.empty();
}

}
