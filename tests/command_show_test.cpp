// SPDX-License-Identifier: Apache-2.0
//
// `groovespec show`: what sounds, bar by bar.
#include <gtest/gtest.h>

#include <groovespec/perform.h>

#include <array>
#include <cstdint>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <variant>
#include <vector>

#include "cases.h"
#include "command.h"

namespace {

using groovespec::PerformedLane;
using groovespec::Performance;

struct Ran {
  int code;
  std::string out, err;
};

Ran show(const std::string& spec, std::vector<std::string> options = {}) {
  options.insert(options.begin(), {"show", "-"});
  std::istringstream in(spec);
  std::ostringstream out, err;
  const int code = groovespec::command::run(options, in, out, err);
  return Ran{code, out.str(), err.str()};
}

// What a printed grid says of one entry: each lane's pulses in order, from its first.
struct Read {
  std::map<std::string, std::string> lanes;
  // The rows below a lane, in order: of its hits' voices, steps, lengths and dynamics, those it has.
  std::map<std::string, std::array<std::string, 4>> below;
  std::int64_t units = 0;
};

// Reads a grid back, writing each block out as many times as it says. The entries are
// numbered from 1; a piece without an arrangement is entry 0.
std::map<std::size_t, Read> readBack(const std::string& grid) {
  static const std::regex heading(
      R"((?:entry (\d+), [^,]+, )?(?:bar|whole note)s? (\d+)(?:-(\d+))?(?: of \d+)?(?: \((\d+) times\))?(?:, .*)?)");
  std::map<std::size_t, Read> entries;
  Read* entry = nullptr;
  std::int64_t times = 0;
  std::string lane;
  std::size_t rows = 0;  // below the lane so far
  std::istringstream lines(grid);
  for (std::string line; std::getline(lines, line) && !line.empty();) {
    std::smatch m;
    if (line[0] != ' ') {
      if (!std::regex_match(line, m, heading)) {
        ADD_FAILURE() << "not a heading: " << line;
        return entries;
      }
      entry = &entries[m[1].matched ? std::stoul(m[1]) : 0];
      const std::int64_t from = std::stoll(m[2]), to = m[3].matched ? std::stoll(m[3]) : from;
      times = to - from + 1;
      EXPECT_EQ(m[4].matched ? std::stoll(m[4]) : 1, times) << line;
      EXPECT_EQ(from, entry->units + 1) << line;
      entry->units = to;
    } else if (line != "  (no lanes)") {
      const std::size_t end = line.find(' ', 2);
      const std::string rest = line.substr(end == std::string::npos ? line.size() : end);
      if (end == 2) {  // it has no name: it belongs to the lane above
        if (rows == 4) {
          ADD_FAILURE() << "a fifth row below " << lane;
          return entries;
        }
        for (std::int64_t i = 0; i < times; ++i) entry->below[lane][rows] += rest + " ";
        ++rows;
        continue;
      }
      rows = 0;
      lane = line.substr(2, end - 2);
      std::string cells;
      for (const char c : rest)
        if (c != ' ') cells += c;
      for (std::int64_t i = 0; i < times; ++i) entry->lanes[lane] += cells;
    }
  }
  return entries;
}

char mark(const PerformedLane& lane, std::int64_t pulse, std::int64_t playing, const groovespec::PerformedLaw* law) {
  const auto level = groovespec::heard(lane, pulse, playing, law);
  if (!level) return '.';
  if (*level == 0) return 'x';
  return *level == 1 ? 'X' : *level < 10 ? static_cast<char>('0' + *level) : '+';
}

// Whether `cells` are the lane's pulses from its first, as `heard` gives them.
void expectHeard(const std::string& where, const PerformedLane& lane, const std::string& cells,
                 std::int64_t playing, const groovespec::PerformedLaw* law = nullptr) {
  std::string heard;
  for (std::size_t p = 0; p < cells.size(); ++p) heard += mark(lane, static_cast<std::int64_t>(p), playing, law);
  EXPECT_EQ(cells, heard) << where << ", " << lane.name;
}

// What each letter stands for, by lane, from the lines below the grid.
struct Keys {
  std::map<std::string, std::map<char, std::string>> voices;
  std::map<std::string, std::string> units;
  std::set<std::string> lengths;  // the lanes said to have some
};
Keys keysOf(const std::string& grid) {
  Keys all;
  auto& keys = all.voices;
  auto& units = all.units;
  std::istringstream lines(grid.substr(grid.find("\n\n") + 2));
  std::string line;
  for (std::getline(lines, line); std::getline(lines, line);) {
    if (line.compare(0, 16, "chance in entry ") == 0) continue;
    const std::size_t colon = line.find(": ");
    if (line.substr(colon) == ": lengths in whole notes") {
      EXPECT_TRUE(all.lengths.insert(line.substr(0, colon)).second) << line;
      continue;
    }
    if (line.compare(colon, 11, ": steps of ") == 0) {
      EXPECT_TRUE(units.emplace(line.substr(0, colon), line.substr(colon + 11)).second) << line;
      continue;
    }
    std::istringstream each(line.substr(colon + 1));
    char letter = 0;
    for (std::string name; each >> letter >> name;) {
      if (name.back() == ',') name.pop_back();
      EXPECT_TRUE(keys[line.substr(0, colon)].emplace(letter, name).second) << line;
    }
  }
  return all;
}

// Whether the rows below the lane say what each hit among its first `pulses` pulses takes.
void expectChosen(const std::string& where, const PerformedLane& lane, std::size_t pulses,
                  const Read& entry, const std::string& grid, std::int64_t playing, const groovespec::PerformedLaw* law = nullptr) {
  const auto found = entry.below.find(lane.name);
  std::array<std::string, 4> rows;
  if (found != entry.below.end()) rows = found->second;
  Keys keys = keysOf(grid);
  std::string voices, steps, wantVoices, wantSteps, lengths, dynamics, wantLengths, wantDynamics;
  std::size_t next = 0;
  if (!lane.voices.empty())
    for (const char c : rows[next++])
      if (c != ' ') voices += keys.voices[lane.name][c] + " ";
  const auto take = [&](std::string& into) {
    for (char& c : rows[next])
      if (c == '(' || c == ',' || c == ')') c = ' ';
    std::istringstream each(rows[next++]);
    for (std::string one; each >> one;) into += one + " ";
  };
  if (lane.unit) take(steps);
  if (!lane.lengths.empty()) take(lengths);
  if (!lane.dynamics.empty()) take(dynamics);
  for (; next < rows.size(); ++next) EXPECT_EQ(rows[next], "") << where << ", " << lane.name;
  for (std::size_t p = 0; p < pulses; ++p) {
    const auto hit = groovespec::hitAt(lane, static_cast<std::int64_t>(p), playing, law);
    if (!hit) continue;
    if (!lane.voices.empty()) wantVoices += lane.voices.at(static_cast<std::size_t>(hit->voice)) + " ";
    if (lane.unit) wantSteps += (hit->step > 0 ? "+" : "") + std::to_string(hit->step) + " ";
    if (hit->length) wantLengths += toString(*hit->length) + " ";
    if (hit->dynamic) wantDynamics += toString(*hit->dynamic) + " ";
  }
  EXPECT_EQ(lengths, wantLengths) << where << ", " << lane.name << "\n" << grid;
  EXPECT_EQ(dynamics, wantDynamics) << where << ", " << lane.name << "\n" << grid;
  EXPECT_EQ(keys.lengths.count(lane.name), wantLengths.empty() ? 0u : 1u) << where;
  EXPECT_EQ(voices, wantVoices) << where << ", " << lane.name << "\n" << grid;
  EXPECT_EQ(steps, wantSteps) << where << ", " << lane.name << "\n" << grid;
  if (!wantSteps.empty()) {
    EXPECT_EQ(keys.units[lane.name],
              toString(*lane.unit) + " octave" + (lane.origin ? " from " + groovespec::noteName(*lane.origin) : "")) << where;
  }
}

// The chances that a grid gives, for each entry shown and in the order of the spec's lanes.
TEST(CommandShow, AGridIsToldByEntry) {
  const std::string spec = R"({"schemaVersion": 7, "seed": 7, "meter": "4/4",
 "ensemble": {"lanes": {"rim": {"pulse": "1/4"}, "cello": {"pulse": "1/8"}}},
 "passages": {"A": {"statements": [{"play": {"lane": "cello", "pattern": {"euclid": [8, 8]}}},
                                   {"play": {"lane": "rim", "pattern": {"euclid": [4, 4]}}}]}},
 "arrangement": [{"passage": "A", "bars": 1}, {"passage": "A", "bars": 1}, {"passage": "A", "bars": 1}],
 "grid": {"again": "repeat", "keep": {"cello": ["2/2", null, ["1/1", "0/3"]], "rim": ["0/1", null, "1/1"]}}})";
  const auto told = [&](const std::vector<std::string>& options) {
    const std::string out = show(spec, options).out;
    return out.substr(out.find("\n\n") + 2);
  };
  EXPECT_EQ(told({}),
            "x hit, . silent\n"
            "chance in entry 1, A: rim 0/1, cello 1/1\n"
            "chance in entry 3, A: rim 1/1, cello 1/1 to 0/1\n");
  EXPECT_EQ(told({"--bars", "1-1"}), "x hit, . silent\nchance in entry 1, A: rim 0/1, cello 1/1\n");
  EXPECT_EQ(told({"--bars", "2-2"}), "x hit\n");
}

