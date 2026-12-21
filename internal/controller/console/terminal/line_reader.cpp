#include "controller/console/terminal/line_reader.h"

#include <cerrno>
#include <poll.h>
#include <unistd.h>

namespace controller::console::terminal {

LineReader::LineReader(int fd) : fd_(fd) {}

bool LineReader::takeLine(std::string &line) {
    std::size_t end = buffer_.find('\n');

    if (end == std::string::npos) {
        return false;
    }

    line = buffer_.substr(0, end);
    buffer_.erase(0, end + 1);

    return true;
}

LineReader::Status LineReader::read(std::string &line, int timeoutMs) {
    while (true) {
        if (takeLine(line)) {
            return Status::Line;
        }

        if (eof_) {
            if (buffer_.empty()) {
                return Status::End;
            }

            line.swap(buffer_);
            buffer_.clear();

            return Status::Line;
        }

        pollfd request{fd_, POLLIN, 0};
        int ready = ::poll(&request, 1, timeoutMs);

        if (ready < 0 && errno == EINTR) {
            continue;
        }

        if (ready == 0) {
            return Status::Timeout;
        }

        char chunk[4096];
        ssize_t size = ready < 0 ? -1 : ::read(fd_, chunk, sizeof chunk);

        if (size < 0 && errno == EINTR) {
            continue;
        }

        if (size <= 0) {
            eof_ = true;
        } else {
            buffer_.append(chunk, static_cast<std::size_t>(size));
        }
    }
}

}
