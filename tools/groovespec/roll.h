// SPDX-License-Identifier: Apache-2.0
//
// A piece as a piano roll: one web page with notes up the side and bars along the top, to zoom and move about in.
#pragma once

#include <groovespec/document.h>
#include <groovespec/perform.h>

#include <cstdint>
#include <string>

namespace groovespec::command {

// How many pulses a roll looks through, silent ones included, and one more for each bar. It stops before the bar that would take it past that.
constexpr std::int64_t kMaxRolled = std::int64_t{1} << 19;

// The roll of `document`, which performs as `performance`. `name` stands for a title where the document has none.
// A piece that loops for ever has its first 16 bars, or whole notes where it has no meter.
std::string roll(const Document& document, const Performance& performance, const std::string& name);

// The style and the script of the page, which are the same for every piece.
extern const char* const kRollStyle;
extern const char* const kRollScript[2];

}  // namespace groovespec::command
