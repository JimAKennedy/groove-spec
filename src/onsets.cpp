// SPDX-License-Identifier: Apache-2.0
#include <groovespec/onsets.h>

#include <cstddef>

#include "reduce.h"

namespace groovespec {

bool operator==(const Onsets& a, const Onsets& b) {
    return a.period == b.period && a.pulses == b.pulses;
}

bool operator!=(const Onsets& a, const Onsets& b) {
    return !(a == b);
}

Onsets reduce(const Onsets& onsets) {
    const std::int64_t period = onsets.period;
    std::vector<bool> hit(static_cast<std::size_t>(period), false);
    for (const std::int64_t p : onsets.pulses) {
        hit[static_cast<std::size_t>(p)] = true;
    }
    const std::int64_t shortest = detail::shortestPeriod(period, [&](std::int64_t d) {
        for (const std::int64_t p : onsets.pulses) {
            if (!hit[static_cast<std::size_t>((p + d) % period)]) {
                return false;
            }
        }
        return true;
    });
    Onsets reduced{shortest, {}};
    for (const std::int64_t p : onsets.pulses) {
        if (p < shortest) {
            reduced.pulses.push_back(p);
        }
    }
    return reduced;
}

bool sameRhythm(const Onsets& a, const Onsets& b) {
    return reduce(a) == reduce(b);
}

}  // namespace groovespec
