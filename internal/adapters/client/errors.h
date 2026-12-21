#pragma once
#include <stdexcept>
#include <string>

namespace adapters::client {

class Error : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

enum class Field { None, Login, Recipient, Text, Time };

class InvalidInputError : public Error {
public:
    InvalidInputError(Field field, const std::string &what) : Error(what), field_(field) {}

    Field field() const {
        return field_;
    }

private:
    Field field_;
};

class NotFoundError : public Error {
public:
    using Error::Error;
};

class ConflictError : public Error {
public:
    using Error::Error;
};

class ForbiddenError : public Error {
public:
    using Error::Error;
};

class UnavailableError : public Error {
public:
    using Error::Error;
};

class InternalError : public Error {
public:
    using Error::Error;
};

}
