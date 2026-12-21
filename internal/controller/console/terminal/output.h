#pragma once
#include <iosfwd>
#include <mutex>
#include <string>

namespace controller::console::terminal {

class Output {
public:
    explicit Output(std::ostream &out);

    void print(const std::string &line);

    void prompt(const std::string &text);

private:
    std::mutex mutex_;
    std::ostream &out_;
};

}
