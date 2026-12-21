#include "service/messenger/remote.h"
#include "service/messenger/service.h"

namespace service::messenger {

std::vector<models::Message> Service::scheduled() {
    requireLogin();
    return remote("list scheduled", [&] { return connection_.scheduled(); });
}

void Service::cancel(uint32_t id) {
    requireLogin();
    remote("cancel #" + std::to_string(id), [&] { connection_.cancel(id); });
}

}