TEST(CommandShow, AgreesWithHeardOverEveryCase) {
  std::size_t shown = 0, tooLong = 0, chosen = 0, tuned = 0, timed = 0, changed = 0, thinned = 0;
  for (const auto& c : groovespec::testing::performingCases()) {
    const Performance p = std::get<Performance>(groovespec::perform(c.text));
    Ran ran = show(c.text);
    if (ran.code != 0) {
      // Longer than can be shown whole. Its start can be.
      EXPECT_EQ(ran.code, 2) << c.name;
      EXPECT_NE(ran.err.find("choose fewer with --"), std::string::npos) << c.name << ran.err;
      ++tooLong;
      const std::string option = ran.err.substr(ran.err.find("--"));
      ran = show(c.text, {option.substr(0, option.find_first_of(" \n")), "1-2"});
    }
    ASSERT_EQ(ran.code, 0) << c.name << ran.err;
    ++shown;
    const auto entries = readBack(ran.out);
    if (p.arrangement.empty()) {
      ASSERT_EQ(entries.size(), 1u) << c.name;
      for (const PerformedLane& lane : p.lanes) {
        const auto cells = entries.at(0).lanes.find(lane.name);
        ASSERT_NE(cells, entries.at(0).lanes.end()) << c.name;
        expectHeard(c.name, lane, cells->second, 0);
        expectChosen(c.name, lane, cells->second.size(), entries.at(0), ran.out, 0);
        chosen += lane.voices.empty() ? 0 : 1;
        tuned += lane.unit ? 1 : 0;
        timed += lane.lengths.empty() ? 0 : 1;
        changed += !lane.then.empty() && lane.then[0].atPulse < static_cast<std::int64_t>(cells->second.size()) ? 1 : 0;
      }
      continue;
    }
    for (const auto& [number, entry] : entries) {
      const auto& placed = p.arrangement.at(number - 1);
      for (const auto& passage : p.passages) {
        if (passage.name != placed.passage) continue;
        EXPECT_EQ(entry.lanes.size(), passage.lanes.size()) << c.name;
        for (const PerformedLane& lane : passage.lanes) {
          const std::string& cells = entry.lanes.at(lane.name);
          const groovespec::PerformedLaw* law = groovespec::lawOf(placed, lane.name);
          expectHeard(c.name, lane, cells, placed.playing, law);
          thinned += law ? 1 : 0;
          expectChosen(c.name, lane, cells.size(), entry, ran.out, placed.playing, law);
          changed += !lane.then.empty() && lane.then[0].atPulse < static_cast<std::int64_t>(cells.size()) ? 1 : 0;
          // All of it: as many pulses as the entry lasts.
          if (ran.out.find("--") == std::string::npos && show(c.text).code == 0) {
            const double pulses = double(placed.length.num) / double(placed.length.den) /
                                  (double(lane.pulse.num) / double(lane.pulse.den));
            EXPECT_DOUBLE_EQ(double(cells.size()), pulses) << c.name << ", " << lane.name;
          }
        }
      }
    }
  }
  EXPECT_GT(thinned, 50u);
  EXPECT_GT(shown, 100u);
  EXPECT_LT(tooLong, 20u);
  EXPECT_GT(chosen, 20u);
  EXPECT_GT(tuned, 10u);
  EXPECT_GT(timed, 10u);
  EXPECT_GT(changed, 30u);
}

