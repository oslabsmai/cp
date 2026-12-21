#pragma once
#include <string>

namespace controller::console::terminal {

class LineReader {
public:
    enum class Status { Line, Timeout, End };

    explicit LineReader(int fd);

    Status read(std::string &line, int timeoutMs);

private:
    bool takeLine(std::string &line);

    int fd_;
    std::string buffer_;
    bool eof_ = false;
};

}
