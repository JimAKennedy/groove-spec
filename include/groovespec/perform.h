// SPDX-License-Identifier: Apache-2.0
//
// Performing a document: JSON text becomes each lane's hits and accents, or a
// list of refusals, each located in the document (design §4.3).
//
// `perform` works in this order, and each stage runs only when the one before
// refused nothing. First it reads the text (§4.2): the problems of a refused
// read, in the order `read` returns them. Then it evaluates, and the first
// error met ends it with that one refusal: each `play` in statement order, its
// pattern, then its accent, then the lane's own period, and then each named
// pattern in the order the names are written. Then, only when `capabilities` is
// given, it checks the document (§4.1) and returns every missing capability.
// Otherwise it returns the lanes.
//
// `perform` allocates, in proportion to the period, and must not run on an
// audio thread. Defined in the groovespec_json library.
#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "groovespec/capabilities.h"
#include "groovespec/document.h"
#include "groovespec/evaluate.h"

namespace groovespec {

struct Performance {
  // Every declared lane, each with the hits of its one `play`: the reader
  // refuses a lane no `play` names (unsupported) and two `play`s for one lane
  // (malformed), so no declared lane is missing and none appears twice.
  std::map<std::string, Hits> lanes;
};

struct Refusal {
  // "malformed", "unsupported", "invalid-argument", "unknown-name",
  // "circular-name", "period-too-long" or "missing-capability" (§4.3).
  std::string kind;
  // RFC 6901. Absent for text that is not JSON and for missing-capability.
  std::optional<std::string> pointer;
  std::size_t line = 0, column = 0;  // malformed and unsupported; 0 otherwise
  std::string construct;             // unsupported: the reserved name
  std::string name;                  // unknown-name, circular-name; missing-capability
  std::optional<std::size_t> statement;  // missing-capability; absent for lanes
  std::string lane;                      // missing-capability; empty for lanes
  std::string unsupported;               // missing-capability
  std::int64_t needs = 0, limit = 0;     // period-too-long, missing-capability
  std::string reason;                    // for a person; never compared
};

std::variant<Performance, std::vector<Refusal>> perform(
    std::string_view json, const std::optional<Capabilities>& capabilities = {},
    Limits limits = {});

}  // namespace groovespec
