// SPDX-License-Identifier: Apache-2.0
//
// The two stages `check` and `perform` share: evaluating a whole document, and
// comparing an evaluated one with a declaration. Internal: no public header
// includes it.
#pragma once

#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "groovespec/capabilities.h"
#include "groovespec/document.h"
#include "groovespec/evaluate.h"

namespace groovespec::detail {

// An evaluation error, and where the evaluation that met it started (§4.3).
struct LocatedError {
  Error error;
  std::string pointer;
  Position at;
};

struct EvaluatedDocument {
  std::optional<EvaluatedMeter> meter;
  std::vector<Hits> lanes;  // every play's lane, in the order of `doc.plays`
};

// The document, or the first error in §4's order: the meter's levels; each play's
// pattern, its accents and its lane's period; then each named pattern in the order
// written.
std::variant<EvaluatedDocument, LocatedError> evaluateDocument(const Document& doc,
                                                               Evaluator& evaluator);

// Everything `caps` lacks, in §4.1's order. `lanes` and `evaluator` are what
// evaluateDocument gave and used, so nothing is evaluated again.
std::vector<Missing> missingFrom(const Document& doc, const Capabilities& caps,
                                 const std::vector<Hits>& lanes, const Evaluator& evaluator);

}  // namespace groovespec::detail
