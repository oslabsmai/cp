#include "controller/console/terminal/output.h"

#include <ostream>

namespace controller::console::terminal {

Output::Output(std::ostream &out) : out_(out) {}

void Output::print(const std::string &line) {
    std::lock_guard lock(mutex_);
    out_ << line << std::endl;
}

}

namespace controller::console::terminal {

void Output::prompt(const std::string &text) {
    std::lock_guard lock(mutex_);
    out_ << text << std::flush;
}

}
