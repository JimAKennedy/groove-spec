// SPDX-License-Identifier: Apache-2.0
//
// The shortest period of anything that repeats every `period` pulses. Internal:
// no public header includes it.
#pragma once

#include <cstdint>

namespace groovespec::detail {

// The least divisor d of `period` for which `sameAfter(d)`. `sameAfter(d)` says
// whether moving everything d pulses later changes nothing. The shifts that change
// nothing are the multiples of the answer, so it is found by dividing out one prime
// factor at a time, with one test for each prime factor of `period`.
template <class SameAfter>
std::int64_t shortestPeriod(std::int64_t period, SameAfter sameAfter) {
    std::int64_t shortest = period;
    std::int64_t left = period;
    for (std::int64_t factor = 2; left > 1; ++factor) {
        if (factor > left / factor) {
            factor = left;  // what is left is prime
        }
        if (left % factor != 0) {
            continue;
        }
        bool divides = true;
        while (left % factor == 0) {
            left /= factor;
            divides = divides && sameAfter(shortest / factor);
            if (divides) {
                shortest /= factor;
            }
        }
    }
    return shortest;
}

}  // namespace groovespec::detail
