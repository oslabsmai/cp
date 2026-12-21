#include "service/chat/service.h"

namespace service::chat {

Service::Service(UserRepository &users,
                 ScheduleRepository &schedule,
                 MailboxRepository &mailbox,
                 Notifier &notifier,
                 const Clock &clock)
    : users_(users),
      schedule_(schedule),
      mailbox_(mailbox),
      notifier_(notifier),
      clock_(clock) {}

}
