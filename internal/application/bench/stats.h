#pragma once
#include <string>
#include <vector>

namespace application::bench {

void printStats(const std::string &name, std::vector<double> samples, const std::string &unit);

}
