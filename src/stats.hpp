#pragma once

#include <cmath>
#include <cstddef>
#include <limits>

namespace ping {

struct RttStats {
    std::size_t n = 0;
    double min_ms = std::numeric_limits<double>::infinity();
    double max_ms = 0.0;
    double sum_ms = 0.0;
    double sumsq_ms = 0.0;

    void add(double ms) {
        ++n;
        if (ms < min_ms) {
            min_ms = ms;
        }
        if (ms > max_ms) {
            max_ms = ms;
        }
        sum_ms += ms;
        sumsq_ms += ms * ms;
    }

    double avg() const {
        return (n == 0) ? 0.0 : (sum_ms / static_cast<double>(n));
    }

    double stddev() const {
        if (n == 0) {
            return 0.0;
        }
        const double mean = avg();
        const double variance = (sumsq_ms / static_cast<double>(n)) - (mean * mean);
        return (variance <= 0.0) ? 0.0 : std::sqrt(variance);
    }
};

} // namespace ping
