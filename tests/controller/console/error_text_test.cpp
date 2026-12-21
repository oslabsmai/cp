#include "controller/console/error_text.h"

#include <gtest/gtest.h>

using controller::console::Command;
using controller::console::errorText;

namespace {

Command command(Command::Kind kind, std::string to = "bob", uint32_t id = 0) {
    Command result;
    result.kind = kind;
    result.to = std::move(to);
    result.id = id;

    return result;
}

}

TEST(ErrorText, ExplainsEveryServiceError) {
    using Kind = Command::Kind;
    EXPECT_EQ(errorText(service::NotFoundError("x"), command(Kind::Send)),
              "Пользователь bob не найден");
    EXPECT_EQ(errorText(service::NotFoundError("x"), command(Kind::Cancel, "", 4)),
              "Нет запланированного сообщения #4");
    EXPECT_EQ(errorText(service::ForbiddenError("x"), command(Kind::Cancel, "", 4)),
              "Сообщение #4 принадлежит другому пользователю");
    EXPECT_EQ(errorText(service::ConflictError("x"), command(Kind::Login, "alice")),
              "Пользователь alice уже в сети");
    EXPECT_EQ(
            errorText(service::InvalidInputError(service::Field::Time, "x"), command(Kind::Later)),
            "Задержка должна быть от 1 секунды до 30 дней");
    EXPECT_EQ(errorText(service::UnavailableError("x"), command(Kind::Who)),
              "Нет связи с сервером");
    EXPECT_EQ(errorText(service::InternalError("disk /var/x"), command(Kind::Send)),
              "Ошибка сервера, попробуйте позже");
}