// Bars that sound the same are drawn once, whichever stretch they are in.
TEST(CommandShow, ALaneIsDrawnAsItIsInEachBar) {
  EXPECT_EQ(show(R"({"schemaVersion": 7, "meter": "4/4",
    "ensemble": {"lanes": {"kick": {"pulse": "1/8"},
                           "cello": {"pulse": "1/8", "pitch": {"unit": "1/12 octave", "origin": "C3", "range": [0, 24]}}}},
    "patterns": {"field": {"residue": [5, [0, 3]]}},
    "statements": [
      {"play": {"lane": "kick", "pattern": {"residue": [4, [0]]},
                "then": [{"at": 1, "pattern": {"moduli": [{"residue": [4, [0]]}, {"4": 2}]}},
                         {"at": 4, "pattern": {"residue": [4, [0]]}}]}},
      {"play": {"lane": "cello", "pattern": {"euclid": [2, 8]}}},
      {"pitch": {"lane": "cello", "cycle": [1, 2], "from": {"ref": "field"},
                 "then": [{"at": 2, "from": {"moduli": [{"ref": "field"}, {"5": 7}]}}]}}]})",
                 {"--bars", "1-5"}).out,
            R"(bar 1
  kick   x...x...
  cello  x...x...
         +3  +5
bar 2
  kick   x.x.x.x.
  cello  x...x...
         +3  +5
