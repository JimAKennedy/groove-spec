// SPDX-License-Identifier: Apache-2.0
//
// Performing a document: JSON text becomes each lane's pulse, hits and accents, or a
// list of refusals, each located in the document (design §4.3).
//
// `perform` works in this order, and each stage runs only when the one before
// refused nothing. First it reads the text (§4.2): the problems of a refused
// read, in the order `read` returns them. Then it evaluates, and the first
// error met ends it with that one refusal: the meter, then each `play` in statement order, its
// pattern, then its accent, then the lane's own period, and then each named
// pattern in the order the names are written. Then, only when `capabilities` is
// given, it checks the document (§4.1) and returns every missing capability.
// Otherwise it returns the lanes. Each named pattern is evaluated once in the whole
// call, and `limits` bounds the work of the whole call, so a document from a stranger
// cannot hold the caller for long.
//
// `perform` allocates, in proportion to the period, and must not run on an
// audio thread. Defined in the groovespec_json library.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "groovespec/capabilities.h"
#include "groovespec/document.h"
#include "groovespec/evaluate.h"

namespace groovespec {

struct PerformedLane {
  std::string name;
  Pulse pulse;                         // the length of one pulse, reduced
  std::optional<std::string> stratum;  // "low", "mid" or "high", when stated
  // Over the period as written (§3.5), which may be longer than the rhythm;
  // `reduce` gives the shortest.
  Hits hits;
};

struct Performance {
  // Every declared lane, in the order `ensemble.lanes` writes them, each with the
  // hits of its one `play`: the reader refuses a lane no `play` names (unsupported)
  // and two `play`s for one lane (malformed), so no declared lane is missing and
  // none appears twice. The order is for display and does not change the rhythm.
  std::vector<PerformedLane> lanes;
  std::optional<EvaluatedMeter> meter;  // when the document has one
};

struct Refusal {
  // "malformed", "unsupported", "invalid-argument", "unknown-name",
  // "circular-name", "period-too-long", "too-much-work" or "missing-capability" (§4.3).
  std::string kind;
  // RFC 6901. Absent for text that is not JSON and for missing-capability.
  std::optional<std::string> pointer;
  std::size_t line = 0, column = 0;  // of the value refused; 0 for missing-capability
  std::string construct;             // unsupported: the reserved name
  std::string name;                  // unknown-name, circular-name; missing-capability
  std::optional<std::size_t> statement;  // missing-capability; absent for lanes
  std::string lane;                      // missing-capability; empty for lanes
  std::string unsupported;               // missing-capability
  std::int64_t needs = 0, limit = 0;     // period-too-long, too-much-work, missing-capability
  std::string reason;                    // for a person, on its own; never compared
};

std::variant<Performance, std::vector<Refusal>> perform(
    std::string_view json, const std::optional<Capabilities>& capabilities = {},
    Limits limits = {});

}  // namespace groovespec
