// SPDX-License-Identifier: Apache-2.0
//
// How the pulses of a lane fall against those of a meter, exactly. Internal: no public
// header includes it.
#pragma once

#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>

#include "groovespec/pulse.h"

namespace groovespec::detail {

// a * b modulo m, for a and b in [0, m), without overflow.
inline std::int64_t mulModulo(std::int64_t a, std::int64_t b, std::int64_t m) {
    const auto n = static_cast<std::uint64_t>(m);
    auto x = static_cast<std::uint64_t>(a), y = static_cast<std::uint64_t>(b);
    if (n <= (std::uint64_t{1} << 32)) {
        return static_cast<std::int64_t>(x * y % n);
    }
    std::uint64_t sum = 0;  // sums stay below 2 * m, which fits in 64 bits unsigned
    for (; y != 0; y >>= 1) {
        if ((y & 1) != 0) {
            sum = (sum + x) % n;
        }
        x = (x + x) % n;
    }
    return static_cast<std::int64_t>(sum);
}

// One pulse of `lane` is x/y pulses of `meter`, in lowest terms.
struct Steps {
    std::int64_t xa, xb;            // x = xa * xb, which may not fit in 64 bits
    std::optional<std::int64_t> y;  // empty when it does not fit in 64 bits

    Steps(Pulse lane, Pulse meter) {
        const std::int64_t a = std::gcd(lane.num, meter.num);
        const std::int64_t b = std::gcd(lane.den, meter.den);
        xa = lane.num / a;
        xb = meter.den / b;
        const std::int64_t ya = meter.num / a, yb = lane.den / b;
        if (ya <= std::numeric_limits<std::int64_t>::max() / yb) {
            y = ya * yb;
        }
    }

    std::int64_t xModulo(std::int64_t m) const { return mulModulo(xa % m, xb % m, m); }
};

}  // namespace groovespec::detail
