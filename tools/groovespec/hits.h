// SPDX-License-Identifier: Apache-2.0
//
// What the lanes of a passage play, drawn: a row for each lane, eight bars wide.
#pragma once

#include <groovespec/perform.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace groovespec::command {

// A passage, or the whole of a spec that has none.
struct Part {
  const std::vector<PerformedLane>& lanes;
  const std::optional<EvaluatedMeter>& meter;
  struct Entry {
    std::size_t number;  // in the arrangement, from 1
    const PlacedPassage* placed;
  };
  std::vector<Entry> entries;  // that play it; with none it is drawn as it starts
  bool loops = false;          // it is the whole of a spec, which goes round for ever
  // Every lane there is something to say of, in the order they are shown, with its name and its rules as HTML.
  struct Beside {
    std::string lane, name, rules;
  };
  std::vector<Beside> beside;
};

// How many pulses a page may still draw.
constexpr std::int64_t kMaxDrawn = 65536;

// Each playing of `part` that differs from the others, drawn once under the numbers of its entries, with the rules beside
// the first. Takes the pulses it draws from `left`, and where that is not enough it says what it leaves out.
std::string playingsOf(const Part& part, std::int64_t& left);

// What the marks mean.
std::string keyToHits();

}  // namespace groovespec::command