bars 3-4 (2 times)
  kick   x.x.x.x.
  cello  x...x...
         +3  +7
bar 5
  kick   x...x...
  cello  x...x...
         +3  +7

x hit, . silent
cello: steps of 1/12 octave from C3
)");
}

TEST(CommandShow, VoicesHaveARowBelowTheirLane) {
  EXPECT_EQ(show(R"({"schemaVersion": 4, "meter": "4/4",
    "ensemble": {"lanes": {"kick": {"pulse": "1/8"}, "hat": {"pulse": "1/16", "voices": ["closed", "open"]},
                           "toms": {"pulse": "1/16", "voices": ["low", "large", "la"]},
                           "ride": {"pulse": "1/16", "voices": ["bow", "bell"]}}},
    "statements": [
      {"play": {"lane": "kick", "pattern": {"euclid": [4, 8]}}},
      {"play": {"lane": "hat", "pattern": {"euclid": [8, 16]}, "accent": {"meter": "bar"}}},
      {"voice": {"lane": "hat", "where": [{"use": "open", "in": {"residue": [16, [14]]}}], "else": "closed"}},
      {"play": {"lane": "toms", "pattern": {"euclid": [5, 16]}}},
      {"voice": {"lane": "toms", "cycle": ["low", "large", "la", "low", "large", "low", "low", "low", "low", "low"]}},
      {"play": {"lane": "ride", "pattern": {"euclid": [1, 16]}}}]})", {"--bars", "1-4"}).out,
            R"(bar 1
  kick  x . x . x . x .
  hat   X.x.x.x.x.x.x.x.
        c c c c c c c o
  toms  x..x..x..x..x...
        l  a  A  l  a
  ride  x...............
bar 2
  kick  x . x . x . x .
  hat   X.x.x.x.x.x.x.x.
        c c c c c c c o
  toms  x..x..x..x..x...
        l  l  l  l  l
  ride  x...............
bar 3
  kick  x . x . x . x .
  hat   X.x.x.x.x.x.x.x.
        c c c c c c c o
  toms  x..x..x..x..x...
        l  a  A  l  a
  ride  x...............
bar 4
  kick  x . x . x . x .
  hat   X.x.x.x.x.x.x.x.
        c c c c c c c o
  toms  x..x..x..x..x...
        l  l  l  l  l
  ride  x...............

X strongest accent, x hit, . silent
hat: c closed, o open
toms: l low, a large, A la
)");
}

