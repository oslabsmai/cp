#pragma once
#include "service/chat/interfaces.h"

#include <map>
#include <string>
#include <vector>

namespace service::chat {

class Service {
public:
    Service(UserRepository &users,
            ScheduleRepository &schedule,
            MailboxRepository &mailbox,
            Notifier &notifier,
            const Clock &clock);

    std::size_t login(models::SessionId session, const std::string &name);

    void logout(models::SessionId session);

    std::vector<std::string> online() const;

    void shutdown();

    models::Delivery send(models::SessionId session,
                          const std::string &to,
                          const std::string &text);

    models::Message schedule(models::SessionId session,
                             const std::string &to,
                             const std::string &text,
                             models::Timestamp at);

    std::vector<models::Message> scheduled(models::SessionId session) const;

    void cancel(models::SessionId session, uint32_t id);

    std::size_t pending() const;

    std::vector<models::DeliveryReport> deliverDue();

private:
    const std::string &loginOf(models::SessionId session) const;

    models::Message compose(models::SessionId session,
                            const std::string &to,
                            const std::string &text) const;

    models::Delivery deliver(const models::Message &message);

    UserRepository &users_;
    ScheduleRepository &schedule_;
    MailboxRepository &mailbox_;
    Notifier &notifier_;
    const Clock &clock_;
    std::map<models::SessionId, std::string> sessions_;
    std::map<std::string, models::SessionId> online_;
};

}
