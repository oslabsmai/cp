#include "pkg/shm/mapping.h"

#include "pkg/shm/errors.h"
#include "pkg/shm/slot.h"

#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <new>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace pkg::shm {
namespace {

std::string withReason(const std::string &what, int code) {
    return what + ": " + std::strerror(code);
}

void unmap(Region *region) {
    if (::munmap(region, sizeof(Region)) != 0) {
        std::perror("munmap");
    }
}

}

ServerMapping::ServerMapping(std::string path) : path_(std::move(path)) {
    std::string lockPath = path_ + ".lock";
    lockFd_ = ::open(lockPath.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0600);

    if (lockFd_ < 0) {
        throw SystemError(withReason("open " + lockPath, errno));
    }

    if (::flock(lockFd_, LOCK_EX | LOCK_NB) < 0) {
        int code = errno;
        ::close(lockFd_);

        if (code == EWOULDBLOCK) {
            throw AlreadyRunningError("server is already running on " + path_);
        }

        throw SystemError(withReason("lock " + lockPath, code));
    }

    if (::unlink(path_.c_str()) != 0 && errno != ENOENT) {
        int code = errno;
        ::close(lockFd_);

        throw SystemError(withReason("remove " + path_, code));
    }

    fd_ = ::open(path_.c_str(), O_RDWR | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
    void *memory = MAP_FAILED;

    if (fd_ >= 0 && ::ftruncate(fd_, sizeof(Region)) == 0) {
        memory = ::mmap(nullptr, sizeof(Region), PROT_READ | PROT_WRITE, MAP_SHARED, fd_, 0);
    }

    if (memory == MAP_FAILED) {
        int code = errno;

        if (fd_ >= 0) {
            ::close(fd_);
            ::unlink(path_.c_str());
        }

        ::close(lockFd_);

        throw SystemError(withReason("map " + path_, code));
    }

    region_ = new (memory) Region();
    region_->magic = kMagic;
    region_->version = kVersion;
    auto now = std::chrono::system_clock::now().time_since_epoch().count();
    region_->epoch.store(static_cast<uint64_t>(now) ^ static_cast<uint64_t>(::getpid()),
                         std::memory_order_relaxed);
    region_->serverPid.store(::getpid(), std::memory_order_release);
}

ServerMapping::~ServerMapping() {
    region_->serverPid.store(0, std::memory_order_release);
    unmap(region_);
    ::close(fd_);
    ::unlink(path_.c_str());
    ::close(lockFd_);
}

Region &ServerMapping::region() {
    return *region_;
}

ClientMapping::ClientMapping(const std::string &path) {
    fd_ = ::open(path.c_str(), O_RDWR | O_CLOEXEC);

    if (fd_ < 0) {
        int code = errno;

        if (code == ENOENT) {
            throw NotRunningError("no server file " + path);
        }

        throw SystemError(withReason("open " + path, code));
    }

    struct stat info{};

    if (::fstat(fd_, &info) < 0 || static_cast<std::size_t>(info.st_size) != sizeof(Region)) {
        ::close(fd_);
        throw IncompatibleError("unexpected size of " + path);
    }

    void *memory = ::mmap(nullptr, sizeof(Region), PROT_READ | PROT_WRITE, MAP_SHARED, fd_, 0);

    if (memory == MAP_FAILED) {
        int code = errno;
        ::close(fd_);

        throw SystemError(withReason("map " + path, code));
    }

    region_ = static_cast<Region *>(memory);
    serverPid_ = region_->serverPid.load(std::memory_order_acquire);
    epoch_ = region_->epoch.load(std::memory_order_relaxed);

    try {
        if (region_->magic != kMagic || region_->version != kVersion) {
            throw IncompatibleError("protocol version mismatch in " + path);
        }

        if (!processAlive(serverPid_)) {
            throw NotRunningError("server of " + path + " is not running");
        }

        slot_ = claim(*region_, ::getpid());

        if (slot_ == nullptr) {
            throw NoFreeSlotError("no free connection slots");
        }
    } catch (...) {
        unmap(region_);
        ::close(fd_);

        throw;
    }
}

ClientMapping::~ClientMapping() {
    unmap(region_);
    ::close(fd_);
}

Slot &ClientMapping::slot() {
    return *slot_;
}

bool ClientMapping::serverAlive() const {
    return region_->epoch.load(std::memory_order_relaxed) == epoch_ &&
           region_->serverPid.load(std::memory_order_acquire) == serverPid_ &&
           processAlive(serverPid_);
}

}