// With no hit to name, a lane that chooses is drawn as any other.
TEST(CommandShow, StepsHaveARowBelowTheirLane) {
  EXPECT_EQ(show(R"({"schemaVersion": 4, "meter": "4/4",
    "ensemble": {"lanes": {"bass": {"pulse": "1/16", "pitch": {"unit": "2/24 octave", "range": [-12, 12]}},
                           "toms": {"pulse": "1/8", "voices": ["low", "high"], "pitch": {"unit": "1/24 octave", "range": [-1, 2]}},
                           "bell": {"pulse": "1/16", "pitch": {"unit": "1/1 octave", "range": [0, 1]}}}},
    "statements": [
      {"play": {"lane": "bass", "pattern": {"euclid": [5, 16]}}},
      {"pitch": {"lane": "bass", "cycle": [0, 3, -12, 0, -2]}},
      {"play": {"lane": "toms", "pattern": {"euclid": [4, 8]}}},
      {"voice": {"lane": "toms", "cycle": ["low", "high"]}},
      {"pitch": {"lane": "toms", "cycle": [0, 0, 2, -1]}},
      {"play": {"lane": "bell", "pattern": {"euclid": [8, 16]}}},
      {"pitch": {"lane": "bell", "where": [{"use": 1, "in": {"residue": [8, [2, 4]]}}], "else": 0}}]})",
                 {"--bars", "1-1"}).out,
            R"(bar 1
  bass  x..x..x..x..x...
        (0, +3, -12, 0, -2)
  toms  x . x . x . x .
        l   h   l   h
        0   0   +2  -1
  bell  x.x.x.x.x.x.x.x.
        (0, +1, +1, 0, 0, +1, +1, 0)

x hit, . silent
bass: steps of 1/12 octave
toms: l low, h high
toms: steps of 1/24 octave
bell: steps of 1/1 octave
)");
}

TEST(CommandShow, NotesSayWhatTheyAreCountedFrom) {
  EXPECT_EQ(show(R"({"schemaVersion": 6, "meter": "4/4",
    "ensemble": {"lanes": {"cello": {"pulse": "1/8", "pitch": {"unit": "1/24 octave", "origin": "Db3", "range": [-24, 24]}},
                           "bell": {"pulse": "1/8", "pitch": {"unit": "1/12 octave", "origin": "C5", "range": [0, 1]}}}},
    "statements": [
      {"play": {"lane": "cello", "pattern": {"euclid": [2, 8]}}},
      {"pitch": {"lane": "cello", "cycle": [0, -1], "from": {"residue": [8, [3]]}}},
      {"play": {"lane": "bell", "pattern": {"euclid": [1, 8]}}}]})",
                 {"--bars", "1-1"}).out,
            R"(bar 1
  cello  x...x...
         +3  -5
  bell   x.......
         0

