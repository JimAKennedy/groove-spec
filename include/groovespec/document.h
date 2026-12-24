// SPDX-License-Identifier: Apache-2.0
//
// Reading a document: the types a reader returns and the problems it reports.
// Reading checks shape only and does not evaluate. Whether an operator's
// arguments are legal, and whether a `ref` names a pattern that exists, is
// decided by S01's `evaluate`, so there is one place that decides what an
// operator accepts. Reading allocates; it must not run on an audio thread.
//
// Reading stops at the first malformed fault, so a refused document holds that
// one problem. The first fault is the first in this order: the text as JSON; the
// root is an object; `schemaVersion`; the root's keys; the presence of
// `ensemble` and `statements`; then `ensemble`, `patterns` and `statements`,
// whatever order they are written in. Within every other object: its keys in the
// order written, each allowed there; then the keys it requires; then its values
// in the order written. An expression is read as the language design's §4.2
// orders it.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "groovespec/pattern.h"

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

// "p/q", as a document writes it.
std::string toString(const Pulse&);

// Where a value starts in the text, counting from 1; 0 when unknown, as in a
// Document built in code.
struct Position {
  std::size_t line = 0, column = 0;
};

struct Lane {
  std::string name;
  Pulse pulse;
  std::optional<std::string> stratum;  // "low", "mid" or "high"
};

// One pattern of a play's `accent`.
struct Accent {
  Pattern pattern;
  Position at = {};
};

// One `play` statement. A lane is played when a `play` names it.
struct Play {
  std::size_t statement;  // index in "statements"
  std::string lane;
  Pattern pattern;
  // Strongest first; empty when the play has no `accent`. One pattern written alone
  // and a list holding only it mean the same and are located differently.
  std::vector<Accent> accents;
  bool accentIsList = false;
  Position at = {}, patternAt = {};  // of the play and its pattern
};

struct Document {
  std::int64_t version = 1;                 // `schemaVersion`: 1 or 2
  std::vector<Lane> lanes;                  // in the order written
  PatternTable patterns;                    // sorted by name
  // Every key of `patterns` exactly once, in the order written; `check` evaluates
  // only the names listed here.
  std::vector<std::string> patternOrder;
  std::vector<Position> patternsAt;         // of each name's pattern, as patternOrder
  std::vector<Play> plays;                  // in the order written
};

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

// A document, or the reasons it cannot be read: one Malformed problem, or the
// reserved constructs it holds. Reading checks shape only; it does not evaluate.
// Defined in the groovespec_json library.
std::variant<Document, std::vector<Problem>> read(std::string_view json);

}  // namespace groovespec
