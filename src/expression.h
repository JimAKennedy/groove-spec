// SPDX-License-Identifier: Apache-2.0
//
// Reading a pattern expression from JSON, and the syntax shared by the document
// and capabilities readers. Internal: no public header includes it. Reading
// checks shape only; it never evaluates, so argument values and names are left
// to `evaluate` (design §3.1). It allocates and must not run on an audio thread.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "groovespec/document.h"
#include "groovespec/pattern.h"
#include "json.h"

namespace groovespec::detail {

struct Reading {
  std::optional<Problem> malformed;  // the first, which stops reading
  std::vector<Problem> unsupported;  // collected; sorted by the document reader
  std::int64_t version = 7;          // of the document it stands in
};

bool isName(std::string_view s);                     // ^[A-Za-z][A-Za-z0-9_-]{0,127}$, ASCII
std::optional<Pulse> parsePulse(std::string_view s);  // "p/q", reduced; empty if not
std::optional<Chance> parseChance(std::string_view s);  // "p/q" from 0/1 to 1/1, reduced; empty if not
extern const std::array<const char*, 10> kOperatorNames;  // the §3.1 operators

// The expression `value`, at `pointer`, nesting level `level` (1 for the top of a
// definition, a `pattern` or an `accent`). Empty when it recorded a problem.
std::optional<Pattern> readExpression(const json::Value& value, const std::string& pointer,
                                      int level, Reading& reading);

}  // namespace groovespec::detail
