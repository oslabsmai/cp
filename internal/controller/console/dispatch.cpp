#include "controller/console/error_text.h"
#include "controller/console/format.h"
#include "controller/console/shell.h"

namespace controller::console {

bool Shell::execute(const Command &command) {
    using Kind = Command::Kind;

    try {
        switch (command.kind) {
            case Kind::Empty:
            case Kind::Login:
                break;
            case Kind::Exit:
                return false;
            case Kind::Help:
                output_.print(helpText());
                break;
            case Kind::Invalid:
                output_.print("! " + command.error);
                break;
            case Kind::Send:
                if (messenger_.send(command.to, command.text) == models::Delivery::Stored) {
                    output_.print("* " + command.to +
                                  " не в сети: сообщение будет доставлено при входе");
                } else if (command.to != "me") {
                    output_.print("* Доставлено");
                }

                break;
            case Kind::Later:
                output_.print(formatScheduled(
                        messenger_.sendAfter(command.to, command.text, command.delay)));

                break;
            case Kind::At:
                output_.print(
                        formatScheduled(messenger_.sendAt(command.to, command.text, command.time)));

                break;
            case Kind::List: {
                std::vector<models::Message> messages = messenger_.scheduled();

                for (const models::Message &message : messages) {
                    output_.print(formatItem(message));
                }

                output_.print("* Запланированных сообщений: " + std::to_string(messages.size()));

                break;
            }
            case Kind::Cancel:
                messenger_.cancel(command.id);
                output_.print("* Сообщение #" + std::to_string(command.id) + " отменено");

                break;
            case Kind::Who: {
                std::string names;

                for (const std::string &name : messenger_.online()) {
                    names += (names.empty() ? "" : ", ") + name;
                }

                output_.print("* В сети: " + names);

                break;
            }
        }
    } catch (const service::UnavailableError &error) {
        output_.print("! " + errorText(error, command));
        return false;
    } catch (const service::Error &error) {
        output_.print("! " + errorText(error, command));
    }

    return true;
}

}
