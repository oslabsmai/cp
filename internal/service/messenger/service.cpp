#include "service/messenger/service.h"

namespace service::messenger {

Service::Service(Connection &connection, const Clock &clock)
    : connection_(connection),
      clock_(clock) {}

}
