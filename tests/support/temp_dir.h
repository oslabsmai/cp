#pragma once
#include <filesystem>
#include <string>
#include <unistd.h>

namespace support {

class TempDir {
public:
    explicit TempDir(const std::string &name)
        : path_(std::filesystem::temp_directory_path() /
                ("delaymsg_" + name + "_" + std::to_string(getpid()))) {
        std::filesystem::remove_all(path_);
        std::filesystem::create_directories(path_);
    }

    ~TempDir() {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }

    const std::filesystem::path &path() const {
        return path_;
    }

    std::string file(const std::string &name) const {
        return (path_ / name).string();
    }

private:
    std::filesystem::path path_;
};

}
