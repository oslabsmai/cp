#include "models/time.h"

namespace models {

bool TimeOfDay::valid() const {
    return hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59 && second >= 0 && second <= 59;
}

}
