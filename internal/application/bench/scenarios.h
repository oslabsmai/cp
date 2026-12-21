#pragma once
#include <string>

namespace application::bench {

void pingLatency(const std::string &path, const std::string &login, int count);

void selfMessageLatency(const std::string &path, const std::string &login, int count);

void delayAccuracy(const std::string &path, const std::string &login, int count);

void throughput(const std::string &path, const std::string &prefix, int clients, int perClient);

void offlineDelivery(const std::string &path, const std::string &prefix);

}
