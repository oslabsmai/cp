#include "controller/console/format.h"

#include <ctime>

namespace controller::console {
namespace {

std::string local(models::Timestamp ms, const char *pattern) {
    auto seconds = static_cast<std::time_t>(ms / 1000);
    std::tm tm{};

    if (localtime_r(&seconds, &tm) == nullptr) {
        return "?";
    }

    char buffer[32];
    std::size_t size = std::strftime(buffer, sizeof buffer, pattern, &tm);

    return std::string(buffer, size);
}

std::string number(const models::Message &message) {
    return "#" + std::to_string(message.id);
}

}

std::string formatTime(models::Timestamp ms) {
    return local(ms, "%H:%M:%S");
}

std::string formatDateTime(models::Timestamp ms) {
    return local(ms, "%d.%m %H:%M:%S");
}

std::string formatNotification(const models::Notification &notification) {
    const models::Message &m = notification.message;

    switch (notification.kind) {
        case models::Notification::Kind::Incoming: {
            std::string line = "[" + formatTime(m.deliverAt) + "] ";
            line += m.reminder() ? "напоминание: " : m.from + ": ";
            line += m.text;

            if (m.delayed()) {
                line += "  (отложенное, написано " + formatDateTime(m.createdAt) + ")";
            }

            if (notification.stored) {
                line += "  (пришло, пока вас не было)";
            }

            return line;
        }
        case models::Notification::Kind::Delivered:
            return notification.stored ? "* Отложенное " + number(m) + ": " + m.to +
                                                 " не в сети, сообщение ждёт входа"
                                       : "* Отложенное " + number(m) + " доставлено " + m.to;
        case models::Notification::Kind::Shutdown:
            break;
    }

    return "! Сервер завершил работу";
}

std::string formatScheduled(const models::Message &m) {
    return "* " +
           (m.reminder() ? "Напоминание " + number(m) : "Сообщение " + number(m) + " для " + m.to) +
           " запланировано на " + formatDateTime(m.deliverAt);
}

std::string formatItem(const models::Message &m) {
    return "  " + number(m) + "  " + formatDateTime(m.deliverAt) + "  -> " +
           (m.reminder() ? "себе" : m.to) + ": " + m.text;
}

std::string helpText() {
    return "Команды:\n"
           "  send <кому> <текст>                  отправить сейчас\n"
           "  later <задержка> <кому> <текст>      через 90, 90s, 15m, 2h, 1d\n"
           "  at <ЧЧ:ММ[:СС]> <кому> <текст>       в указанное время\n"
           "  list                                 мои запланированные\n"
           "  cancel <номер>                       отменить запланированное\n"
           "  who                                  кто в сети\n"
           "  help, exit\n"
           "Вместо <кому> можно написать me — сообщение себе.\n"
           "Отложенное сообщение уйдёт, даже если вы выйдете.";
}

}
