// SPDX-License-Identifier: Apache-2.0
#include <groovespec/onsets.h>

#include <cstddef>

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
    for (std::int64_t d = 1; d <= period; ++d) {
        if (period % d != 0) {
            continue;
        }
        bool unchanged = true;
        for (const std::int64_t p : onsets.pulses) {
            if (!hit[static_cast<std::size_t>((p + d) % period)]) {
                unchanged = false;
                break;
            }
        }
        if (!unchanged) {
            continue;
        }
        Onsets reduced{d, {}};
        for (const std::int64_t p : onsets.pulses) {
            if (p < d) {
                reduced.pulses.push_back(p);
            }
        }
        return reduced;
    }
    return onsets;  // unreachable: d == period always leaves the set unchanged
}

bool sameRhythm(const Onsets& a, const Onsets& b) {
    return reduce(a) == reduce(b);
}

}  // namespace groovespec
