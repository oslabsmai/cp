#include "application/bench/stats.h"

#include <algorithm>
#include <cstdio>
#include <numeric>

namespace application::bench {

void printStats(const std::string &name, std::vector<double> samples, const std::string &unit) {
    if (samples.empty()) {
        return;
    }

    std::ranges::sort(samples);
    double mean = std::accumulate(samples.begin(), samples.end(), 0.0) /
                  static_cast<double>(samples.size());
    auto at = [&](double q) {
        auto index = static_cast<std::size_t>(q * static_cast<double>(samples.size()));
        return samples[std::min(samples.size() - 1, index)];
    };

    std::printf("%-34s n=%-5zu среднее %8.2f  медиана %8.2f  p99 %8.2f  "
                "макс %8.2f %s\n",
                name.c_str(),
                samples.size(),
                mean,
                at(0.5),
                at(0.99),
                samples.back(),
                unit.c_str());
}

}
