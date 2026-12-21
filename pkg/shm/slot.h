#pragma once
#include "pkg/shm/layout.h"

namespace pkg::shm {

bool processAlive(int32_t pid);

Slot *claim(Region &region, int32_t pid);

void release(Slot &slot);

}
