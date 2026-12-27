// SPDX-License-Identifier: Apache-2.0
#include "section.h"

#include <algorithm>
#include <numeric>

#include "times.h"

namespace groovespec::command {

using detail::product;
using detail::sum;

namespace {

constexpr std::int64_t kMaxColumns = 128;

// The longest time that both are whole numbers of.
std::optional<Time> common(Time a, Time b) {
  const std::int64_t d = std::gcd(a.den, b.den);
  const auto x = product(a.num, b.den / d), y = product(b.num, a.den / d);
  const auto den = product(a.den / d, b.den);
  if (!x || !y || !den) return std::nullopt;
  const std::int64_t num = std::gcd(*x, *y), g = std::gcd(num, *den);
  return Time{num / g, *den / g};
}

std::int64_t divideUp(std::int64_t a, std::int64_t b) { return a / b + (a % b != 0 ? 1 : 0); }

}  // namespace

// a / b as a reduced fraction; empty when it does not fit in 64 bits.
std::optional<Time> ratio(Time a, Time b) {
  const std::int64_t n = std::gcd(a.num, b.num), d = std::gcd(a.den, b.den);
  const auto num = product(a.num / n, b.den / d), den = product(a.den / d, b.num / n);
  if (!num || !den) return std::nullopt;
  return Time{*num, *den};
}

std::optional<std::int64_t> Row::firstIn(std::int64_t unit) const {
  const auto n = product(unit, perUnit.num);
  if (!n) return std::nullopt;
  return std::min(divideUp(*n, perUnit.den), end);
}

std::optional<Section> sectionOf(const std::vector<PerformedLane>& lanes,
                                 const std::optional<EvaluatedMeter>& meter,
                                 const PlacedPassage* entry) {
  const std::optional<Time> length = entry ? std::optional(entry->length) : std::nullopt;
  Section s;
  Time unit{1, 1};
  if (meter) {
    s.bars = true;
    const auto bar = detail::repeated(Time{meter->pulse.num, meter->pulse.den}, meter->bar);
    if (!bar) return std::nullopt;
    unit = *bar;
  }
  if (length) {
    const auto units = ratio(*length, unit);
    if (!units) return std::nullopt;
    s.units = divideUp(units->num, units->den);
    s.cutShort = units->den != 1;
  }
  std::optional<Time> step = unit;
  for (const PerformedLane& lane : lanes) {
    const Time pulse{lane.pulse.num, lane.pulse.den};
    const auto perUnit = ratio(unit, pulse);
    if (!perUnit) return std::nullopt;
    Row row{&lane, entry ? lawOf(*entry, lane.name) : nullptr, *perUnit};
    if (length) {
      // A whole number: §3.7. Where it takes more than 64 bits, so do the pulses near it,
      // and `firstIn` says so.
      if (const auto pulses = ratio(*length, pulse)) row.end = pulses->num;
    }
    const auto counted = sum(s.pulsesInUnit, divideUp(perUnit->num, perUnit->den));
    if (!counted) return std::nullopt;
    s.pulsesInUnit = *counted;
    if (step) step = common(*step, pulse);
    s.rows.push_back(row);
  }
  const auto columns = step ? ratio(unit, *step) : std::nullopt;
  if (columns && columns->num <= kMaxColumns) {
    s.columns = columns->num;
    for (Row& row : s.rows) {
      const auto apart = ratio(Time{row.lane->pulse.num, row.lane->pulse.den}, *step);
      if (!apart) return std::nullopt;
      row.columns = apart->num;
    }
  }
  return s;
}

}  // namespace groovespec::command
