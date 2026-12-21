#include "controller/console/error_text.h"

namespace controller::console {
namespace {

std::string invalidText(service::Field field, const Command &command) {
    switch (field) {
        case service::Field::Login:
            return "Логин: от 1 до 16 символов, латиница, цифры, _ и -";
        case service::Field::Recipient:
            return "Неверный логин получателя: " + command.to;
        case service::Field::Text:
            return "Текст должен быть от 1 до 500 байт в одну строку";
        case service::Field::Time:
            break;
    }

    return command.kind == Command::Kind::Later
                   ? "Задержка должна быть от 1 секунды до 30 дней"
                   : "Время отправки уже прошло или дальше чем через 30 дней";
}

}

std::string errorText(const service::Error &error, const Command &command) {
    using Kind = Command::Kind;
    std::string id = "#" + std::to_string(command.id);

    if (const auto *invalid = dynamic_cast<const service::InvalidInputError *>(&error)) {
        return invalidText(invalid->field(), command);
    }

    if (dynamic_cast<const service::NotFoundError *>(&error)) {
        return command.kind == Kind::Cancel ? "Нет запланированного сообщения " + id
                                            : "Пользователь " + command.to + " не найден";
    }

    if (dynamic_cast<const service::ConflictError *>(&error)) {
        return command.kind == Kind::Login ? "Пользователь " + command.to + " уже в сети"
                                           : "Вы уже вошли";
    }

    if (dynamic_cast<const service::ForbiddenError *>(&error)) {
        return command.kind == Kind::Cancel
                       ? "Сообщение " + id + " принадлежит другому пользователю"
                       : "Сначала нужно войти";
    }

    if (dynamic_cast<const service::UnavailableError *>(&error)) {
        return "Нет связи с сервером";
    }

    return "Ошибка сервера, попробуйте позже";
}

}