x hit, . silent
cello: steps of 1/24 octave from C#3
bell: steps of 1/12 octave from C5
)");
}

TEST(CommandShow, LengthsAndDynamicsHaveRowsOfTheirOwn) {
  EXPECT_EQ(show(R"({"schemaVersion": 6, "meter": "4/4",
    "ensemble": {"lanes": {
      "cello": {"pulse": "1/8", "voices": ["bow", "pluck"], "pitch": {"unit": "1/12 octave", "origin": "C3", "range": [0, 12]},
                "lengths": ["1/8", "1/2"], "dynamics": ["mf", "pp"]},
      "bell": {"pulse": "1/8", "dynamics": ["fff"]},
      "hat": {"pulse": "1/8"}}},
    "statements": [
      {"play": {"lane": "cello", "pattern": {"euclid": [2, 8]}}},
      {"voice": {"lane": "cello", "cycle": ["bow"]}},
      {"pitch": {"lane": "cello", "cycle": [0, 7]}},
      {"length": {"lane": "cello", "cycle": ["1/2", "1/8"]}},
      {"dynamic": {"lane": "cello", "cycle": ["pp", "mf"]}},
      {"play": {"lane": "bell", "pattern": {"euclid": [8, 8]}}},
      {"play": {"lane": "hat", "pattern": {"euclid": [1, 8]}}}]})",
                 {"--bars", "1-1"}).out,
            R"(bar 1
  cello  x...x...
         b   b
         0   +7
         1/2 1/8
         pp  mf
  bell   xxxxxxxx
         (fff, fff, fff, fff, fff, fff, fff, fff)
  hat    x.......

x hit, . silent
cello: b bow
cello: steps of 1/12 octave from C3
cello: lengths in whole notes
)");
}

TEST(CommandShow, NoVoicesWhereNothingSounds) {
  EXPECT_EQ(show(R"({"schemaVersion": 4, "meter": "4/4",
    "ensemble": {"lanes": {"toms": {"pulse": "1/4", "voices": ["low", "high"]}}},
    "statements": [{"play": {"lane": "toms", "pattern": {"euclid": [1, 4]}}},
                   {"voice": {"lane": "toms", "cycle": ["high"]}},
                   {"process": {"type": "break", "lanes": ["toms"], "every": {"bars": 2}, "length": {"bars": 1}}}]})",
                 {"--bars", "1-2"}).out,
            R"(bar 1
  toms  x...
        h
bar 2
  toms  ....

x hit, . silent
toms: h high
)");
}

// Lanes of 1/16 and 1/8 line up. The toms build over three bars of four.
const char* const kPiece = R"({"schemaVersion": 3, "meter": "4/4",
 "ensemble": {"lanes": {"ride": {"pulse": "1/8"}, "kick": {"pulse": "1/16"},
                        "toms": {"pulse": "1/16"}}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "ride", "pattern": {"euclid": [8, 8]}, "accent": {"meter": "beat"}}},
     {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]},
   "B": {"statements": [
     {"play": {"lane": "ride", "pattern": {"euclid": [8, 8]},
               "accent": [{"meter": "bar"}, {"meter": "beat"}]}},
     {"play": {"lane": "toms", "pattern": {"euclid": [5, 16]}}},
     {"process": {"type": "construction", "lane": "toms", "span": [0, 3]}}]}},
 "arrangement": [{"passage": "A", "bars": 8}, {"passage": "B", "bars": 5}]})";

TEST(CommandShow, APieceThatBuilds) {
  EXPECT_EQ(show(kPiece).out, R"(entry 1, A, bars 1-8 of 8 (8 times)
  ride  X x X x X x X x
  kick  x...x...x...x...
entry 2, B, bar 1 of 5
  ride  X x 2 x 2 x 2 x
  toms  ................
entry 2, B, bar 2 of 5
  ride  X x 2 x 2 x 2 x
  toms  x...............
entry 2, B, bar 3 of 5
  ride  X x 2 x 2 x 2 x
  toms  x..x..x.........
entry 2, B, bars 4-5 of 5 (2 times)
  ride  X x 2 x 2 x 2 x
  toms  x..x..x..x..x...

X strongest accent, 2 weaker accent, x hit, . silent
)");
}

