#include "service/chat/interfaces.h"

namespace service::chat {

UserRepository::~UserRepository() = default;

ScheduleRepository::~ScheduleRepository() = default;

MailboxRepository::~MailboxRepository() = default;

Notifier::~Notifier() = default;

Clock::~Clock() = default;

}
