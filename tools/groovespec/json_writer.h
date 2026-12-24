// SPDX-License-Identifier: Apache-2.0
//
// Results as JSON, in the form the Python evaluator returns them. The library only reads
// JSON; what is written, and how, is a program's choice.
#pragma once

#include <groovespec/capabilities.h>
#include <groovespec/perform.h>

#include <string>
#include <string_view>
#include <vector>

namespace groovespec::command {

// `text`, which must be UTF-8, as a JSON string with its quotes.
std::string quoted(std::string_view text);

// {"lanes": ..., "meter": ...}, or {"passages": ..., "arrangement": ...}, on one line.
std::string toJson(const Performance&);

// {"refused": [...]}, on one line: each refusal's fields as in design §4.3, with its line,
// column and reason.
std::string toJson(const std::vector<Refusal>&);

// A declaration in the form of design §4.1, a member to a line. A limit that is absent is
// left out, and so is what has no effect: the levels of an engine that renders no accents,
// and the size of an arrangement it does not perform.
std::string toJson(const Capabilities&);

}  // namespace groovespec::command
