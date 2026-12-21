#pragma once
#include "controller/console/command.h"
#include "service/errors.h"

#include <string>

namespace controller::console {

std::string errorText(const service::Error &error, const Command &command);

}
