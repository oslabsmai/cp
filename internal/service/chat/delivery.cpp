#include "service/chat/service.h"
#include "service/chat/storage.h"

namespace service::chat {

std::vector<models::DeliveryReport> Service::deliverDue() {
    std::vector<models::Message> due =
            stored("find due", [&] { return schedule_.due(clock_.now()); });

    if (due.empty()) {
        return {};
    }

    std::vector<models::DeliveryReport> reports;
    reports.reserve(due.size());

    for (const models::Message &message : due) {
        reports.push_back({message,
                           online_.contains(message.to) ? models::Delivery::Online
                                                        : models::Delivery::Stored});
    }

    stored("settle due", [&] { schedule_.settle(reports); });

    for (const auto &[message, delivery] : reports) {
        if (delivery == models::Delivery::Online) {
            notifier_.incoming(online_.at(message.to), message, false);
        }

        auto author = online_.find(message.from);

        if (!message.reminder() && author != online_.end()) {
            notifier_.delivered(author->second, message, delivery == models::Delivery::Stored);
        }
    }

    return reports;
}

models::Delivery Service::deliver(const models::Message &message) {
    auto recipient = online_.find(message.to);

    if (recipient != online_.end()) {
        notifier_.incoming(recipient->second, message, false);
        return models::Delivery::Online;
    }

    stored("store for " + message.to, [&] { mailbox_.put(message); });

    return models::Delivery::Stored;
}

}
