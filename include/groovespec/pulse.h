// SPDX-License-Identifier: Apache-2.0
//
// The length of a pulse, which a lane and a meter each have.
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

}  // namespace groovespec
