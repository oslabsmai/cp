#pragma once
#include "models/message.h"

namespace adapters::repository::sqlite {

class Statement;

models::Message readMessage(const Statement &row);

void bindMessage(Statement &statement, int first, const models::Message &message);

}