TEST(CommandShow, ARangeCountsThroughThePiece) {
  EXPECT_EQ(show(kPiece, {"--bars", "7-9"}).out, R"(entry 1, A, bars 7-8 of 8 (2 times)
  ride  X x X x X x X x
  kick  x...x...x...x...
entry 2, B, bar 1 of 5
  ride  X x 2 x 2 x 2 x
  toms  ................

X strongest accent, 2 weaker accent, x hit, . silent
)");
  EXPECT_EQ(show(kPiece, {"--bars", "13"}).out, show(kPiece, {"--bars", "13-99"}).out);
  const Ran after = show(kPiece, {"--bars", "14-20"});
  EXPECT_EQ(after.code, 2);
  EXPECT_EQ(after.err, "groovespec: there is no bar 14: the piece has 13 bars\n");
}

TEST(CommandShow, TwoMetersAndABarCutShort) {
  EXPECT_EQ(show(R"({"schemaVersion": 2, "meter": "4/4",
    "ensemble": {"lanes": {"kick": {"pulse": "1/8"}}},
    "passages": {
      "A": {"statements": [{"play": {"lane": "kick", "pattern": {"euclid": [1, 2]}}}]},
      "B": {"meter": "3/4", "statements": [{"play": {"lane": "kick", "pattern": {"euclid": [1, 2]}}}]}},
    "arrangement": [{"passage": "A", "pulses": 21, "of": "kick"}, {"passage": "B", "bars": 2}]})")
                .out,
            R"(entry 1, A, bars 1-2 of 3 (2 times)
  kick  x.x.x.x.
entry 1, A, bar 3 of 3, cut short
  kick  x.x.x
entry 2, B, bars 1-2 of 2 (2 times)
  kick  x.x.x.

x hit, . silent
)");
}

std::string twoLanes(const std::string& first, const std::string& second, const std::string& meter) {
  return R"({"schemaVersion": 2, )" + meter + R"("ensemble": {"lanes": {"a": {"pulse": ")" + first +
         R"("}, "bb": {"pulse": ")" + second + R"("}}}, "statements": [
    {"play": {"lane": "a", "pattern": {"euclid": [1, 3]}}},
    {"play": {"lane": "bb", "pattern": {"euclid": [2, 5]}}}]})";
}

TEST(CommandShow, WithoutAMeterCountsWholeNotes) {
  const std::string spec = twoLanes("1/4", "1/8", "");
  EXPECT_EQ(show(spec, {"--whole-notes", "1-2"}).out, R"(whole note 1
  a   x . . x
  bb  x.x..x.x
whole note 2
  a   . . x .
  bb  ..x.x..x

x hit, . silent
)");
  EXPECT_NE(show(spec).out.find("\nwhole note 16\n"), std::string::npos);
  EXPECT_EQ(show(spec).out.find("\nwhole note 17\n"), std::string::npos);
  const Ran bars = show(spec, {"--bars", "1"});
  EXPECT_EQ(bars.code, 2);
  EXPECT_EQ(bars.err, "groovespec: this spec has no meter, so it has no bars; use --whole-notes\n");
  const Ran notes = show(kPiece, {"--whole-notes", "1"});
  EXPECT_EQ(notes.code, 2);
  EXPECT_EQ(notes.err, "groovespec: this spec has a meter; use --bars\n");
}

