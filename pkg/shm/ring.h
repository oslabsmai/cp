#pragma once
#include "pkg/shm/layout.h"

namespace pkg::shm {

bool push(Ring &ring, const Packet &packet);

bool pop(Ring &ring, Packet &packet);

void reset(Ring &ring);

}
