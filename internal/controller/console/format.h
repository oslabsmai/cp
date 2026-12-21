#pragma once
#include "models/message.h"
#include "models/notification.h"

#include <string>

namespace controller::console {

std::string formatTime(models::Timestamp ms);

std::string formatDateTime(models::Timestamp ms);

std::string formatNotification(const models::Notification &notification);

std::string formatScheduled(const models::Message &message);

std::string formatItem(const models::Message &message);

std::string helpText();

}
