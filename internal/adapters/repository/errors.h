#pragma once
#include <stdexcept>

namespace adapters::repository {

class Error : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class UnavailableError : public Error {
public:
    using Error::Error;
};

class CorruptedError : public Error {
public:
    using Error::Error;
};

}
