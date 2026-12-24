// SPDX-License-Identifier: Apache-2.0
//
// Lengths and times, exactly: the pulse a lane and a meter each have, and when a
// passage or a hit falls.
#pragma once

#include <cstdint>

namespace groovespec {

// A fraction of a whole note, each part at least 1, reduced: "2/32" reads as 1/16.
struct Pulse {
  std::int64_t num, den;
};

inline bool operator==(const Pulse& a, const Pulse& b) {
  return a.num == b.num && a.den == b.den;
}
inline bool operator!=(const Pulse& a, const Pulse& b) { return !(a == b); }

// A time or a length in whole notes, reduced, 0 or later: 0 is 0/1.
struct Time {
  std::int64_t num = 0, den = 1;
};

inline bool operator==(const Time& a, const Time& b) { return a.num == b.num && a.den == b.den; }
inline bool operator!=(const Time& a, const Time& b) { return !(a == b); }

}  // namespace groovespec
