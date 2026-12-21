#pragma once
#include "pkg/shm/layout.h"

#include <string>

namespace pkg::shm {

class ServerMapping {
public:
    explicit ServerMapping(std::string path);

    ~ServerMapping();

    ServerMapping(const ServerMapping &) = delete;

    ServerMapping &operator=(const ServerMapping &) = delete;

    Region &region();

private:
    std::string path_;
    int lockFd_ = -1;
    int fd_ = -1;
    Region *region_ = nullptr;
};

class ClientMapping {
public:
    explicit ClientMapping(const std::string &path);

    ~ClientMapping();

    ClientMapping(const ClientMapping &) = delete;

    ClientMapping &operator=(const ClientMapping &) = delete;

    Slot &slot();

    bool serverAlive() const;

private:
    int fd_ = -1;
    Region *region_ = nullptr;
    Slot *slot_ = nullptr;
    uint64_t epoch_ = 0;
    int32_t serverPid_ = 0;
};

}
