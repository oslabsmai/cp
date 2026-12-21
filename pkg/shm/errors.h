#pragma once
#include <stdexcept>

namespace pkg::shm {

class Error : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class AlreadyRunningError : public Error {
public:
    using Error::Error;
};

class NotRunningError : public Error {
public:
    using Error::Error;
};

class IncompatibleError : public Error {
public:
    using Error::Error;
};

class NoFreeSlotError : public Error {
public:
    using Error::Error;
};

class SystemError : public Error {
public:
    using Error::Error;
};

}