// Three against four, in columns of a forty-eighth note, and two pulses that share too
// little to line up.
TEST(CommandShow, LanesLineUpWhereTheyCan) {
  EXPECT_EQ(show(twoLanes("1/12", "1/16", "\"meter\": \"3/4\", "), {"--bars", "1"}).out, R"(bar 1
  a   x   .   .   x   .   .   x   .   .
  bb  x  .  x  .  .  x  .  x  .  .  x  .

x hit, . silent
)");
  const std::string apart =
      show(twoLanes("1/7", "1/64", "\"meter\": \"4/4\", "), {"--bars", "1"}).out;
  EXPECT_EQ(apart.rfind("bar 1, columns do not line up\n  a   x..x..x\n  bb  x.x..x", 0), 0u)
      << apart;
}

// A pulse of three sixteenths does not start again with each bar.
TEST(CommandShow, APulseThatCrossesTheBarLine) {
  EXPECT_EQ(show(twoLanes("3/16", "1/16", "\"meter\": \"4/4\", "), {"--bars", "1-2"}).out, R"(bar 1
  a   x  .  .  x  .  .
  bb  x.x..x.x..x.x..x
bar 2
  a     x  .  .  x  .
  bb  .x..x.x..x.x..x.

x hit, . silent
)");
}

TEST(CommandShow, ABarCutShortStandsAloneInSilence) {
  EXPECT_EQ(show(R"({"schemaVersion": 2, "meter": "4/4",
    "ensemble": {"lanes": {"kick": {"pulse": "1/8"}}}, "passages": {"rest": {"statements": []},
      "A": {"statements": [{"play": {"lane": "kick", "pattern": {"euclid": [1, 2]}}}]}},
    "arrangement": [{"passage": "rest", "pulses": 21, "of": "kick"}]})").out,
            "entry 1, rest, bars 1-2 of 3 (2 times)\n  (no lanes)\n"
            "entry 1, rest, bar 3 of 3, cut short\n  (no lanes)\n");
}

TEST(CommandShow, RefusesWhatIsTooLongBeforeWorkingItOut) {
  const char* const kLongest = R"({"schemaVersion": 2, "meter": "4/4",
    "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}},
    "passages": {"A": {"statements": [{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]}},
    "arrangement": [{"passage": "A", "bars": 9000000000000000000}]})";
  const Ran ran = show(kLongest);
  EXPECT_EQ(ran.code, 2);
  EXPECT_EQ(ran.out, "");
  EXPECT_EQ(ran.err,
            "groovespec: that is more than 1048576 pulses to show; choose fewer with --bars\n");
  // The start of the same piece.
  EXPECT_EQ(show(kLongest, {"--bars", "1-3"}).out,
            "entry 1, A, bars 1-3 of 9000000000000000000 (3 times)\n  kick  x...x...x...x...\n\n"
            "x hit, . silent\n");
  // Its end is at a pulse that 64 bits do not hold.
  EXPECT_EQ(show(kLongest, {"--bars", "9000000000000000000"}).err,
            "groovespec: the times in this spec are too long to work out here\n");
}

TEST(CommandShow, RangesThatAreNotOne) {
  for (const char* range : {"", "0", "0-3", "4-2", "a", "1-", "-2", "1-2-3", "1.5", " 1",
                            "99999999999999999999"}) {
    const Ran ran = show(kPiece, {"--bars", range});
    EXPECT_EQ(ran.code, 2) << range;
    EXPECT_NE(ran.err.find("--bars needs a range such as 1-16"), std::string::npos) << ran.err;
  }
  EXPECT_EQ(show(kPiece, {"--bars"}).code, 2);
  EXPECT_EQ(show(kPiece, {"--bars", "1", "--bars", "2"}).code, 2);
  EXPECT_EQ(show(kPiece, {"--bars", "1", "--whole-notes", "2"}).code, 2);
}

TEST(CommandShow, AnEmptySpec) {
  EXPECT_EQ(show(R"({"schemaVersion": 1, "ensemble": {"lanes": {}}, "statements": []})").out,
            "whole notes 1-16 (16 times)\n  (no lanes)\n");
}

}  // namespace
