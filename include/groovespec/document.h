// SPDX-License-Identifier: Apache-2.0
//
// Reading a document: the types a reader returns and the problems it reports.
// Reading checks shape only and does not evaluate. Whether an operator's
// arguments are legal, and whether a `ref` names a pattern that exists, is
// decided by S01's `evaluate`, so there is one place that decides what an
// operator accepts. Reading allocates; it must not run on an audio thread.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace groovespec {

// The length of one pattern pulse as a fraction of a whole note, reduced:
// "2/32" reads as 1/16.
struct Pulse {
  std::int64_t num, den;
};

inline bool operator==(const Pulse& a, const Pulse& b) {
  return a.num == b.num && a.den == b.den;
}
inline bool operator!=(const Pulse& a, const Pulse& b) { return !(a == b); }

struct Problem {
  enum class Kind { Malformed, Unsupported };
  Kind kind = Kind::Malformed;
  // RFC 6901 JSON Pointer, "" for the root; empty (nullopt) only for text that
  // is not JSON.
  std::optional<std::string> pointer;
  std::size_t line = 0, column = 0;  // 1-based; 0 when unknown
  std::string construct;             // Unsupported: the reserved name
  std::string reason;                // for a person; not compared by tests
};

}  // namespace groovespec
