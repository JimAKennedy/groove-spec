// SPDX-License-Identifier: Apache-2.0
//
// What a performance sounds like, as text: a block for each bar, a row for each lane, a
// character for each pulse.
#pragma once

#include <groovespec/perform.h>

#include <cstdint>
#include <optional>
#include <string>
#include <variant>

namespace groovespec::command {

// Bars, or whole notes where there is no meter, counted from 1 through the whole piece.
struct Range {
  std::int64_t from = 1, to = 16;
};

// Why there is no grid: a sentence for a person.
struct NoGrid {
  std::string reason;
};

// Whether any part of the piece has a meter, and so whether its range is in bars. An entry
// without one, in a piece that has one elsewhere, is still counted in whole notes.
bool hasMeter(const Performance&);

// The grid of `range`. Without one, all of an arrangement, and 16 bars of a piece that
// loops for ever. Bars in a row that are the same are written once, with their number.
// Refused, before anything is worked out, when it takes more than kMaxShown pulses.
std::variant<std::string, NoGrid> grid(const Performance&, const std::optional<Range>& range);

constexpr std::int64_t kMaxShown = std::int64_t{1} << 20;

}  // namespace groovespec::command
