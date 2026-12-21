#pragma once
#include "adapters/repository/errors.h"
#include "service/errors.h"

#include <string>

namespace service::chat {

template <typename Call> auto stored(const std::string &operation, Call call) {
    try {
        return call();
    } catch (const adapters::repository::Error &error) {
        throw InternalError(operation + ": " + error.what());
    }
}

}
