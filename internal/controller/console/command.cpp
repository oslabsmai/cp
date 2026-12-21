#include "controller/console/command.h"

namespace controller::console {
namespace {

std::string_view nextWord(std::string_view line, std::size_t &pos) {
    while (pos < line.size() && (line[pos] == ' ' || line[pos] == '\t')) {
        ++pos;
    }

    std::size_t start = pos;

    while (pos < line.size() && line[pos] != ' ' && line[pos] != '\t') {
        ++pos;
    }

    return line.substr(start, pos - start);
}

std::string rest(std::string_view line, std::size_t pos) {
    std::size_t start = line.find_first_not_of(" \t", pos);

    if (start == std::string_view::npos) {
        return "";
    }

    std::size_t end = line.find_last_not_of(" \t\r");

    return std::string(line.substr(start, end - start + 1));
}

Command make(Command::Kind kind) {
    Command command;
    command.kind = kind;

    return command;
}

Command invalid(std::string error) {
    Command command = make(Command::Kind::Invalid);
    command.error = std::move(error);

    return command;
}

bool readNumber(std::string_view text, std::size_t &pos, int &value) {
    std::size_t start = pos;
    value = 0;

    while (pos < text.size() && pos - start < 2 && text[pos] >= '0' && text[pos] <= '9') {
        value = value * 10 + (text[pos++] - '0');
    }

    return pos > start;
}

Command message(Command::Kind kind,
                std::string_view line,
                std::size_t pos,
                const std::string &usage) {
    Command command = make(kind);
    command.to = std::string(nextWord(line, pos));
    command.text = rest(line, pos);

    if (command.to.empty() || command.text.empty()) {
        return invalid("Формат: " + usage);
    }

    return command;
}

}

std::optional<std::chrono::milliseconds> parseDelay(std::string_view text) {
    std::size_t pos = 0;
    int64_t value = 0;

    while (pos < text.size() && text[pos] >= '0' && text[pos] <= '9') {
        if (pos >= 9) {
            return std::nullopt;
        }

        value = value * 10 + (text[pos++] - '0');
    }

    if (pos == 0 || value == 0) {
        return std::nullopt;
    }

    std::string_view unit = text.substr(pos);
    int64_t scale = 0;

    if (unit.empty() || unit == "s") {
        scale = 1000;
    } else if (unit == "m") {
        scale = int64_t{60} * 1000;
    } else if (unit == "h") {
        scale = int64_t{60} * 60 * 1000;
    } else if (unit == "d") {
        scale = int64_t{24} * 60 * 60 * 1000;
    } else {
        return std::nullopt;
    }

    return std::chrono::milliseconds(value * scale);
}

std::optional<models::TimeOfDay> parseTimeOfDay(std::string_view text) {
    std::size_t pos = 0;
    models::TimeOfDay time;

    if (!readNumber(text, pos, time.hour) || pos >= text.size() || text[pos++] != ':' ||
        !readNumber(text, pos, time.minute)) {
        return std::nullopt;
    }

    if (pos < text.size() && (text[pos++] != ':' || !readNumber(text, pos, time.second))) {
        return std::nullopt;
    }

    if (pos != text.size() || !time.valid()) {
        return std::nullopt;
    }

    return time;
}

Command parseCommand(std::string_view line) {
    std::size_t pos = 0;
    std::string_view word = nextWord(line, pos);

    if (word.empty()) {
        return make(Command::Kind::Empty);
    }

    if (word == "help") {
        return make(Command::Kind::Help);
    }

    if (word == "exit" || word == "quit") {
        return make(Command::Kind::Exit);
    }

    if (word == "list") {
        return make(Command::Kind::List);
    }

    if (word == "who") {
        return make(Command::Kind::Who);
    }

    if (word == "cancel") {
        std::string_view id = nextWord(line, pos);

        if (id.empty() || id.size() > 9 ||
            id.find_first_not_of("0123456789") != std::string_view::npos ||
            !rest(line, pos).empty()) {
            return invalid("Формат: cancel <номер>");
        }

        Command command = make(Command::Kind::Cancel);
        command.id = static_cast<uint32_t>(std::stoul(std::string(id)));

        return command;
    }

    if (word == "send") {
        return message(Command::Kind::Send, line, pos, "send <кому> <текст>");
    }

    if (word == "later") {
        std::string_view when = nextWord(line, pos);
        Command command =
                message(Command::Kind::Later, line, pos, "later <задержка> <кому> <текст>");

        if (command.kind == Command::Kind::Invalid) {
            return command;
        }

        auto delay = parseDelay(when);

        if (!delay) {
            return invalid("Задержка: число секунд или 30s, 15m, 2h, 1d");
        }

        command.delay = *delay;

        return command;
    }

    if (word == "at") {
        std::string_view when = nextWord(line, pos);
        Command command = message(Command::Kind::At, line, pos, "at <ЧЧ:ММ[:СС]> <кому> <текст>");

        if (command.kind == Command::Kind::Invalid) {
            return command;
        }

        auto time = parseTimeOfDay(when);

        if (!time) {
            return invalid("Время: ЧЧ:ММ или ЧЧ:ММ:СС");
        }

        command.time = *time;

        return command;
    }

    return invalid("Неизвестная команда " + std::string(word) + ". help — список команд");
}

}
