// SPDX-License-Identifier: Apache-2.0
//
// A piece as the stretches it is shown in, and how the pulses of its lanes fall in their bars.
#pragma once

#include <groovespec/perform.h>

#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace groovespec::command {

constexpr std::int64_t kForEver = std::numeric_limits<std::int64_t>::max();

// a / b as a reduced fraction; empty when it does not fit in 64 bits.
std::optional<Time> ratio(Time a, Time b);

// A lane of a section, with its pulse measured against the section's unit.
struct Row {
  const PerformedLane* lane;
  const PerformedLaw* law;              // that a grid gives it, or null
  Time perUnit;                         // how many of its pulses last a unit
  std::int64_t end = kForEver;          // how many of its pulses the section lasts
  std::int64_t columns = 0;             // from one pulse to the next, where lanes line up
  // The first pulse at or after the start of unit `unit`.
  std::optional<std::int64_t> firstIn(std::int64_t unit) const;
};

// An entry, or the whole of a piece that loops. A unit is a bar, or a whole note where
// there is no meter.
struct Section {
  std::string name;  // of an entry: "entry 1, A, "
  std::int64_t playing = 0;  // of the entry
  bool bars = false;
  std::vector<Row> rows;
  std::int64_t units = kForEver;
  bool cutShort = false;         // whether the last unit is
  std::int64_t columns = 0;      // in a unit; 0 where the lanes do not line up
  std::int64_t pulsesInUnit = 1; // of all lanes, at most, and at least 1
};

// `entry` with the lanes and the meter of its passage, or, where it is null, the whole of a piece that loops.
// Empty when 64 bits do not hold its working. It points into the lanes and the entry.
std::optional<Section> sectionOf(const std::vector<PerformedLane>& lanes,
                                 const std::optional<EvaluatedMeter>& meter,
                                 const PlacedPassage* entry);

}  // namespace groovespec::command
