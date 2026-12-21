#pragma once
#include "service/chat/interfaces.h"
#include "service/messenger/interfaces.h"

namespace adapters::clock::system {

class Clock : public service::chat::Clock, public service::messenger::Clock {
public:
    models::Timestamp now() const override;

    models::Timestamp nextOccurrence(models::TimeOfDay time) const override;
};

}
