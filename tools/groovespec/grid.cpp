// SPDX-License-Identifier: Apache-2.0
#include "grid.h"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <numeric>
#include <utility>
#include <vector>

#include "times.h"

namespace groovespec::command {
namespace {

using detail::product;
using detail::sum;

constexpr std::int64_t kMaxColumns = 128;
constexpr std::int64_t kForEver = std::numeric_limits<std::int64_t>::max();

// a / b as a reduced fraction; empty when it does not fit in 64 bits.
std::optional<Time> ratio(Time a, Time b) {
  const std::int64_t n = std::gcd(a.num, b.num), d = std::gcd(a.den, b.den);
  const auto num = product(a.num / n, b.den / d), den = product(a.den / d, b.num / n);
  if (!num || !den) return std::nullopt;
  return Time{*num, *den};
}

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

// A lane of a section, with its pulse measured against the section's unit.
struct Row {
  const PerformedLane* lane;
  Time perUnit;                         // how many of its pulses last a unit
  std::int64_t end = kForEver;          // how many of its pulses the section lasts
  std::int64_t columns = 0;             // from one pulse to the next, where lanes line up
  // The first pulse at or after the start of unit `unit`.
  std::optional<std::int64_t> firstIn(std::int64_t unit) const {
    const auto n = product(unit, perUnit.num);
    if (!n) return std::nullopt;
    return std::min(divideUp(*n, perUnit.den), end);
  }
};

// An entry, or the whole of a piece that loops. A unit is a bar, or a whole note where
// there is no meter.
struct Section {
  std::string name;  // of an entry: "entry 1, A, "
  bool bars = false;
  std::vector<Row> rows;
  std::int64_t units = kForEver;
  bool cutShort = false;         // whether the last unit is
  std::int64_t columns = 0;      // in a unit; 0 where the lanes do not line up
  std::int64_t pulsesInUnit = 1; // of all lanes, at most, and at least 1
};

std::optional<Section> sectionOf(const std::vector<PerformedLane>& lanes,
                                 const std::optional<EvaluatedMeter>& meter,
                                 const std::optional<Time>& length) {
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
    Row row{&lane, *perUnit};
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

char mark(const std::optional<std::int32_t>& level) {
  if (!level) return '.';
  if (*level == 0) return 'x';
  if (*level == 1) return 'X';
  return *level < 10 ? static_cast<char>('0' + *level) : '+';
}

// The rows of unit `unit`, counted from 0.
std::optional<std::string> block(const Section& s, std::int64_t unit, std::size_t width,
                                 std::string& seen) {
  if (s.rows.empty()) return "  (no lanes)\n";
  std::string out;
  for (const Row& row : s.rows) {
    std::string line = "  " + row.lane->name;
    line.resize(width + 4, ' ');
    const auto first = row.firstIn(unit), last = row.firstIn(unit + 1);
    if (!first || !last) return std::nullopt;
    std::int64_t gap = 0;
    if (s.columns != 0 && *first < *last) {
      const auto at = product(*first, row.columns), start = product(unit, s.columns);
      if (!at || !start) return std::nullopt;
      gap = *at - *start;
    }
    for (std::int64_t p = *first; p < *last; ++p) {
      line.append(static_cast<std::size_t>(gap), ' ');
      line += mark(heard(*row.lane, p));
      if (seen.find(line.back()) == std::string::npos) seen += line.back();
      gap = s.columns != 0 ? row.columns - 1 : 0;
    }
    line.erase(line.find_last_not_of(' ') + 1);
    out += line + "\n";
  }
  return out;
}

std::string heading(const Section& s, std::int64_t from, std::int64_t to) {
  std::string out = s.name + (s.bars ? "bar" : "whole note");
  out += from == to ? " " + std::to_string(from + 1)
                    : "s " + std::to_string(from + 1) + "-" + std::to_string(to + 1);
  if (s.units != kForEver) out += " of " + std::to_string(s.units);
  if (from != to) out += " (" + std::to_string(to - from + 1) + " times)";
  if (s.cutShort && to == s.units - 1) out += ", cut short";
  if (s.columns == 0) out += ", columns do not line up";
  return out + "\n";
}

std::string legend(const std::string& seen) {
  std::string out;
  const auto add = [&](char c, const std::string& meaning) {
    if (seen.find(c) == std::string::npos) return;
    out += (out.empty() ? "\n" : ", ") + std::string(1, c) + " " + meaning;
  };
  add('X', "strongest accent");
  for (char c = '2'; c <= '9'; ++c) add(c, "weaker accent");
  add('+', "still weaker accent");
  add('x', "hit");
  add('.', "silent");
  return out.empty() ? out : out + "\n";
}

}  // namespace

bool hasMeter(const Performance& p) {
  if (p.arrangement.empty()) return p.meter.has_value();
  for (const PlacedPassage& entry : p.arrangement)
    for (const PerformedPassage& passage : p.passages)
      if (passage.name == entry.passage && passage.meter) return true;
  return false;
}

std::variant<std::string, NoGrid> grid(const Performance& p, const std::optional<Range>& range) {
  const NoGrid tooFar{"the times in this spec are too long to work out here"};
  const std::string unit = hasMeter(p) ? "bar" : "whole note";

  std::vector<Section> sections;
  if (p.arrangement.empty()) {
    auto s = sectionOf(p.lanes, p.meter, std::nullopt);
    if (!s) return tooFar;
    sections.push_back(std::move(*s));
  }
  for (std::size_t i = 0; i < p.arrangement.size(); ++i) {
    const PlacedPassage& entry = p.arrangement[i];
    const auto passage =
        std::find_if(p.passages.begin(), p.passages.end(),
                     [&](const PerformedPassage& each) { return each.name == entry.passage; });
    auto s = sectionOf(passage->lanes, passage->meter, entry.length);
    if (!s) return tooFar;
    s->name = "entry " + std::to_string(i + 1) + ", " + entry.passage + ", ";
    sections.push_back(std::move(*s));
  }

  // The units to show, counted from 0 through the piece, `to` not among them.
  const Range asked = range ? *range : Range{1, p.arrangement.empty() ? 16 : kForEver};
  const std::int64_t from = asked.from - 1, to = asked.to;
  struct Shown {
    const Section* section;
    std::int64_t from, to;
  };
  std::vector<Shown> shown;
  std::int64_t before = 0, work = 0;  // `before` is the units of the sections so far
  std::size_t width = 0;
  for (const Section& s : sections) {
    if (before >= to) break;
    const std::int64_t end = sum(before, s.units).value_or(kForEver);
    const Shown part{&s, std::max(from, before) - before, std::min(to, end) - before};
    if (part.from < part.to) {
      const auto more = product(part.to - part.from, s.pulsesInUnit);
      const auto total = more ? sum(work, *more) : std::nullopt;
      if (!total || *total > kMaxShown)
        return NoGrid{"that is more than " + std::to_string(kMaxShown) +
                      " pulses to show; choose fewer with --" + (hasMeter(p) ? "bars" : "whole-notes")};
      work = *total;
      shown.push_back(part);
      for (const Row& row : s.rows) width = std::max(width, row.lane->name.size());
    }
    before = end;
  }
  if (shown.empty())
    return NoGrid{"there is no " + unit + " " + std::to_string(asked.from) + ": the piece has " +
                  std::to_string(before) + " " + unit + (before == 1 ? "" : "s")};

  std::string out, seen;
  for (const Shown& part : shown) {
    const Section& s = *part.section;
    std::optional<std::string> last;
    std::int64_t since = part.from;
    for (std::int64_t u = part.from; u < part.to; ++u) {
      auto next = block(s, u, width, seen);
      if (!next) return tooFar;
      // The unit that is cut short stands alone, even where what is left of it is the same.
      const bool same = last && *last == *next && !(s.cutShort && u == s.units - 1);
      if (last && !same) {
        out += heading(s, since, u - 1) + *last;
        since = u;
      }
      last = std::move(next);
    }
    out += heading(s, since, part.to - 1) + *last;
  }
  return out + legend(seen);
}

}  // namespace groovespec::command
